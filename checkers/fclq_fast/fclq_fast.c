/* fclq_fast.c - Fable review 2 Dec 2026. SCRATCH REFERENCE COPY of fclq4100.c (same search, same node counts), with:
   1. per-root compaction: each root branch is searched in its own induced subgraph, relabelled in the same vertex
      order, so bitsets are (candidates+63)/64 words instead of (n+63)/64. Order is kept, so the peel and the branch
      order, and therefore the node count of every root, are IDENTICAL to fclq4100.
   2. peel scans forward from the current word instead of rescanning from word 0 (same result).
   3. resume: optional done-file. Each finished root is appended as "v nodes ok" and fsynced (the trailing ok marks a complete record); on start, roots listed there
      are skipped and their nodes added to the total. Lines of an fclq4100 log ("ROOT k/nb v=V nodes=N ...") are read too.
   4. env ONLY=k runs just root index k (for timing tests).
   Usage: fclq_fast FILE T c|i [threads] [probes] [donefile]
   5. (rank 5, 2 Dec 2026) second-level resume units: a root whose estimated size exceeds SPLIT_NODES (default 2e7; with no
      probes, a root with at least SPLITM=200 candidates) is cut into child units (root, child vertex). Each finished child is
      appended as "C v u nodes ok"; when all children are in, the root record "v nodes ok" follows (nodes = 1 + sum of
      children, identical to the unsplit count). A kill therefore loses only the children in flight (minutes).
      Done-file is flushed at every record and fsynced at most once per 60 s (and at exit). Kill-safe: records carry an ok marker.
   6. env WORK_PROGRESS=path: appends "done=<fraction> t=<iso time>" (fraction in ESTIMATED NODES, from the probe estimate)
      at most every PROGRESS_SEC (default 20) seconds and at the end. If probes is 0 it defaults to 2000 so the estimate exists.
   Build: see build.sh (gcc -O3 -march=native -frecord-gcc-switches -fopenmp). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <omp.h>
#include <time.h>
#include <sys/stat.h>
#define MAXW 65
typedef uint64_t u64;
static int n, W;
static u64 (*adj)[MAXW];
static volatile int found = 0;
static int witness[64];
static __thread int tW; static __thread const u64 *tadj;      /* per-root local graph: row v at tadj + v*tW */
static inline int popc(const u64 *a,int w){int c=0;for(int i=0;i<w;i++)c+=__builtin_popcountll(a[i]);return c;}
static inline int first(const u64 *a,int w){for(int i=0;i<w;i++)if(a[i])return i*64+__builtin_ctzll(a[i]);return -1;}
static void gpeel(const u64 *P, int r, u64 *B){               /* global-graph peel, used once at the root and by probes */
  u64 U[MAXW], Q[MAXW]; memcpy(U,P,W*8);
  for(int c=0;c<r-1;c++){ memcpy(Q,U,W*8); int v, any=0;
    while((v=first(Q,W))>=0){ any=1; U[v>>6]&=~(1ULL<<(v&63)); Q[v>>6]&=~(1ULL<<(v&63)); for(int i=0;i<W;i++)Q[i]&=~adj[v][i]; }
    if(!any)break; }
  memcpy(B,U,W*8);
}
static inline void peel(const u64 *P, int r, u64 *B){
  const int w=tW; u64 Q[MAXW]; memcpy(B,P,w*8);
  for(int c=0;c<r-1;c++){ int any=0; memcpy(Q,B,w*8);
    for(int i=0;i<w;i++) while(Q[i]){ any=1; int b=__builtin_ctzll(Q[i]); u64 bit=1ULL<<b; B[i]&=~bit; Q[i]&=~bit;
      const u64 *nv=tadj+(size_t)(i*64+b)*w; for(int j=i;j<w;j++)Q[j]&=~nv[j]; }
    if(!any)break; }
}
/* minimal SHA-256 (for the done-file header) */
static const uint32_t K256[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#define ROR(x,n) (((x)>>(n))|((x)<<(32-(n))))
static void sha256_block(uint32_t h[8],const unsigned char *p){
  uint32_t w[64],a,b,c,d,e,f,g,hh;
  for(int i=0;i<16;i++)w[i]=(uint32_t)p[4*i]<<24|(uint32_t)p[4*i+1]<<16|(uint32_t)p[4*i+2]<<8|p[4*i+3];
  for(int i=16;i<64;i++){uint32_t s0=ROR(w[i-15],7)^ROR(w[i-15],18)^(w[i-15]>>3),s1=ROR(w[i-2],17)^ROR(w[i-2],19)^(w[i-2]>>10);w[i]=w[i-16]+s0+w[i-7]+s1;}
  a=h[0];b=h[1];c=h[2];d=h[3];e=h[4];f=h[5];g=h[6];hh=h[7];
  for(int i=0;i<64;i++){uint32_t S1=ROR(e,6)^ROR(e,11)^ROR(e,25),ch=(e&f)^(~e&g),t1=hh+S1+ch+K256[i]+w[i],S0=ROR(a,2)^ROR(a,13)^ROR(a,22),mj=(a&b)^(a&c)^(b&c),t2=S0+mj;
    hh=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;}
  h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
}
static int sha256_file(const char *fn,char *out){            /* out: 65 bytes hex; returns 0 on success */
  FILE *f=fopen(fn,"rb"); if(!f) return -1;
  uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
  unsigned char buf[64]; size_t got; uint64_t total=0;
  while((got=fread(buf,1,64,f))==64){ sha256_block(h,buf); total+=64; }
  total+=got; buf[got++]=0x80;
  if(got>56){ memset(buf+got,0,64-got); sha256_block(h,buf); got=0; }
  memset(buf+got,0,56-got); uint64_t bits=total*8; for(int i=0;i<8;i++)buf[56+i]=(unsigned char)(bits>>(56-8*i));
  sha256_block(h,buf); fclose(f);
  for(int i=0;i<8;i++)sprintf(out+8*i,"%08x",h[i]);
  return 0;
}
static u64 rs=88172645463325252ULL;
static inline u64 rnd(u64 *s){ *s^=*s<<13; *s^=*s>>7; *s^=*s<<17; return *s; }
static double probe(u64 *P, int r, u64 *s){
  if(r<=2) return 1.0;
  if(popc(P,W)<r) return 1.0;
  u64 B[MAXW]; gpeel(P,r,B);
  int b=popc(B,W); if(b==0) return 1.0;
  int j=rnd(s)%b, v=-1;
  for(int k=0;k<=j;k++){ v=first(B,W); B[v>>6]&=~(1ULL<<(v&63)); if(k<j) P[v>>6]&=~(1ULL<<(v&63)); }
  u64 N[MAXW]; for(int i=0;i<W;i++)N[i]=P[i]&adj[v][i];
  return 1.0 + b*probe(N,r-1,s);
}
static int expand(u64 *P, int r, int *stack, int depth, u64 *nodes){
  const int w=tW;
  (*nodes)++;
  if(found) return 0;
  if(r==0) return 1;
  int cnt=popc(P,w); if(cnt<r) return 0;
  if(r==1){ stack[depth]=first(P,w); return 1; }
  if(r==2){
    u64 Q[MAXW]; memcpy(Q,P,w*8); int v;
    while((v=first(Q,w))>=0){ Q[v>>6]&=~(1ULL<<(v&63)); const u64 *nv=tadj+(size_t)v*w;
      for(int i=0;i<w;i++){ u64 x=Q[i]&nv[i]; if(x){ stack[depth]=v; stack[depth+1]=i*64+__builtin_ctzll(x); return 1; } } }
    return 0;
  }
  u64 B[MAXW], N[MAXW]; peel(P,r,B);
  for(int i=0;i<w;i++) while(B[i]){
    int b=__builtin_ctzll(B[i]); int v=i*64+b; B[i]&=~(1ULL<<b);
    const u64 *nv=tadj+(size_t)v*w;
    for(int j=0;j<w;j++)N[j]=P[j]&nv[j];
    stack[depth]=v;
    if(expand(N,r-1,stack,depth+1,nodes)) return 1;
    P[i]&=~(1ULL<<b);
    if(found) return 0;
  }
  return 0;
}
typedef struct { int split, m, w, nch, remaining; int *L; u64 *la; u64 *all; int *chl; char *chdone; double *chw; u64 sum; } Root;
typedef struct { int k, c; double w; } Unit;
static int cmpunit(const void*a,const void*b){ double x=((const Unit*)a)->w, y=((const Unit*)b)->w; return x<y?1:(x>y?-1:0); }
static void build_local(const u64 *Pk, Root *R){               /* induced subgraph on the candidates of one root, same vertex order */
  int m=popc(Pk,W); R->m=m; R->L=malloc((m+1)*sizeof(int));
  { u64 Q[MAXW]; memcpy(Q,Pk,W*8); int v,i=0; while((v=first(Q,W))>=0){ Q[v>>6]&=~(1ULL<<(v&63)); R->L[i++]=v; } }
  int w=(m+63)/64; if(w<1)w=1; R->w=w;
  R->la=calloc((size_t)(m+1)*w,sizeof(u64));
  for(int a=0;a<m;a++)for(int b=0;b<m;b++) if((adj[R->L[a]][R->L[b]>>6]>>(R->L[b]&63))&1) R->la[(size_t)a*w+(b>>6)]|=1ULL<<(b&63);
}
static void iso_now(char *buf,size_t sz){ time_t t=time(NULL); struct tm tmv; localtime_r(&t,&tmv); strftime(buf,sz,"%Y-%m-%dT%H:%M:%S%z",&tmv); }
static const char *progfn; static int done_all=0, ndone=0, nb=0, haveprobes=0; static double estdone=0, esttot=0, lastprog=-1e9, progsec=20;
static void write_progress(int force_){
  if(!progfn) return;
  if(!force_ && omp_get_wtime()-lastprog<progsec) return;
  lastprog=omp_get_wtime(); FILE*pf=fopen(progfn,"a"); if(!pf) return;
  char tb[64]; iso_now(tb,sizeof tb);
  double fr=(haveprobes&&esttot>0)?estdone/esttot:(double)ndone/(nb>0?nb:1);
  if(done_all) fr=1.0; else if(fr>0.9999) fr=0.9999;
  fprintf(pf,"done=%.4f t=%s\n",fr,tb); fclose(pf);
}
int main(int argc,char**argv){
  int legacy_ok=0;                                         /* --accept-legacy-done: take a done-file that has no header */
  { int k=0; for(int i=0;i<argc;i++){ if(strcmp(argv[i],"--accept-legacy-done")==0) legacy_ok=1; else argv[k++]=argv[i]; } argc=k; }
  if(argc<4){fprintf(stderr,"usage: fclq_fast FILE T c|i [threads] [probes] [donefile] [--accept-legacy-done]\n  env: ONLY=k (one root), SPLIT_NODES, SPLITM, WORK_PROGRESS=file, PROGRESS_SEC\n");return 2;}
  int T=atoi(argv[2]); char mode=argv[3][0]; int th=argc>4?atoi(argv[4]):4; long probes=argc>5?atol(argv[5]):0;
  const char *donefn=argc>6?argv[6]:NULL; int only=getenv("ONLY")?atoi(getenv("ONLY")):-1;
  progfn=getenv("WORK_PROGRESS"); if(progfn&&!*progfn)progfn=NULL;
  if(getenv("PROGRESS_SEC")) progsec=atof(getenv("PROGRESS_SEC"));
  double splitnodes=getenv("SPLIT_NODES")?atof(getenv("SPLIT_NODES")):2e7; int splitm=getenv("SPLITM")?atoi(getenv("SPLITM")):200;
  if(progfn&&probes<=0){probes=2000; fprintf(stderr,"note: WORK_PROGRESS set, probes defaulted to 2000 so progress is measured in estimated nodes\n");}
  haveprobes=probes>0;
  if(T>64||T<2){fprintf(stderr,"refused: T=%d is outside 2..64 (stack and witness arrays hold 64)\n",T);return 2;}
  if(mode!='c'&&mode!='i'){fprintf(stderr,"refused: mode must be c or i\n");return 2;}
  FILE*f=fopen(argv[1],"r"); if(!f){perror("open");return 2;}
  char *line=malloc(1<<16); int rows=0; char **M=NULL;
  while(fgets(line,1<<16,f)){ int L=strlen(line); while(L>0 ? (line[L-1]=='\n'||line[L-1]=='\r') : 0)line[--L]=0; {int k=0;for(int q=0;q<L;q++)if(line[q]!=' ')line[k++]=line[q];line[k]=0;L=k;} if(!L)continue;
    M=realloc(M,(rows+1)*sizeof(char*)); M[rows]=strdup(line); rows++; }
  fclose(f); n=rows; W=(n+63)/64; if(W>MAXW){fprintf(stderr,"too big\n");return 2;}
  long edges=0;
  for(int i=0;i<n;i++){ if((int)strlen(M[i])!=n){fprintf(stderr,"row %d length %zu != %d\n",i,strlen(M[i]),n);return 2;}
    if(M[i][i]!='0'){fprintf(stderr,"nonzero diagonal at %d\n",i);return 2;}
    for(int j=0;j<n;j++){ if(M[i][j]!='0'){ if(M[i][j]!='1'){fprintf(stderr,"bad char\n");return 2;} } if(M[i][j]!=M[j][i]){fprintf(stderr,"not symmetric %d %d\n",i,j);return 2;} if(M[i][j]=='1')edges++; } }
  edges/=2;
  adj=calloc(n,sizeof(*adj));
  for(int i=0;i<n;i++)for(int j=0;j<n;j++) if(i!=j){ int e=(M[i][j]=='1'); if(mode=='i')e=!e; if(e)adj[i][j>>6]|=1ULL<<(j&63); }
  printf("file=%s n=%d edges=%ld symmetric=yes zero_diag=yes mode=%s T=%d threads=%d\n",argv[1],n,edges,mode=='i'?"independent":"clique",T,th);
  fflush(stdout);
  u64 P[MAXW]; memset(P,0,sizeof P); for(int i=0;i<n;i++)P[i>>6]|=1ULL<<(i&63);
  u64 B[MAXW]; gpeel(P,T,B);
  nb=popc(B,W); int *bv=malloc(nb*sizeof(int)); u64 (*PP)[MAXW]=calloc(nb,sizeof(*PP));
  { int v,k=0; while((v=first(B,W))>=0){ B[v>>6]&=~(1ULL<<(v&63)); bv[k]=v; for(int i=0;i<W;i++)PP[k][i]=P[i]&adj[v][i]; P[v>>6]&=~(1ULL<<(v&63)); k++; } }
  printf("root: %d branch vertices after peeling %d colour classes\n",nb,T-1); fflush(stdout);
  /* resume: read finished roots and finished children */
  char shahex[65]; if(sha256_file(argv[1],shahex)){perror("sha256");return 2;}
  char hdr[256]; snprintf(hdr,sizeof hdr,"# fclq_fast sha256=%s n=%d edges=%ld T=%d mode=%c",shahex,n,edges,T,mode);
  u64 total=0; u64 *dn=calloc(nb,sizeof(u64)); char *isdone=calloc(nb,1); char *force=calloc(nb,1); int nres=0; int *v2k=malloc(n*sizeof(int));
  int ncr=0, capcr=0; int *crk=NULL, *cru=NULL; u64 *crn=NULL;               /* child records read from the done-file */
  for(int i=0;i<n;i++)v2k[i]=-1;
  for(int k=0;k<nb;k++)v2k[bv[k]]=k;
  FILE *df=NULL;
  if(donefn){
    FILE *r=fopen(donefn,"r");
    if(r){
      { long pos=ftell(r); if(fgets(line,1<<16,r)){ size_t ll=strlen(line);
          if(line[0]=='#'){ if(ll==0||line[ll-1]!='\n'){fprintf(stderr,"REFUSED: done-file %s has a torn header line\n",donefn);return 2;}
            line[ll-1]=0; if(strcmp(line,hdr)!=0){fprintf(stderr,"REFUSED: done-file header does not match this run.\n  file: %s\n  this: %s\n",line,hdr);return 2;} }
          else { if(!legacy_ok){fprintf(stderr,"REFUSED: done-file %s has no header line (legacy file); pass --accept-legacy-done to use it anyway\n",donefn);return 2;}
            fseek(r,pos,SEEK_SET); } } }
      while(fgets(line,1<<16,r)){ if(line[0]=='#') continue; int v=-1,u=-1; unsigned long long nd=0; char *p;
        size_t ll=strlen(line); if(ll==0||line[ll-1]!='\n') continue;            /* a torn last line is ignored */
        if(line[0]=='C'&&line[1]==' '){ char okw[8]=""; if(sscanf(line+2,"%d %d %llu %7s",&v,&u,&nd,okw)!=4||strcmp(okw,"ok")!=0) continue;
          if(v<0||v>=n||v2k[v]<0||u<0||u>=n){fprintf(stderr,"done-file child record names vertex %d/%d, not part of this problem\n",v,u);return 2;}
          if(ncr==capcr){capcr=capcr?2*capcr:1024; crk=realloc(crk,capcr*sizeof(int)); cru=realloc(cru,capcr*sizeof(int)); crn=realloc(crn,capcr*sizeof(u64));}
          crk[ncr]=v2k[v]; cru[ncr]=u; crn[ncr]=nd; ncr++; force[v2k[v]]=1; continue; }
        if(strncmp(line,"ROOT",4)==0){ char *q=strstr(line,"nodes="); p=strstr(line," v="); if(!p||!q)continue; v=atoi(p+3); nd=strtoull(q+6,NULL,10); }
        else { char okw[8]=""; if(sscanf(line,"%d %llu %7s",&v,&nd,okw)!=3||strcmp(okw,"ok")!=0) continue; }   /* a record counts only with its end marker */
        if(v<0||v>=n||v2k[v]<0){fprintf(stderr,"done-file names vertex %d, which is not a root branch of this problem\n",v);return 2;}
        if(!isdone[v2k[v]]){isdone[v2k[v]]=1; dn[v2k[v]]=nd; total+=nd; nres++;} }
      fclose(r); }
    { FILE *t=fopen(donefn,"r"); int lastc='\n'; if(t){ if(fseek(t,-1,SEEK_END)==0) lastc=fgetc(t); fclose(t); }
      df=fopen(donefn,"a"); if(!df){perror("donefile");return 2;}
      { struct stat st; if(stat(donefn,&st)==0&&st.st_size==0){ fprintf(df,"%s\n",hdr); fflush(df); fsync(fileno(df)); lastc='\n'; } }
      if(lastc!='\n'){ fputc('\n',df); fflush(df); } }                     /* close a torn last line before appending */
  }
  double t0=omp_get_wtime();
  omp_set_num_threads(th);
  double *est=calloc(nb,sizeof(double));
  if(probes>0){
    #pragma omp parallel for schedule(dynamic,1)
    for(int k=0;k<nb;k++){ u64 s=rs^((u64)(k+1)*0x9E3779B97F4A7C15ULL); double a=0;
      for(long p=0;p<probes;p++){ u64 N[MAXW]; memcpy(N,PP[k],W*8); a+=probe(N,T-1,&s); }
      est[k]=1.0+a/probes; }
    for(int k=0;k<nb;k++) esttot+=est[k];
    printf("ESTIMATE: %.3e nodes over %d root branches (%ld probes each, %.1fs)\n",esttot,nb,probes,omp_get_wtime()-t0); fflush(stdout);
  }
  /* second-level split of large roots */
  Root *R=calloc(nb,sizeof(Root)); int nsplit=0;
  if(T-1>=3){
    #pragma omp parallel for schedule(dynamic,1) reduction(+:nsplit)
    for(int k=0;k<nb;k++){
      if(isdone[k]) continue;
      int want = force[k] || (probes>0 ? est[k]>=splitnodes : popc(PP[k],W)>=splitm);
      if(!want) continue;
      if(popc(PP[k],W)<T-1) continue;                                          /* trivial root: one node, no children */
      build_local(PP[k],&R[k]); tW=R[k].w; tadj=R[k].la;
      u64 N[MAXW],Bl[MAXW]; memset(N,0,sizeof N); for(int a=0;a<R[k].m;a++)N[a>>6]|=1ULL<<(a&63);
      peel(N,T-1,Bl);
      int nc=0; for(int i=0;i<R[k].w;i++)nc+=__builtin_popcountll(Bl[i]);
      if(nc==0){ free(R[k].la); free(R[k].L); R[k].la=NULL; R[k].L=NULL; continue; }   /* nothing to split: run as a whole root */
      R[k].nch=nc; R[k].chl=malloc((nc+1)*sizeof(int)); R[k].chdone=calloc(nc+1,1); R[k].chw=calloc(nc+1,sizeof(double));
      { int c=0; for(int i=0;i<R[k].w;i++){ u64 x=Bl[i]; while(x){ R[k].chl[c++]=i*64+__builtin_ctzll(x); x&=x-1; } } }
      R[k].all=malloc(R[k].w*8); memcpy(R[k].all,N,R[k].w*8);
      R[k].split=1; R[k].remaining=nc; nsplit++;
      if(probes>0 && nc>0){                                                     /* child weights: probes on the global graph, scaled to the root estimate */
        u64 s=rs^((u64)(k+1)*0xD1B54A32D192ED03ULL); long pc=probes/nc; if(pc<20)pc=20; double sum=0;
        u64 Pc[MAXW]; memcpy(Pc,PP[k],W*8);
        for(int c=0;c<nc;c++){ int gv=R[k].L[R[k].chl[c]]; double a=0;
          for(long p=0;p<pc;p++){ u64 Nn[MAXW],Pt[MAXW]; memcpy(Pt,Pc,W*8); for(int i=0;i<W;i++)Nn[i]=Pt[i]&adj[gv][i]; a+=probe(Nn,T-2,&s); }
          R[k].chw[c]=a/pc; sum+=R[k].chw[c]; Pc[gv>>6]&=~(1ULL<<(gv&63)); }
        for(int c=0;c<nc;c++)R[k].chw[c]*=(est[k]>1?est[k]-1:1)/sum; }
    }
  }
  /* apply child records */
  for(int q=0;q<ncr;q++){ int k=crk[q]; if(isdone[k]) continue;
    if(!R[k].split){fprintf(stderr,"done-file has child records for root vertex %d, which cannot be split here\n",bv[k]);return 2;}
    int c=-1; for(int j=0;j<R[k].nch;j++) if(R[k].L[R[k].chl[j]]==cru[q]){c=j;break;}
    if(c<0){fprintf(stderr,"done-file child %d is not a child of root %d\n",cru[q],bv[k]);return 2;}
    if(!R[k].chdone[c]){R[k].chdone[c]=1; R[k].remaining--; R[k].sum+=crn[q]; total+=crn[q];} }
  for(int k=0;k<nb;k++) if(R[k].split&&!isdone[k]&&R[k].remaining==0){ isdone[k]=1; total+=1; nres++; if(df){ fprintf(df,"%d %llu ok\n",bv[k],(unsigned long long)(R[k].sum+1)); fflush(df); } }   /* all children were already in (killed before the root record) */
  if(donefn){ printf("RESUME: %d of %d root branches already finished (%.3e nodes incl. finished children) per %s; %d roots split into child units\n",nres,nb,(double)total,donefn,nsplit); fflush(stdout); }
  else if(nsplit){ printf("split: %d roots cut into child units\n",nsplit); fflush(stdout); }
  /* units */
  int nu=0; Unit *U=malloc((size_t)(nb+1)*sizeof(Unit)); int capu=nb+1;
  for(int k=0;k<nb;k++){
    if(isdone[k]){ estdone+=est[k]; continue; }
    if(only>=0 && k!=only) continue;
    if(R[k].split){
      for(int c=0;c<R[k].nch;c++){ if(R[k].chdone[c]){ estdone+=R[k].chw[c]; continue; }
        if(nu==capu){capu*=2;U=realloc(U,(size_t)capu*sizeof(Unit));} U[nu].k=k;U[nu].c=c;U[nu].w=R[k].chw[c]; nu++; } }
    else { if(nu==capu){capu*=2;U=realloc(U,(size_t)capu*sizeof(Unit));} U[nu].k=k;U[nu].c=-1;U[nu].w=est[k]; nu++; }
  }
  if(probes>0){ qsort(U,nu,sizeof(Unit),cmpunit); printf("units: %d to run (largest first)\n",nu); fflush(stdout); }
  ndone=nres; u64 cum=total; double lastsync=omp_get_wtime();
  write_progress(1);
  #pragma omp parallel for schedule(dynamic,1)
  for(int q=0;q<nu;q++){
    int k=U[q].k, c=U[q].c;
    if(found) continue;
    u64 nodes=0; int stack[64]; int fnd=0;
    if(c<0){
      Root X; memset(&X,0,sizeof X); build_local(PP[k],&X);
      tW=X.w; tadj=X.la; u64 N[MAXW]; memset(N,0,sizeof N); for(int a=0;a<X.m;a++)N[a>>6]|=1ULL<<(a&63);
      if(expand(N,T-1,stack,1,&nodes)){ fnd=1;
        #pragma omp critical
        { if(!found){ found=1; witness[0]=bv[k]; for(int a=1;a<T;a++)witness[a]=X.L[stack[a]]; } } }
      free(X.la); free(X.L);
    } else {
      Root *Z=&R[k]; tW=Z->w; tadj=Z->la; u64 N[MAXW]; memcpy(N,Z->all,Z->w*8);
      for(int j=0;j<c;j++){ int b=Z->chl[j]; N[b>>6]&=~(1ULL<<(b&63)); }
      const u64 *nv=Z->la+(size_t)Z->chl[c]*Z->w; for(int j=0;j<Z->w;j++)N[j]&=nv[j];
      stack[1]=Z->chl[c];
      if(expand(N,T-2,stack,2,&nodes)){ fnd=1;
        #pragma omp critical
        { if(!found){ found=1; witness[0]=bv[k]; for(int a=1;a<T;a++)witness[a]=Z->L[stack[a]]; } } }
    }
    if(fnd) continue;
    #pragma omp critical
    {
      total+=nodes; cum+=nodes;
      int rootdone=0; u64 rootnodes=nodes;
      if(c<0){ rootdone=1; estdone+=est[k]; }
      else { Root *Z=&R[k]; estdone+=U[q].w; Z->sum+=nodes; Z->remaining--;
        if(df&&!found){ fprintf(df,"C %d %d %llu ok\n",bv[k],Z->L[Z->chl[c]],(unsigned long long)nodes); fflush(df); }
        if(Z->remaining==0){ rootdone=1; rootnodes=Z->sum+1; total+=1; cum+=1; estdone+=(est[k]>1?1:est[k]); } }
      if(rootdone){ ndone++;
        if(df&&!found){ fprintf(df,"%d %llu ok\n",bv[k],(unsigned long long)rootnodes); fflush(df); }
        if(probes>0) printf("ROOT %d/%d v=%d nodes=%llu est=%.3e cum_nodes=%.3e est_share_done=%.2f%% wall=%.1fs\n",ndone,nb,bv[k],(unsigned long long)rootnodes,est[k],(double)cum,100.0*estdone/esttot,omp_get_wtime()-t0);
        else printf("ROOT %d/%d v=%d nodes=%llu cum_nodes=%.3e wall=%.1fs\n",ndone,nb,bv[k],(unsigned long long)rootnodes,(double)cum,omp_get_wtime()-t0);
        fflush(stdout);
        if(c>=0){ free(R[k].la); free(R[k].L); free(R[k].all); R[k].la=NULL; } }
      if(df && omp_get_wtime()-lastsync>=60){ fsync(fileno(df)); lastsync=omp_get_wtime(); }
      write_progress(0);
    }
  }
  if(df){ fflush(df); fsync(fileno(df)); }
  done_all=1; write_progress(1);
  printf("nodes=%llu wall=%.1fs\n",(unsigned long long)total,omp_get_wtime()-t0);
  if(found){
    int ok=1; for(int a=0;a<T;a++)for(int b=a+1;b<T;b++){ int x=witness[a],y=witness[b]; if(x==y||!((adj[x][y>>6]>>(y&63))&1))ok=0; }
    printf("witness:"); for(int a=0;a<T;a++)printf(" %d",witness[a]); printf("  verified=%s\n",ok?"yes":"NO");
    printf("RESULT: %s of size %d exists: YES\n",mode=='i'?"independent set":"clique",T);
  } else if(only>=0) printf("PARTIAL: only root %d was run\n",only);
  else printf("RESULT: %s of size %d exists: no\n",mode=='i'?"independent set":"clique",T);
  return 0;
}
