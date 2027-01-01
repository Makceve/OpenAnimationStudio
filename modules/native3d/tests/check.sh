#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bash tests/smoke.sh
bash tests/turbo_smoke.sh
bash tests/motion_geometry.sh
bash tests/temporal_smoke.sh
python3 tests/mesh_bridge_test.py
