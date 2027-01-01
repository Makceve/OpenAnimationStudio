#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
python3 examples/generate_fixtures.py
D="$(mktemp -d)"
trap 'rm -rf "$D"' EXIT
./squareeyes-v3 scene --layout examples/studio.json --out "$D/model" --geometry-only 1
test -s "$D/model/model/scene.obj"
test -s "$D/model/model/scene.mtl"
awk '/^v /{n++} /^vn /{m++} /^f /{for(i=2;i<=NF;i++){split($i,a,"//");if(a[1]<1||a[1]>n||a[2]<1||a[2]>m)exit 1;}t++} END{if(t<1)exit 1; print "OBJ topology indices:",n,"vertices,",t,"triangles"}' "$D/model/model/scene.obj"
for r in a b; do
  ./sceneforge --layout examples/studio.json --out "$D/$r" --width 160 --height 96 --spp 4 --export 0 --threads 2
done
cmp "$D/a/frame_00000.png" "$D/b/frame_00000.png"
ffprobe -v error -show_entries stream=width,height -of csv=p=0 "$D/a/frame_00000.png" | grep -qx '160,96'
if ./sceneforge --layout examples/studio.json --width 0 --out "$D/error"; then echo 'Expected invalid width rejection'; exit 1; fi
if ./sceneforge --scene invalid --width 64 --height 64 --out "$D/error"; then echo 'Expected invalid scene rejection'; exit 1; fi
./squareeyes-v3 scene --scene lounge --character examples/assets/DemoActorA --character2 examples/assets/DemoActorB --width 128 --height 224 --spp 2 --threads 2 --export 0 --out "$D/l"
test -s "$D/l/frame_00000.png"
echo "PASS: procedural geometry, indexed OBJ, deterministic rendering, PNG validation, input validation, both synthetic actors"
