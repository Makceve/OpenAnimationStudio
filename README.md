# Open Animation Studio — Kvadrat Kozlar
[O‘zbekcha qo‘llanma](docs/UZ.md) · [Ўзбекча кирилл](docs/UZ-CYR.md) | [Contributing](CONTRIBUTING.md) | v0.1.1
A lightweight, offline-first open animation toolkit for creating editable animated scenes and preview videos from one short prompt. An Uzbek-led project, with English, Uzbek (Latin/Cyrillic), and Russian keyword support.

## Quick start
Install Python 3.11+, Blender 4.3+ and FFmpeg (including ffprobe), available on PATH. No API key or subscription is needed for the offline demo.

```sh
python animate.py "blue robot jumps then waves in a snowy garden" --out demo --seconds 6 --fps 24
```
For a faster 2-second preview:
```sh
python animate.py "robot jumps then waves in a garden" --out preview --seconds 2 --fps 12 --width 480 --height 270
``
Open `demo/animation.blend` in Blender to edit the rig, geometry, camera and animation; `animation.mp4` is the decoded preview video. `storyboard.json` contains the shot actions and frame boundaries. `scene_qa.json` reports sampling and `report.json` includes verified video dimensions and frame count. `--project-only` skips rendering. Choose a new output directory each time. Optional `--audio PATH.wav` muxes your own authorized audio without regenerating it.

### What the first version does
- Compiles a short prompt to a deterministic shot timeline, supporting walk, jump, wave and dance, garden/winter/beach/studio, four colors, ordered actions, landscape and portrait output.
- Constructs a new original geometric 3D character with 13 editable skeleton bones, independently keyframed limbs, simple expression/blink and moving camera.
- Produces an editable .blend plus optional H.264 MP4 and machine-readable test results without an account.
- The default preview uses Blender Workbench; the optional studio mode uses CPU Cycles. Neither is a cinematic neural renderer. 3D floor checks inspect shoe bounds at sampled integer frames; they are not full mesh collision or foot-sliding certification.
- This is a limited procedural offline planner, **not** a general text-to-3D model, arbitrary asset generator or production-quality voice model. Unsupported actions are rejected when no supported action is found. Extra prose is not semantically understood. It does not automatically produce dialogue, lip-sync, music or an arbitrary character. The 3D engine is a new Blender adapter, not a verified port of the previous SquareEyes native C++ renderer.

## Reusable 2D tools
`modules/2d/` contains the open-source portions of the previous 2D Studio (SquareEyes IK, FastReel and FastSync) plus the licensed SVG Live2D and CharAI integrations. Private character art and motion trajectories have been replaced with a new schematic procedural demo; no client projects are included.
```sh
cd modules/2d
python -m pip install -r requirements.txt
python assets/generate_demo.py
python studio2d.py pipeline examples/demo.json --out demo2d
python -m unittest discover -s tests -p 'test_*.py'
node --test integrations/charai/test.cjs
```
The 2D program has layered images, analytic two-bone IK, explicit prop and floor contacts, pose/camera checking, HTML scene editor, fixed-format parallel rendering, authored per-speaker cues and local audio muxing. The CharAI integration requires Node and FFmpeg with SVG support. SVG Live2D imports named SVG groups into an editable project using an explicit role map; it is not automatic retargeting. See the module-specific skill files and third-party notices. Only authored cue timing is supported, not automatic speech recognition or verified pronunciation.

## Verification
```sh
python -m unittest discover -s tests -v
```
The 3D test includes real Blender rendering; the 2D test includes a real preview and the reusable module test suite. Results refer to the included demo, not production-grade animation or compatibility with every OS.
See `TESTING.md` and `skills/prompt-animation/SKILL.md`.

## Roadmap and contributions
- Stable scene interchange for native renderers and Blender.
- Better automatic foot locks, hand/object intersection checks and camera-safe framing.
- Schema-constrained optional local language model planner, multi-actor direction and reusable shot libraries.
- Original custom asset pipeline and user-supplied dialogue-to-viseme tools, evaluated on real clips.
- Tests, diagnostics, issue reports and honest reproducible examples welcome. Never commit credentials, private source art, third-party films or recordings.

## Language and onboarding (v0.1.1)

[O‘zbekcha qo‘llanma](docs/UZ.md) · [Example prompts](examples/prompts.json) · [Contributing](CONTRIBUTING.md)

Check software prerequisites before creating files: `python animate.py --doctor`.
Preview just the generated storyboard without starting Blender: `python animate.py "jump then wave" --plan-only`.
For CPU physically based lighting and shadows, opt in to `--quality studio`. The default fast Workbench preview is unchanged. Studio is a low-sample Cycles preview, not final cinematic quality.

![Original studio-rendered robot demo](docs/demo-studio.gif)

Reproduce the silent original demo shown above:
```sh
python animate.py "Кўк робот қорда сакрайди ва салом беради" --out studio1 --seconds 2 --fps 12 --width 480 --height 270 --quality studio
```

Run all local regression suites (Python dependencies from the 2D module and Node required):
```sh
python scripts/check.py
```
For the standard-library-only CLI checks: `python scripts/check.py --3d-only`.
[Changelog](CHANGELOG.md) · [Bug reports](https://github.com/Makceve/OpenAnimationStudio/issues/new/choose)
