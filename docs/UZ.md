# OpenAnimationStudio — o‘zbekcha qo‘llanma

OpenAnimationStudio — bitta qisqa matnli topshiriqdan tahrirlanadigan 3D sahna va videoni hosil qiladigan ochiq kodli vosita. Dastur internet, pulli obuna yoki API kalitisiz ishlaydi. Hozirgi versiya tayyor harakatlardan foydalanadi; istalgan syujetni tushunadigan umumiy AI emas.

## 1. Tayyorlash

- Python 3.11 yoki yangiroq.
- Blender 4.3 yoki yangiroq.
- Video uchun FFmpeg va FFprobe. Ularni PATH'ga qo‘shing.
- GitHub'dagi Code > Download ZIP orqali kodni yuklab, alohida papkaga oching. Terminalni shu papkada oching.

```text
python animate.py --doctor
```

`project_ready` Blender loyihasi yaratishga, `render_ready` video chiqarishga kerakli vositalar topilganini anglatadi. Bu hali real render testi emas.

Blender Windows'da PATH'da bo‘lmasa (misol, yo‘l sizdagi o‘rnatishga mos bo‘lishi kerak):
```powershell
python animate.py --doctor --blender "C:\Program Files\Blender Foundation\Blender 4.4\blender.exe"
```

## 2. Bitta prompt

Avval reja chiqarish — Blender ochilmaydi va fayllar yaratilmaydi:
```sh
python animate.py "kok robot qor ichida sakraydi va salom beradi" --plan-only
```
Rangni aniq berish uchun `blue`, `kok` yoki `кўк` so‘zlaridan foydalaning.

Tezkor video:
```sh
python animate.py "Кўк робот қорда сакрайди ва салом беради" --out preview1 --seconds 2 --fps 12 --width 480 --height 270
```

Yorug‘lik va soyali Cycles CPU demo (sekinroq, 40 sample):
```sh
python animate.py "Кўк робот қорда сакрайди ва салом беради" --out studio1 --seconds 2 --fps 12 --width 480 --height 270 --quality studio
```

Faqat Blender loyihasi:
```sh
python animate.py "red robot walks then dances on a beach" --out project1 --project-only
```

Har safar yangi chiqish papkasini tanlang. Avval kichik preview tekshiring, keyin kerak bo‘lsa 1280×720 yoki 1920×1080, 720×1280 yoki 1080×1920 formatlariga o‘ting. 12, 24, 30, 60 FPS; 2–60 soniya.

## 3. Nimalarni anglaydi?

| Harakat | O‘zbekcha misol |
| --- | --- |
| walk | yuradi / юради |
| jump | sakraydi / сакрайди |
| wave | salom / салом |
| dance | raqs / рақс |

Muhit: bog‘, qor/qish uchun `qor`, xona, dengiz; inglizcha garden, winter, studio, beach. Bir nechta harakatni ketma-ket yozing. [Tekshiriladigan namunalar](../examples/prompts.json).

## 4. Natija va nazorat

- `animation.blend` — kameralar, suyaklar, keyframe va obyektlarni Blender'da tahrirlash.
- `animation.mp4` — video (faqat render rejimida).
- `storyboard.json` — harakat, kadr soni va kamera rejasi.
- `report.json` — qayta ochish, kadrlar va kamera chegaralari tekshiruvi.

Tekshiruv kadr namunalarida oyoqning polga kirishi va kamera kesilishini izlaydi. Hamma jismlar to‘qnashuvi, oyoq sirpanishi, mimika va lip-sync avtomatik kafolatlanmaydi.

## 5. Bizga yordam bering

Dastur bepul va manba kodi ochiq. Biror promptni sinab ko‘ring, OS va versiyalar bilan natijani GitHub Issues orqali yuboring. Xususiy loyihalar, parollar, API kalitlari yoki mualliflik huquqi bilan himoyalangan audio/videolarni yuklamang. [Hissa qo‘shish](../CONTRIBUTING.md).

Testlar: `python scripts/check.py --3d-only` (faqat Python) yoki 2D talablarini o‘rnatgach va Node mavjud bo‘lsa `python scripts/check.py`.
