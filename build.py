"""build.py: rebuild Q1289 = C(1289, 7, {0,2}) from its definition and check every input the three exact checkers used.
Standard library only.  Run from this folder:  python3 build.py
  1. Builds the graph (x ~ y iff log_6(y - x) mod 7 is 0 or 2; 6 is a primitive root mod 1289) and compares it byte for
     byte with Q1289.txt and Q1289.adj.
  2. Checks that the graph is undirected and that x -> x + 1 and x -> h x (h = 6^7) are automorphisms, and splits the
     920 non-neighbours of 0 into orbits under multiplication by the 184 seventh powers.
  3. chk inputs: rebuilds sub_1289_c<c>.adj (common non-neighbours of 0 and c, one per orbit) and compares each sha256
     with the hash that chk's own LOG.txt recorded (logs/chk_K28, logs/chk_K27).
  4. fclq_fast inputs: rebuilds the five reduced orbit files in orbits/ (complement of G - N[0], neighbourhood of each
     root minus the vertices of earlier orbits) and compares them byte for byte.  Those files were first written with
     nauty; this step checks them without nauty.
  5. clq inputs: checks that each task in logs/clq is the right vertex set (K6: N(0); I30, I29 and I28: the common
     non-neighbours of 0 and one representative, the five tasks covering the five orbits once each).
Any mismatch stops with an AssertionError.  python3 build.py --write work  also writes the five chk input files."""
import glob, hashlib, os, re

q, e, S, g = 1289, 7, {0, 2}, 6
HERE = os.path.dirname(os.path.abspath(__file__))
P = lambda *a: os.path.join(HERE, *a)
sha = lambda b: hashlib.sha256(b).hexdigest()

# 1. the graph
assert q - 1 == 2 ** 3 * 7 * 23 and all(pow(g, (q - 1) // f, q) != 1 for f in (2, 7, 23)), "6 is not a primitive root"
log = [None] * q
x = 1
for k in range(q - 1):
    log[x] = k
    x = x * g % q
D = {d for d in range(1, q) if log[d] % e in S}
rows = [''.join('1' if (y != x and (y - x) % q in D) else '0' for y in range(q)) for x in range(q)]
txt = ('\n'.join(rows) + '\n').encode()
assert open(P('Q1289.txt'), 'rb').read() == txt, "Q1289.txt differs from the definition"
assert open(P('Q1289.adj'), 'rb').read() == b'1289\n' + txt, "Q1289.adj differs from the definition"
print(f"1. Q1289.txt and Q1289.adj equal C(1289, 7, {{0,2}}) with g = 6: {len(D)}-regular, sha256(.adj) {sha(b'1289' + chr(10).encode() + txt)}")

# 2. symmetry and orbits
assert all((-d) % q in D for d in D), "not undirected"
h = pow(g, e, q)
mult = sorted({pow(h, k, q) for k in range(q - 1)})
assert len(mult) == 184 and all(a * d % q in D for a in mult for d in D), "x -> h x is not an automorphism"
M = [v for v in range(1, q) if v not in D]            # non-neighbours of 0
orb, reps = {}, []
for v in M:
    if v not in orb:
        reps.append(v)
        for a in mult:
            orb[a * v % q] = v
assert len(M) == 920 and len(reps) == 5 and set(orb) == set(M)
A = lambda u, v: rows[u][v] == '1'
common = {c: [v for v in M if v != c and not A(c, v)] for c in reps}
print(f"2. translation and x -> {h}x are automorphisms; 920 non-neighbours of 0 in 5 orbits of 184, representatives {reps}")

# 3. chk sub files, against the hashes chk recorded
def adj_bytes(vs):
    return (f"{len(vs)}\n" + ''.join(''.join(rows[a][b] for b in vs) + '\n' for a in vs)).encode()
nchk = 0
for K in ('chk_K28', 'chk_K27', 'chk_control_K25'):
    for d in sorted(glob.glob(P('logs', K, 'sub_1289_c*'))):
        c = int(re.search(r'_c(\d+)$', d).group(1))
        assert c in reps, d
        logged = re.search(r'([0-9a-f]{64})\s+sub_1289_c%d\.adj' % c, open(os.path.join(d, 'LOG.txt')).read()).group(1)
        assert sha(adj_bytes(common[c])) == logged, f"{d}: rebuilt sub file hash differs from chk's LOG.txt"
        nchk += 1
for K in ('chk_K28', 'chk_K27'):
    assert sorted(int(re.search(r'_c(\d+)$', d).group(1)) for d in glob.glob(P('logs', K, 'sub_1289_c*'))) == sorted(reps), K
print(f"3. {nchk} chk sub files rebuilt; every sha256 equals the one in chk's LOG.txt; K28 and K27 each cover all 5 orbits")

# 4. fclq_fast reduced orbit files
X = M                                                  # G - N[0], vertices in increasing order; index i <-> X[i]
cleared = set()
files = sorted(glob.glob(P('orbits', 'orbit*_root*.txt')))
assert len(files) == 5
for fn in files:
    r = X[int(re.search(r'root(\d+)', fn).group(1))]
    keep = [v for v in X if v != r and not A(r, v) and orb[v] not in cleared]   # complement-neighbours of r
    body = ''.join(''.join('0' if a == b else ('0' if A(a, b) else '1') for b in keep) + '\n' for a in keep).encode()
    assert open(fn, 'rb').read() == body, f"{fn} differs from the rebuilt reduced file"
    cleared.add(orb[r])
assert cleared == set(reps)
print("4. the 5 fclq_fast orbit files rebuilt byte for byte without nauty; their roots cover all 5 orbits")

# 5. clq task files
def task(name):
    t = open(P('logs', 'clq', name + '.task')).read().split()
    need, m, vs = int(t[0]), int(t[1]), list(map(int, t[2:]))
    assert len(vs) == m
    return need, vs
need, vs = task('Q1289_K6')
assert need == 5 and vs == sorted(D)
for t, nd in ((30, 28), (29, 27), (28, 26)):
    hit = []
    for o in range(5):
        need, vs = task(f'Q1289_I{t}_o{o}')
        assert need == nd
        c = [c for c in reps if common[c] == vs]
        assert len(c) == 1, f"I{t}_o{o} is not a representative's set"
        hit.append(c[0])
    assert sorted(hit) == sorted(reps), f"I{t} tasks do not cover the 5 orbits once each"
print("5. clq tasks: K6 = clique of 5 in N(0); I30 (need 28), I29 (need 27) and I28 (need 26) each cover the 5 orbits once")
print("ALL CHECKS PASSED")

# --write DIR: write the five chk input files (used by reproduce.sh full)
import sys
if '--write' in sys.argv:
    out = sys.argv[sys.argv.index('--write') + 1]
    os.makedirs(out, exist_ok=True)
    for c in reps:
        open(os.path.join(out, f'sub_1289_c{c}.adj'), 'wb').write(adj_bytes(common[c]))
    print(f"wrote 5 chk input files sub_1289_c<c>.adj to {out}")
