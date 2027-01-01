#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
D="$(mktemp -d)"
trap 'rm -rf "$D"' EXIT
common=(--layout examples/studio.json --width 161 --height 97 --spp 8 --gi 1 --denoise 2 --threads 2 --export 0)
for mode in turbo ultra; do
  for trial in first second; do
    ./sceneforge "${common[@]}" --mode "$mode" --out "$D/$mode-$trial"
  done
  cmp "$D/$mode-first/frame_00000.png" "$D/$mode-second/frame_00000.png"
  ffprobe -v error -show_entries stream=width,height -of csv=p=0 "$D/$mode-first/frame_00000.png" | grep -qx '161,97'
done
./squareeyes-v31 scene "${common[@]}" --out "$D/default"
grep -q '"mode": "turbo"' "$D/default/benchmark.json"
./sceneforge "${common[@]}" --mode turbo --frames 3 --rgb-stream 1 --out "$D/raw" >"$D/stream.rgb"
test "$(wc -c < "$D/stream.rgb")" -eq $((161*97*3*3))
test ! -e "$D/raw/frame_00000.png"
if ./sceneforge "${common[@]}" --mode turbo --aperture 0.02 --out "$D/bad"; then
  echo 'Expected aperture rejection'; exit 1
fi
if ./sceneforge "${common[@]}" --mode invalid --out "$D/bad"; then
  echo 'Expected mode rejection'; exit 1
fi
echo 'PASS: turbo/ultra deterministic, odd dimensions, default launcher, RGB stream and input validation'
