---
name: vektor-rig-ustasi
description: SVG иллюстрацияни сақланган қатламлари билан 2D Studio ва SVG Live2D v0.2.0 учун тайёрлаш, нуқтали контакт QA.
---
# Вектор риг устаси
- Illustrator'дан йиғилган артбордни янги SVG файлга экспорт қилинг: layer-name IDs, presentation attributes, текстни контур, манба AI сақланади. SVG'ни фақат аниқ ID карта билан импорт қилинг. Ригсиз статик art-project ва role→part manifest чиқади, автоматик скелет эмас. Дастур актив/ташқи манбали SVG, такрорий ID, ноаниқ viewBox ва мураккаб unsupported элементларни қабул қилмайди; хатони кўрсатинг, манбани бузманг.
- `write_project(svg, mapping, output, manifest)` янги файлларга ёзади. `export_source(project, output)` статик вектор AST, анимированная поза эмас. Визуал паритетни икки фон, нейтрал ҳолат ва назорат позасида текширинг.
- Optional upstream `upstream_cli(checkout,'info',project,trusted=True)`; фақат кўриб чиқилган тоза v0.2.0 checkout. Ҳеч қандай автоматик юклаш/ишга тушириш йўқ. SVG Live2D CLI native rigging учун алоҳида; `node studio/cli.mjs ai <source.svg> find --sheet parts.png --brief`, `... ai <rig.json> see --audit --brief --report check.json`. Audit ва render учун Chrome, Playwright, Pillow зарур. PSD ва .moc3/.cmo3 бу адаптерда йўқ.
- `audit_feet`: муҳитдаги transformed heel/ball ни hold интервали бошига таққосланг, toe/sole floor maxY'ни алоҳида текширинг (SVG Y пастга мусбат), 4× sample rate, interval endpoints; экрандан ташқари ҳам. Контурнинг кўринмас ёки ҳисобланмаган нуқтаси хато ҳисобланади. Тест танланган нуқталарга тегишли, бутун mesh тўқнашувини кафолатламайди.
- Асл манба: https://github.com/YYY-ZSJ/svg-live2d/tree/v0.2.0 ; https://github.com/YYY-ZSJ/svg-live2d/blob/v0.2.0/README.en.md ; https://github.com/YYY-ZSJ/svg-live2d/blob/v0.2.0/studio/examples/ai-support.md ; original program MIT https://github.com/YYY-ZSJ/svg-live2d/blob/v0.2.0/LICENSE . Бу мустақил Python адаптер, upstream код ёки artwork кўчирилмаган.

- Браузерда текширилган native animation: `studio2d.py svg-rig` билан қўлда берилган суяк, mesh/weight ва параметр keyframe’лари янги проектга ёзилади. `examples/vector_bridge/arm_spec.json` — бир суякли асл мисол; автоматик персонаж риги эмас. Асл SVG ва проект қолади.
