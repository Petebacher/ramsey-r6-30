#!/bin/bash
# runchk.sh graph.adj mode K P outdir : run chk on every first vertex v (one task per v), P in parallel, resumable
# (a v with a finished result file is skipped). Summary: outdir/SUMMARY.txt. W474 SECONDARY corextras.
set -u
G=$1; MODE=$2; K=$3; P=$4; OUT=$5
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$OUT"
N=$(head -1 "$G")
date -u +"start %FT%TZ" >> "$OUT/LOG.txt"
sha256sum "$G" >> "$OUT/LOG.txt"
seq 0 $((N-1)) | while read v; do [ -s "$OUT/v$v.txt" ] || echo $v; done | \
  xargs -P "$P" -I{} sh -c "$HERE/chk '$G' $MODE $K {} \$(({}+1)) > '$OUT/v{}.tmp' 2>&1; mv '$OUT/v{}.tmp' '$OUT/v{}.txt'"
done_n=$(ls "$OUT"/v*.txt | wc -l)
found=$(cat "$OUT"/v*.txt | grep -c FOUND)
none=$(cat "$OUT"/v*.txt | grep -c '^NONE')
{ date -u +"end %FT%TZ"; echo "graph $G mode $MODE K $K n $N results $done_n NONE $none FOUND $found"; grep -h FOUND "$OUT"/v*.txt | head -3; } | tee "$OUT/SUMMARY.txt"
