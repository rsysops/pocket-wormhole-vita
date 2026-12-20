#!/usr/bin/env python3
"""Draws the app's LiveArea pictures into vita/sce_sys/.

Plain shapes and text only: no art of FTL's (it belongs to Subset Games).
The Vita wants 8-bit palette PNGs, which Pillow writes from an "RGB" picture
quantized to 256 colours. Run it again after a change:
    python3 -I vita/make-sce-sys.py
"""
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parent / "sce_sys"
SPACE = (8, 10, 22)
HULL = (150, 160, 175)
GLOW = (90, 200, 255)
TEXT = (235, 240, 245)


def font(size):
    for name in ("DejaVuSans-Bold.ttf", "LiberationSans-Bold.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default(size)


def stars(draw, w, h, count, seed):
    rnd = random.Random(seed)
    for _ in range(count):
        x, y = rnd.randrange(w), rnd.randrange(h)
        v = rnd.randrange(120, 255)
        r = rnd.choice((0, 0, 0, 1))
        draw.ellipse((x - r, y - r, x + r, y + r), fill=(v, v, v))


def wormhole(draw, cx, cy, r):
    # rings fading in towards the centre
    for i in range(12, 0, -1):
        k = i / 12
        c = tuple(int(SPACE[j] + (GLOW[j] - SPACE[j]) * (1 - k) ** 0.7) for j in range(3))
        rr = r * k
        draw.ellipse((cx - rr, cy - rr * 0.55, cx + rr, cy + rr * 0.55), outline=c, width=max(2, int(r / 30)))
    draw.ellipse((cx - r * 0.12, cy - r * 0.07, cx + r * 0.12, cy + r * 0.07), fill=TEXT)


def ship(draw, cx, cy, s):
    # a small wedge flying towards the wormhole
    draw.polygon([(cx - s, cy - s * 0.35), (cx + s, cy), (cx - s, cy + s * 0.35), (cx - s * 0.6, cy)], fill=HULL)
    draw.ellipse((cx - s * 1.25, cy - s * 0.12, cx - s * 0.9, cy + s * 0.12), fill=(255, 160, 60))


def picture(w, h, title_size, seed, title=True, title_top=0.07):
    img = Image.new("RGB", (w, h), SPACE)
    d = ImageDraw.Draw(img)
    stars(d, w, h, w * h // 1800, seed)
    wormhole(d, w * 0.62, h * 0.5, min(w, h * 1.6) * 0.38)
    ship(d, w * 0.26, h * 0.55, min(w, h) * 0.09)
    if title:
        # title_top: on the LiveArea page, the system's three icons cover the
        # top 70 px of bg.png's middle (seen on 2026-12-20)
        f = font(title_size)
        d.text((w * 0.05, h * title_top), "POCKET WORMHOLE", font=f, fill=TEXT)
        d.text((w * 0.05, h * title_top + title_size * 1.2), "PS Vita", font=font(title_size // 2), fill=GLOW)
    return img


def save(img, rel):
    path = OUT / rel
    path.parent.mkdir(parents=True, exist_ok=True)
    img.quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).save(path, optimize=True)
    print(path.relative_to(OUT.parent.parent), img.size)


def icon():
    img = Image.new("RGB", (128, 128), SPACE)
    d = ImageDraw.Draw(img)
    stars(d, 128, 128, 25, 1)
    wormhole(d, 72, 64, 56)
    ship(d, 30, 70, 13)
    return img


save(icon(), "icon0.png")
save(picture(960, 544, 56, 2), "pic0.png")
save(picture(840, 500, 48, 3, title_top=0.80), "livearea/contents/bg.png")
save(picture(280, 158, 20, 4), "livearea/contents/startup.png")
