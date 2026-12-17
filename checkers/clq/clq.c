// Independent exact clique decision code (bitset branch and bound with greedy colouring bound).
// usage: clq graph.adj comp tasks.txt threads
//   graph.adj: first line n, then n rows of 0/1.  comp=1 works in the complement (independent sets).
//   tasks.txt: each line "need k v1 ... vk": is there a clique of size `need` inside the induced subgraph on v1..vk?
// Output per task: "TASK t need N m M NONE nodes X" or "TASK t need N m M FOUND nodes X : vertices"
// (a witness is checked again here before it is printed).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <omp.h>
typedef uint64_t u64;
static int n; static unsigned char *A;
#define ADJ(a,b) A[(size_t)(a)*n+(b)]
static int m, W, need; static u64 *nb; // subgraph bitsets, m x W
static volatile int found; static int *wit; static int witn;
typedef struct { u64 *P; int *ord, *col; int *cur; unsigned long long nodes; } TS;
// look for a clique of total size `need`; current size `size` (vertices in t->cur); candidates in P (level d)
static void expand(TS*t,int d,int size){
  if(found) return;
  t->nodes++;
  u64 *P=t->P+(size_t)d*W; int *ord=t->ord+(size_t)d*m, *col=t->col+(size_t)d*m;
  int kmin=need-size; // only a vertex with colour >= kmin can extend the current clique to size `need`
  u64 Q[W],R[W]; memcpy(Q,P,sizeof(u64)*W);
  int cnt=0,k=0;
  for(;;){
    int any=0; for(int i=0;i<W;i++) if(Q[i]){any=1;break;}
    if(!any)break;
    k++; memcpy(R,Q,sizeof(u64)*W);
    for(int i=0;i<W;i++){
      while(R[i]){
        int b=__builtin_ctzll(R[i]); int v=i*64+b;
        R[i]&=~(1ULL<<b); Q[i]&=~(1ULL<<b);
        const u64*nv=nb+(size_t)v*W;
        for(int j=i;j<W;j++) R[j]&=~nv[j];
        if(k>=kmin){ord[cnt]=v;col[cnt]=k;cnt++;}
      }
    }
  }
  u64 *NP=t->P+(size_t)(d+1)*W;
  for(int x=cnt-1;x>=0;x--){
    if(size+col[x]<need) return;
    int v=ord[x]; t->cur[size]=v;
    if(size+1==need){
      #pragma omp critical
      { if(!found){found=1; witn=need; memcpy(wit,t->cur,sizeof(int)*need);} }
      return;
    }
    const u64*nv=nb+(size_t)v*W; int ne=0;
    for(int i=0;i<W;i++){NP[i]=P[i]&nv[i]; ne|=(NP[i]!=0);}
    if(ne) expand(t,d+1,size+1);
    if(found) return;
    P[v>>6]&=~(1ULL<<(v&63));
  }
}
int main(int argc,char**argv){
  if(argc<5){fprintf(stderr,"usage\n");return 2;}
  FILE*f=fopen(argv[1],"r"); if(!f||fscanf(f,"%d",&n)!=1) return 2;
  int comp=atoi(argv[2]); int nt=atoi(argv[4]);
  A=malloc((size_t)n*n); char *row=malloc(n+2);
  for(int i=0;i<n;i++){ if(fscanf(f,"%s",row)!=1||(int)strlen(row)!=n) return 2;
    for(int j=0;j<n;j++){ int a=row[j]=='1'; if(comp) a=(i!=j)&&!a; ADJ(i,j)=a; } }
  fclose(f);
  for(int i=0;i<n;i++){ if(ADJ(i,i)) return 3; for(int j=0;j<n;j++) if(ADJ(i,j)!=ADJ(j,i)) return 3; }
  FILE*tf=fopen(argv[3],"r"); if(!tf) return 2;
  int tno=0,k; int *c=malloc(sizeof(int)*n), *ordv=malloc(sizeof(int)*n), *deg=malloc(sizeof(int)*n);
  char *rem=malloc(n); wit=malloc(sizeof(int)*(n+1));
  unsigned long long total=0; int nfound=0, nnone=0;
  while(fscanf(tf,"%d %d",&need,&k)==2){
    if(k<0||k>n) return 2;
    for(int i=0;i<k;i++) if(fscanf(tf,"%d",&c[i])!=1||c[i]<0||c[i]>=n) return 2;
    m=k; found=0; witn=0; unsigned long long nodes=0;
    if(need<=0){ found=1; }
    else if(m>=need){
      // degeneracy order: repeatedly remove a minimum degree vertex; it takes the LAST free position
      for(int i=0;i<m;i++){deg[i]=0;rem[i]=0;for(int j=0;j<m;j++)deg[i]+=ADJ(c[i],c[j]);}
      for(int pos=m-1;pos>=0;pos--){
        int b=-1; for(int i=0;i<m;i++) if(!rem[i]&&(b<0||deg[i]<deg[b])) b=i;
        rem[b]=1; ordv[pos]=c[b]; for(int j=0;j<m;j++) if(!rem[j]&&ADJ(c[b],c[j])) deg[j]--;
      }
      W=(m+63)/64; nb=calloc((size_t)m*W,sizeof(u64));
      for(int i=0;i<m;i++)for(int j=0;j<m;j++) if(ADJ(ordv[i],ordv[j])) nb[(size_t)i*W+(j>>6)]|=1ULL<<(j&63);
      if(need==1){ found=1; witn=1; wit[0]=0; }
      else {
        #pragma omp parallel num_threads(nt) reduction(+:nodes)
        {
          TS t; t.P=malloc(sizeof(u64)*W*(need+2)); t.ord=malloc(sizeof(int)*(size_t)m*(need+2));
          t.col=malloc(sizeof(int)*(size_t)m*(need+2)); t.cur=malloc(sizeof(int)*(need+2)); t.nodes=0;
          // top level: every clique has exactly one vertex of highest position i;
          // the other vertices lie in N(i) among positions below i
          #pragma omp for schedule(dynamic,1)
          for(int i=m-1;i>=0;i--){
            if(found) continue;
            u64*P=t.P; int ne=0;
            for(int j=0;j<W;j++) P[j]=0;
            for(int j=0;j<i;j++) if((nb[(size_t)i*W+(j>>6)]>>(j&63))&1ULL) {P[j>>6]|=1ULL<<(j&63); ne++;}
            if(ne<need-1) continue;
            t.cur[0]=i; expand(&t,0,1);
          }
          nodes+=t.nodes;
          free(t.P);free(t.ord);free(t.col);free(t.cur);
        }
      }
      if(found){ for(int i=0;i<witn;i++) wit[i]=ordv[wit[i]]; }
      free(nb);
    }
    total+=nodes;
    if(found){
      nfound++;
      if(need>0){ if(witn!=need){printf("BUG\n");return 4;}
        for(int i=0;i<witn;i++)for(int j=0;j<i;j++) if(!ADJ(wit[i],wit[j])||wit[i]==wit[j]){printf("BUG witness\n");return 4;} }
      printf("TASK %d need %d m %d FOUND nodes %llu :",tno,need,m,nodes);
      for(int i=0;i<witn;i++)printf(" %d",wit[i]);
      printf("\n");
    } else { nnone++; printf("TASK %d need %d m %d NONE nodes %llu\n",tno,need,m,nodes); }
    fflush(stdout); tno++;
  }
  if(!feof(tf)){printf("PARSE ERROR\n");return 5;}
  printf("SUMMARY tasks %d found %d none %d nodes %llu\n",tno,nfound,nnone,total);
  return 0;
}
