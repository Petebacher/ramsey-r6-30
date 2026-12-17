#!/bin/bash
# reproduce.sh [quick]: check hashes, rebuild the graph and every checker input, compile the three exact checkers and
# run their controls.  Without "quick" it then reruns every exact search (about 1,200 CPU-hours in all; see README).
# Needs python3 and gcc with OpenMP.  THREADS=N sets the thread count (default 8).
set -eu
cd "$(dirname "$0")"
TH=${THREADS:-8}
sha256sum -c --quiet SHA256SUMS && echo "hashes OK"
python3 -I build.py --write work
gcc -O3 -o work/chk checkers/chk/chk.c
gcc -O3 -march=native -fopenmp -o work/fclq_fast checkers/fclq_fast/fclq_fast.c -lm
gcc -O3 -march=native -fopenmp -o work/clq checkers/clq/clq.c
cp checkers/chk/runchk.sh work/
echo "== clq: no K6 (no 5-clique inside N(0)); controls: a K5 and an independent 27-set exist"
work/clq Q1289.adj 0 logs/clq/Q1289_K6.task $TH | tail -1
work/clq Q1289.adj 0 logs/clq/Q1289_POSK5.task $TH | tail -1
work/clq Q1289.adj 1 logs/clq/Q1289_POSI27.task $TH | tail -1
echo "== chk control: an independent 25-set in sub_1289_c14 with lowest vertex 0 (FOUND expected)"
work/chk work/sub_1289_c14.adj i 25 0 1 || true
echo "== fclq_fast control: a clique of 24 in orbit000 (YES expected), and the two smallest orbit files at 28, 27 and 26"
work/fclq_fast orbits/orbit000_root0.txt 24 c $TH | tail -1
for T in 28 27 26; do for f in orbit004_root7 orbit003_root4; do work/fclq_fast orbits/$f.txt $T c $TH | tail -1; done; done
[ "${1:-}" = quick ] && { echo "quick run done"; exit 0; }
echo "== full run: every exact search (long)"
for o in 0 1 2 3 4; do
  for t in 30 29 28; do work/clq Q1289.adj 1 logs/clq/Q1289_I${t}_o$o.task $TH | tail -1; done
done
for T in 28 27 26; do for f in orbit002_root3 orbit001_root1 orbit000_root0; do work/fclq_fast orbits/$f.txt $T c $TH | tail -1; done; done
for K in 28 27; do for c in 2 5 7 8 14; do bash work/runchk.sh work/sub_1289_c$c.adj i $K $TH work/chk_K${K}_c$c | tail -1; done; done
echo "full run done"
