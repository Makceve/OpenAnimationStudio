#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build
CXX="${CXX:-g++}"
flags=(-std=c++17 -O3 -pthread -fopenmp -DNDEBUG)
pids=()
for item in fastreel/fastreel castlight/castlight sync engine reconstruct; do
  "$CXX" "${flags[@]}" -c "src/$item.cpp" -o "build/${item##*/}.o" &
  pids+=("$!")
done
rc=0; for pid in "${pids[@]}"; do wait "$pid" || rc=1; done
((rc==0)) || exit 1
"$CXX" "${flags[@]}" build/fastreel.o build/castlight.o build/sync.o build/engine.o build/reconstruct.o -Wl,-l:libEGL.so.1 -Wl,-l:libGL.so.1 -lz -o squareeyes.new
mv -f squareeyes.new squareeyes
echo "Built SquareEyes C++ Engine: $(pwd)/squareeyes"
