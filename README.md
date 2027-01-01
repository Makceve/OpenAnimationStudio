# OpenAnimationStudio

**Open-source, offline-first animation tools for students, independent artists, and small studios.** Generate a short editable 3D scene and video from one prompt, or build 2D animation with explicitly rigged vector and sprite assets. No account or API key is needed for the offline demos.

![Original procedural robot in a softly lit winter garden](docs/demo-studio.gif)

[Quickstart](docs/GETTING_STARTED.md) · [Examples](examples/prompts.json) · [Contributing](CONTRIBUTING.md) · [Changelog](CHANGELOG.md) · [Report a bug](https://github.com/Makceve/OpenAnimationStudio/issues/new/choose)

## Quick start

Install Python 3.11+, Blender 4.3+ and FFmpeg (including ffprobe). Download or clone this repository, then open a terminal in its root.

```sh
python animate.py --doctor
python animate.py "blue robot jumps then waves in a snowy garden" --plan-only
python animate.py "blue robot jumps then waves in a snowy garden" --out preview1 --seconds 2 --fps 12 --width 480 --height 270
```

The first command checks prerequisites. The second prints a storyboard without opening Blender or creating files. The third generates a real editable Blender scene and a decoded MP4 preview. To generate the lit sample shown above, use a new output directory and `--quality studio`.

## What is available today (v0.1.1)

- **Editable 3D:** original 13-bone robot, keyframed movement, camera, blinking and basic expressions.
- **Offline prompt planner:** walk, jump, wave and dance; garden, winter, beach and studio; four color options. English, Uzbek and Russian keywords.
- **Rendering:** fast Workbench preview by default; optional CPU Cycles preview with soft lighting and shadows. Landscape or portrait, 12/24/30/60 FPS.
- **Reusable 2D:** SquareEyes analytic IK, FastReel parallel rendering, FastSync authored speaker cues, explicit SVG layer mapping and the licensed SVG Live2D and CharAI integrations.
- **Verification:** native scene reopening, integer-frame camera and shoe-floor bounds, and full video decoding. Editable outputs include `animation.blend`, `storyboard.json`, `animation.mp4`, and `report.json`.

**Scope:** This is a deterministic procedural toolkit with a limited keyword planner, not a general text-to-3D AI, an arbitrary character generator, or a production-quality voice model. It does not automatically generate dialogue, lip-sync, or music. Camera and floor sampling do not certify all mesh contacts or foot sliding. The 3D backend is a Blender adapter; the earlier native SquareEyes C++ renderer is not included or benchmarked here.

## 2D quick start

```sh
cd modules/2d
python -m pip install -r requirements.txt
python assets/generate_demo.py
python studio2d.py pipeline examples/demo.json --out demo2d
```

See [2D Studio documentation](modules/2d/README.md), [vector rigging skill](modules/2d/skills/vektor-rig-ustasi/SKILL.md), and [CharAI skill](modules/2d/skills/harakat-sahna-ustasi-charai/SKILL.md). Generic artwork requires explicit role mapping. Native CharAI is an optional separate backend, not automatic retargeting.

## Verify and contribute

```sh
python scripts/check.py --3d-only
python scripts/check.py
```

The full regression suite requires the 2D Python dependencies and Node. **32 automated tests passed** on Linux; see [test results and limitations](TESTING.md). The studio video reproduced from the demo had 24/24 decoded 480×270 frames at 12 FPS. The two-second 40-sample CPU rendering took 174 seconds on the tested cloud machine. Actual speed depends on hardware and quality settings. The Workbench mode is intended for faster iteration.

We welcome real reproducible bug reports, installation tests on different operating systems, translation improvements and original examples. See [CONTRIBUTING.md](CONTRIBUTING.md). Please do not submit private projects, credentials, or unauthorized assets.

### Roadmap
- Restore and verify a native high-performance 3D renderer adapter.
- Better automatic contact, foot-lock and camera checks.
- Optional schema-constrained local language-model planner and multi-actor direction.
- Original user-supplied assets and independently validated dialogue-to-viseme tools.

### Other languages
[Uzbek (Latin)](docs/UZ.md) · [Uzbek (Cyrillic)](docs/UZ-CYR.md)

MIT for original code; third-party licenses and notices are preserved in [THIRD_PARTY.md](THIRD_PARTY.md).
