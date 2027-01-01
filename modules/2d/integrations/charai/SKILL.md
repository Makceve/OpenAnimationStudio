---
name: harakat-sahna-ustasi-charai
description: Use the pinned CharAI v2.3.0 backend for fast scripted 2D rehearsal, character acting, deterministic SVG frames, and motion diagnostics. Use existing SquareEyes rig for the user's original characters; this does not retarget its sprites.
---
# Ҳаракат саҳна устаси — CharAI
- Native optional renderer; preserve the existing rig and renderer. It draws a separate skeletal character in SVG. No external audio or gallery.
- Run `node cli.cjs check demo.char`; refuse errors, inspect diagnostics and intended poses.
- Run `node cli.cjs frame demo.char /tmp/probe.svg 2.3`; SVG only, deterministic seek.
- Run `node cli.cjs frames demo.char /tmp/new_frames 24` (new directory only, limited to 1800 frames). Rasterize/composite in existing renderer if needed; keep the soundtrack separate and test synchronization.
- Open preview.html in browser offline for scrub/play; use the finite scene text, not external links.
- QA: match actual actor motion to story, body contact, slip/penetration independently, role-specific lips, all frames and scene transitions. Never claim upstream textual diagnostics prove no physical collision or lip-sync accuracy.
- Upstream source https://github.com/riponcm/CharAI/commit/38bd47317887a1b106c1c333009668cbe50b7596 ; v2.3.0, 2026-12-30. Native runtime and mannequin blank base Apache 2.0. If adding a licensed CharAI library skin, retain CC BY 4.0 credit and LICENSE-CHARACTERS; bundled assets exclude all gallery and music.
- Test command `node --test test.cjs`. Browser UI and native SVG engine can be used separately; not automatically compatible with original 2D actor rig.
