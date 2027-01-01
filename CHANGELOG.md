# Changelog

## 0.1.1 — 2027-01-01
- Added a read-only software/version check (`--doctor`) and a no-render preview of the planned storyboard (`--plan-only`).
- Added an opt-in CPU Cycles studio preview with soft key, fill and rim lighting and configurable prompt palette. Default Workbench mode is preserved.
- Write Unicode storyboards explicitly as UTF-8 for portability.
- Added four documented example prompts, Uzbek beginner guidance, contribution and issue templates, and a single offline regression command.
- 32 automated regression tests pass locally (13 planner/CLI, 13 2D, 6 CharAI). The release example is a small original procedural animation, not a general generative video AI.

## 0.1.2 — 2027-01-01
- Restored the original SquareEyes SceneForge CPU V4.1 source and legacy C++ core. Built the supplied engine and adapted the public regression fixtures to original synthetic geometry.
- Added `animate_native.py`, a rigid Blender-to-native mesh bridge, bounded parallel frame rendering and MP4 decode verification. Blender remains the editable scene-authoring tool; it is not the native video renderer.
- Added native renderer and Full HD test reports, plus an English quickstart for building and using the CPU backend.
