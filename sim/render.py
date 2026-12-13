#!/usr/bin/env python3
"""Turn sim frames (PPM + JSON text calls) into PNGs and a contact sheet."""
import glob, json, os, sys
from PIL import Image, ImageDraw, ImageFont

out = sys.argv[1] if len(sys.argv) > 1 else "sim/out"
SCALE = 3
SIZES = {0: 8, 1: 14, 2: 24}

def font(px):
    for p in ["/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
              "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"]:
        if os.path.exists(p):
            return ImageFont.truetype(p, px * SCALE)
    return ImageFont.load_default()

def c565(c):
    return ((c >> 11) << 3, ((c >> 5) & 63) << 2, (c & 31) << 3)

frames = []
for ppm in sorted(glob.glob(os.path.join(out, "*.ppm"))):
    img = Image.open(ppm).convert("RGB").resize((240 * SCALE, 135 * SCALE), Image.NEAREST)
    d = ImageDraw.Draw(img)
    meta = json.load(open(ppm[:-4] + ".json"))
    try:
        import qrcode  # optional
    except ImportError:
        qrcode = None
    for q in meta["qrs"]:
        x, y, w = q["x"] * SCALE, q["y"] * SCALE, q["w"] * SCALE
        if qrcode:
            qi = qrcode.make(q["s"], border=0).convert("RGB").resize((w * 4 // 5, w * 4 // 5))
            img.paste(qi, (x + w // 10, y + w // 10))
        else:
            for i in range(0, w, 6 * SCALE):
                for j in range(0, w, 6 * SCALE):
                    if (i * 7 + j * 13 + i * j) % 5 < 2:
                        d.rectangle([x + i, y + j, x + i + 5 * SCALE, y + j + 5 * SCALE], fill=(0, 0, 0))
    for t in meta["texts"]:
        f = font(SIZES[t["f"]])
        anchor = {0: "lt", 1: "mt", 2: "rt", 4: "lm", 5: "mm", 6: "rm", 8: "lb", 9: "mb", 10: "rb"}[t["d"]]
        d.text((t["x"] * SCALE, t["y"] * SCALE), t["s"], fill=c565(t["c"]), font=f, anchor=anchor)
    png = ppm[:-4] + ".png"
    img.save(png)
    frames.append(img)

if frames:
    cols = 2
    rows = (len(frames) + cols - 1) // cols
    W, H = frames[0].size
    sheet = Image.new("RGB", (cols * W + (cols + 1) * 8, rows * H + (rows + 1) * 8), (20, 20, 20))
    for i, f in enumerate(frames):
        sheet.paste(f, (8 + (i % cols) * (W + 8), 8 + (i // cols) * (H + 8)))
    sheet.save(os.path.join(out, "contact_sheet.png"))
    print("wrote", len(frames), "frames")
