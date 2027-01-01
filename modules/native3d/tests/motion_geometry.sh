#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
python3 examples/generate_fixtures.py
D="$(mktemp -d)"
trap 'rm -rf "$D"' EXIT
"${CXX:-g++}" -std=c++20 -O2 -march=x86-64-v3 -fopenmp -I"${EMBREE_INCLUDE:-vendor}" tests/motion_geometry.cpp "${EMBREE_LIB:-/lib/x86_64-linux-gnu/libembree4.so.4}" -lz -o "$D/motion_test"
"$D/motion_test"
