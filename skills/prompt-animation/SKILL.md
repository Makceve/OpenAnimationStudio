---
name: prompt-animation
description: Create a bounded, editable 3D animation from an original prompt and verify actual output. Also route 2D rigs, cue tracks and assembly to the 2D Studio modules.
---
# Анимация устаси / Prompt Animation
1. Select original subject, actions and environment before rendering. Offline keywords: walk, jump, wave, dance (EN, UZ, RU); garden, winter, beach, studio. Set aspect, resolution, duration and fps explicitly.
2. Run animate.py into a new directory. Use a short 480×270 preview first. Keep original source safe.
3. Inspect the storyboard, Blender skeleton and keyframes, camera framing and actual rendered frames. Fix collisions and timing visibly; the floor bound check alone does not certify mesh contacts. No extra text overlay unless requested.
4. For 2D work use modules/2d/studio2d.py. Use explicitly mapped named vector layers and authored pose/viseme tracks. Do not treat inactive speaker mouth motion as a lip-sync pass. See the two module skills.
5. Verify full decoding and duration at delivery. Keep output projects separate from source and review generated output before publication.
6. Do not fetch or reuse protected music. Use authorized local audio or original audio separately. No claims of automated speech or natural pronunciation until audibly tested.
