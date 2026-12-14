#!/usr/bin/env python3
"""Builds docs/banner.png: the game's own 3D scene (rendered by banner.cpp
with the real renderer, upscaled as pixel art) plus the DRIFT KING logo.
Run from the repo root:  python3 tools/banner/make_banner.py"""
import os, subprocess, tempfile
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "docs", "banner.png")
W, H, SCALE = 320, 100, 4
FONT_DIRS = ["/usr/share/fonts/truetype/freefont", "/usr/share/fonts/truetype/dejavu"]

def font(names, size):
    for d in FONT_DIRS:
        for n in names:
            p = os.path.join(d, n)
            if os.path.exists(p):
                return ImageFont.truetype(p, size)
    return ImageFont.load_default()

tmp = tempfile.mkdtemp()
exe = os.path.join(tmp, "banner")
subprocess.check_call(["g++", "-O2", "-std=c++17", "-DDK_HOST_SIM", "-I", os.path.join(ROOT, "DriftKing"),
                       os.path.join(ROOT, "tools/banner/banner.cpp"), os.path.join(ROOT, "DriftKing/loading.cpp"),
                       os.path.join(ROOT, "DriftKing/render3d.cpp"), os.path.join(ROOT, "DriftKing/carmesh.cpp"),
                       os.path.join(ROOT, "DriftKing/cars.cpp"), "-o", exe])
ppm = os.path.join(tmp, "scene.ppm")
subprocess.check_call([exe, ppm, str(W), str(H), "1.8"])
img = Image.open(ppm).convert("RGB").resize((W * SCALE, H * SCALE), Image.NEAREST)
BW, BH = img.size

# darken the left side so the logo reads well
shade = Image.new("L", (BW, BH))
sd = ImageDraw.Draw(shade)
for x in range(BW):
    v = int(205 * max(0.0, 1 - x / (BW * 0.62)) ** 1.4)
    sd.line([(x, 0), (x, BH)], fill=v)
img = Image.composite(Image.new("RGB", (BW, BH), (8, 6, 20)), img, shade)

d = ImageDraw.Draw(img)
big = font(["FreeSansBoldOblique.ttf", "DejaVuSans-Bold.ttf"], 168)
mid = font(["FreeSansBoldOblique.ttf", "DejaVuSans-Bold.ttf"], 92)
small = font(["FreeSansBold.ttf", "DejaVuSans-Bold.ttf"], 25)

x0, y0 = 56, 62
# slanted racing stripes behind the logo
for i, (col, off) in enumerate([((255, 110, 10), 0), ((255, 40, 170), 22), ((10, 210, 255), 44)]):
    y = 262 + off
    d.polygon([(30, y), (700 - i * 60, y), (684 - i * 60, y + 12), (14, y + 12)], fill=col)

# "DRIFT": orange with a dark 3D extrusion
for k in range(9, 0, -1):
    d.text((x0 + k, y0 + k), "DRIFT", font=big, fill=(90 - k * 5, 24, 10))
d.text((x0, y0), "DRIFT", font=big, fill=(255, 112, 12))
# "KING": neon cyan with glow
kx = x0 + d.textlength("DRIFT", font=big) + 22
ky = y0 + 62
glow = Image.new("RGB", (BW, BH))
ImageDraw.Draw(glow).text((kx, ky), "KING", font=mid, fill=(0, 200, 255))
glow = glow.filter(ImageFilter.GaussianBlur(10))
img = ImageChops.add(img, glow)
d = ImageDraw.Draw(img)
d.text((kx + 4, ky + 4), "KING", font=mid, fill=(0, 40, 70))
d.text((kx, ky), "KING", font=mid, fill=(120, 236, 255))

d.text((x0 + 4, 318), "DRIFT 3D NO M5STICKS3  •  CONTROLE PELO CELULAR", font=small, fill=(225, 225, 240))

img.save(OUT, optimize=True)
print("wrote", OUT, img.size)
