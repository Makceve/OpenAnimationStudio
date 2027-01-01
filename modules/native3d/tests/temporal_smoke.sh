#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
python3 examples/generate_fixtures.py
D="$(mktemp -d)"
trap 'rm -rf "$D"' EXIT
base=(--layout examples/studio.json --mode temporal --width 161 --height 97 --frames 4 --orbit 0 --spp 8 --threads 2 --export 0)
for r in a b; do ./sceneforge "${base[@]}" --out "$D/$r" >"$D/$r.log"; done
for i in 00000 00001 00002 00003; do cmp "$D/a/frame_$i.png" "$D/b/frame_$i.png"; done
./sceneforge "${base[@]}" --cache 0 --out "$D/nocache" >/dev/null
./sceneforge "${base[@]}" --aa 1 --rgb-stream 1 --out "$D/raw" >"$D/raw.rgb" 2>"$D/raw.log"
test "$(wc -c < "$D/raw.rgb")" -eq $((161*97*3*4))
# JSON checks without a Python production dependency (awk extracts real counters).
grep -Eq '"cache_hits": [1-9][0-9]*' "$D/a/benchmark.json"
if grep -Eq '"cache_hits": [1-9][0-9]*' "$D/nocache/benchmark.json"; then exit 1; fi
grep -Eq '"aa_pixels": [1-9][0-9]*' "$D/raw/benchmark.json"
if ./sceneforge "${base[@]}" --speaker-camera 1 --out "$D/bad"; then echo 'Expected speaker-camera rejection';exit 1;fi
cat >"$D/motion.csv" <<'CSV'
frame,speaker,jaw,width,emotion,gesture
0,0,0.9,0.4,0.3,0.6
1,1,0.8,0.5,0.4,0.7
2,-1,0,0,0,0
CSV
./sceneforge --scene lounge --character examples/assets/DemoActorA --character2 examples/assets/DemoActorB --mode temporal --width 161 --height 97 --frames 3 --spp 4 --threads 2 --orbit 0 --motion "$D/motion.csv" --speaker-camera 1 --export 0 --out "$D/motion"
if grep -Eq '"cache_hits": [1-9][0-9]*' "$D/motion/benchmark.json"; then echo 'Unsafe reuse after geometry motion';exit 1;fi
grep -Eq '"motion_refit_seconds": (0\.[0-9]*[1-9]|[1-9])' "$D/motion/benchmark.json"
if ./sceneforge --scene lounge --character examples/assets/DemoActorA --mode temporal --width 96 --height 96 --frames 3 --motion "$D/motion.csv" --export 0 --out "$D/bad2"; then echo 'Expected invalid speaker index rejection';exit 1;fi
echo 'PASS temporal deterministic, cache hit/rejection, odd dimensions, native RGB + AA, dynamic refit and speaker gating input validation'
