# Getting started

OpenAnimationStudio runs locally without a paid API. It creates a simple procedural robot and assigned motions, not a fully generated film.

## Install prerequisites

1. Install [Python](https://www.python.org/downloads/) 3.11 or newer.
2. Install [Blender](https://www.blender.org/download/) 4.3 or newer.
3. Install [FFmpeg](https://ffmpeg.org/download.html) with FFprobe for MP4 rendering.
4. Download the repository as ZIP (Code → Download ZIP) or clone it. Open a terminal in the extracted directory.

```sh
python animate.py --doctor
```

If Blender is not on PATH, use its executable path with `--blender`. For example, on a Windows installation of Blender 4.4:

```powershell
python animate.py --doctor --blender "C:\Program Files\Blender Foundation\Blender 4.4\blender.exe"
```

This checks software versions; it does not certify compatible GPU drivers or rendering speed.

## Create your first animation

Get the scene plan without creating files.

```sh
python animate.py "blue robot jumps then waves in a snowy garden" --plan-only
```

Create a fast preview and editable scene.

```sh
python animate.py "blue robot jumps then waves in a snowy garden" --out preview1 --seconds 2 --fps 12 --width 480 --height 270
```

Create a lit CPU Cycles preview in a new directory.

```sh
python animate.py "blue robot jumps then waves in a snowy garden" --out studio1 --seconds 2 --fps 12 --width 480 --height 270 --quality studio
```

Prefer Workbench for quick visual iteration. Studio uses 40 samples, is slower, and is not a final quality target. For an editable Blender project without video rendering, add `--project-only` and choose a new output directory.

## Edit and verify

Open `animation.blend` in Blender. Inspect the rig, camera, timeline and expressions. The generated scene report includes floor and camera checks at integer frames, not comprehensive collision or foot-sliding analysis. For video mode the MP4 is fully decoded and the frame count verified. No automatic lip-sync or dialogue generation is included.

Available actions: walk, jump, wave, dance. Environments: garden, winter, beach, studio. Supported resolutions: 480×270, 640×360, 1280×720, 1920×1080, 720×1280, 1080×1920. Durations 2–60 seconds; 12, 24, 30 or 60 FPS. Start with short previews before larger renders.

## More examples

- `red robot walks then dances on a beach`
- `green robot walks then dances in a studio`
- `blue robot jumps then waves in a garden`

The planner also recognizes selected Uzbek and Russian keywords. For 2D, follow the separate [2D Studio guide](../modules/2d/README.md).

## Troubleshooting

- Missing executable: add it to PATH or supply `--blender`.
- Unsupported prompt: include at least one supported action.
- Output directory already exists: choose a new name.
- Slow render: use default preview, a shorter duration and smaller resolution.
- Report a reproducible problem with `--doctor` output and a minimal prompt at [Issues](https://github.com/Makceve/OpenAnimationStudio/issues). Do not attach private or unauthorized media.

[Home](../README.md) · [Testing](../TESTING.md) · [Contributing](../CONTRIBUTING.md)

## Native CPU rendering (Linux)

For faster lit previews, build the optional original SceneForge backend with `cd modules/native3d && bash build.sh`. Return to the repository root and run `python animate_native.py "blue robot jumps then waves in a snowy garden" --out native1`. See [native engine documentation](../modules/native3d/README.md) for the actual benchmark, dependencies and limitations.
