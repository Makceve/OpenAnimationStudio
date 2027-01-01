# Release smoke tests
Tested on Linux, Blender 4.3.2, Python 3.12 and Node 24. The output is an early procedural preview, not a professional finished cartoon.

- 6 planner tests passed (action order, settings, Uzbek and Russian keywords, unsupported prompt, invalid timeline).
- 13 2D regression tests passed, including SVG native project mapping, safe parser, authored rig weights, floor gap, drift and between-frame geometry checks.
- 6 native CharAI tests passed, including deterministic re-seeking and invalid input rejection.
- 3D: prompt "blue robot jumps then waves in a snowy garden", 24/24 decoded frames, 480×270, 12 fps, 2 seconds; 13 bones, two authored action shots, reopened .blend, no camera clipping of the model's sampled bounding boxes, minimum shoe bound 0.0. Elapsed ~24 seconds on this cloud run.
- Vertical project-only test: 72 sampled frames, 720×1280, 24fps; reopened and camera/ground check passed. No MP4 generated in this test.
- New 2D demo: 24/24 frames, 960×540, 12fps and decode passed. Explicit floor testing is enabled in separate regression tests.
- Mixed 2D/CharAI: 33 decoded frames, 12fps, 960×540, 2.75 seconds including a three-frame crossfade.
- These checks do not establish full-body collision freedom, zero foot sliding, perfect motion, automatic lip-sync or production artistic quality. Preview audio is intentionally silent.
