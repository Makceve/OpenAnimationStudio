# Native 3D engine — SquareEyes SceneForge CPU V4.1

The original supplied C++ renderer has been restored from source, including its Embree/OpenMP CPU ray tracing, turbo, ultra, temporal and path modes, procedural layout loader, authored motion and facial geometry, and dialogue timeline compiler. The legacy C++ core (FastReel, CastLight, sync, reconstruction) is included as source under `core_v2/`. This repository does not include the private original character models, compiled binaries, old recordings or previous output files. The public regression fixtures are generated original geometric actors.

## Build on Linux

Install a C++20-capable g++, OpenMP, zlib development headers and compatible Embree 4 runtime. FFmpeg/FFprobe are needed for video. The vendored Embree 4.3.3 API headers retain their Apache-2.0 license; you can point at matching installed SDK headers. Optional Flite runtime libraries are used by the dialogue module.

```sh
cd modules/native3d
bash build.sh
```

If the optional Flite libraries are unavailable, use `BUILD_DIALOGUE=0 bash build.sh`. The default compiler target is x86-64-v3; on older x86-64 hardware try `CXX_ARCH=x86-64 bash build.sh` (not certified here). Set `EMBREE_INCLUDE` and `EMBREE_LIB` for a different installed SDK/runtime. The legacy core requires libEGL.so.1 and libGL.so.1:

```sh
bash core_v2/build.sh
```

The original and extended renderer builds were reproduced on Linux. Windows and macOS native builds have not been verified.

## One-prompt native video

From the repository root, with Python, Blender and FFmpeg installed, run:

```sh
python animate_native.py "blue robot jumps then waves in a snowy garden" --out native1 --seconds 2 --fps 12 --width 480 --height 270
```

For Full HD:
```sh
python animate_native.py "blue robot jumps then waves in a snowy garden" --out nativeHD --seconds 2 --fps 24 --width 1920 --height 1080 --workers 4 --threads 2
```

Blender creates actual editable skeleton/keyframes and evaluates rigid object transforms. Our new OASMESH1 bridge sends local mesh geometry once and per-frame transforms/camera/lights to the restored C++ renderer. C++ renders every frame, parallel jobs are bounded by the worker/thread settings, and FFmpeg assembles the output in exact frame order. Temporary geometry is cleaned after rendering. Blender does not render any video frames. The original native `--layout`, `--motion`, and `--speaker-camera` options are retained. The generated native project supports rigid mesh objects only; it does not export deforming skinned meshes, nor does it claim automatic speech alignment.

An optional `--audio PATH.wav` adds an authorized local recording; no music or dialogue is fetched. Native lighting differs from Cycles. The native camera is a narrow perspective approximation, not pixel-identical to the Blender orthographic camera. Native temporal history is separate for each frame process, so the current prompt bridge does not reuse dynamic temporal frames. Full-body mesh contacts and foot sliding are not certified.

## Native renderer smoke tests

```sh
bash tests/smoke.sh
bash tests/turbo_smoke.sh
bash tests/motion_geometry.sh
bash tests/temporal_smoke.sh
python tests/mesh_bridge_test.py
```

Run these from this directory after building. The fixture generator creates small original OBJ actors with named parts; the private supplied characters are not included. Motion tests validate active mouth, silent actor, bilabial closure and expression geometry, not language recognition or production quality.

See [root test notes](../../TESTING.md) for measured native preview and Full HD results.
