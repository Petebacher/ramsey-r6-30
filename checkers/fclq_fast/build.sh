#!/bin/sh
# Build the shared fast clique checker for THIS box (-march=native: rebuild on every machine).
# The compiler switches are recorded in the binary: readelf -p .GCC.command.line fclq_fast
cd "$(dirname "$0")" || exit 1
gcc -O3 -march=native -frecord-gcc-switches -fopenmp -o fclq_fast fclq_fast.c -lm || exit 1
echo "built $(pwd)/fclq_fast"
