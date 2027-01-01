#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
# Prefer SDK headers if configured; bundled headers target Embree 4.3.3 on Linux.
CXX="${CXX:-g++}"
EMBREE_INCLUDE="${EMBREE_INCLUDE:-vendor}"
EMBREE_LIB="${EMBREE_LIB:-/lib/x86_64-linux-gnu/libembree4.so.4}"
"$CXX" -std=c++20 -O3 -march="${CXX_ARCH:-x86-64-v3}" -DNDEBUG -fopenmp -I"$EMBREE_INCLUDE" src/sceneforge.cpp "$EMBREE_LIB" -lz -o sceneforge.new
mv sceneforge.new sceneforge
"$CXX" -std=c++20 -O2 -pthread src/batch_scene.cpp -o scene-batch.new
mv scene-batch.new scene-batch
# Dialogue module is optional on systems without Flite; install runtime libraries
# libflite.so.1, libflite_cmu_us_kal16.so.1 and libflite_cmu_us_slt.so.1.
if [[ "${BUILD_DIALOGUE:-1}" == 1 ]]; then
 "$CXX" -std=c++20 -O2 src/dialogue_sync.cpp -o dialogue-sync.new -l:libflite.so.1 -l:libflite_cmu_us_kal16.so.1 -l:libflite_cmu_us_slt.so.1
 mv dialogue-sync.new dialogue-sync
fi
