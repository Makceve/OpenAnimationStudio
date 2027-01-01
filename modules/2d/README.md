# 2D Studio
Install Python dependencies from requirements.txt, FFmpeg/ffprobe and optionally Node for CharAI.
Generate new schematic demo art with `python assets/generate_demo.py`.
- `python studio2d.py qa examples/demo.json`
- `python studio2d.py pipeline examples/demo.json --out demo2d --workers 2`
- `python studio2d.py charai-check integrations/charai/demo.char`
- `python studio2d.py charai-render integrations/charai/demo.char --out charai.mp4 --fps 12`
- `python studio2d.py svg-import examples/vector_bridge/worker.svg --map examples/vector_bridge/roles.json --out new.svgrig.json --manifest new.map.json`
- `python studio2d.py svg-editor` prints the offline vendor editor location.
- `python -m unittest discover -s tests -p 'test_*.py'`
- `node --test integrations/charai/test.cjs`

The native IK accelerator can be built on Linux with `g++ -std=c++17 -O3 -fPIC -shared native_ik.cpp -o libnative_ik.so`; a Python fallback is available.
The sample uses 960×540, 12 fps, and fresh geometric assets; the legacy rendering style is adapted to the supplied sample size. Generic arbitrary sprites require correct explicit role mapping. Outputs need aesthetic and actual pose review.
