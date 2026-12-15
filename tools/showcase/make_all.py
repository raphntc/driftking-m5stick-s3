#!/usr/bin/env python3
"""Parte 16 · builds the README showcase from the real game (see showcase.cpp):

  docs/showcase/hero.gif            the animated banner (drift at dusk + logo)
  docs/showcase/mapas/<id>.png      one banner per map, with its name
  docs/showcase/mapas.png           the gallery of all maps
  docs/showcase/carros/<tag>.png    one picture per car (from the showroom)
  docs/showcase/garagem.png         the garage: the cars side by side
  docs/showcase/<clip>.gif          the mechanics (combo, zone, Kiri, rain...)
  docs/showcase/trailer.gif         the trailer, light, for the README
  docs/showcase/trailer.mp4         the trailer, full (for the GitHub release)
  docs/showcase/aparelho.png        the M5StickS3 next to the phone (montage)

Run from the repo root: python3 tools/showcase/make_all.py  (tools/showcase/
make_all.sh also films the phone controller and checks the README links)."""
import glob, json, os, shutil, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DOCS = os.path.join(ROOT, "docs", "showcase")
SRC = ["game", "game3d", "render3d", "carmesh", "cars", "content", "scenery", "career", "duel", "traffic", "city", "engine",
       "replay", "gen"]
FONT_DIRS = ["/usr/share/fonts/truetype/freefont", "/usr/share/fonts/truetype/dejavu"]
GIF_MAX = 3 * 1024 * 1024


def font(names, size):
    for d in FONT_DIRS:
        for n in names:
            p = os.path.join(d, n)
            if os.path.exists(p):
                return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def logo_font(size):
    return font(["FreeSansBoldOblique.ttf", "DejaVuSans-BoldOblique.ttf", "DejaVuSans-Bold.ttf"], size)


def ui_font(size):
    return font(["FreeSansBold.ttf", "DejaVuSans-Bold.ttf"], size)


HUD_SIZES = {0: 8, 1: 14, 2: 24}
_hud_fonts = {}


def hud_font(px):
    if px not in _hud_fonts:
        _hud_fonts[px] = font(["DejaVuSansMono-Bold.ttf", "DejaVuSans-Bold.ttf"], px)
    return _hud_fonts[px]


def c565(c):
    return ((c >> 11) << 3, ((c >> 5) & 63) << 2, (c & 31) << 3)


def frame(ppm, scale):
    """A frame of the game at scale, with the HUD texts drawn like sim/render.py."""
    img = Image.open(ppm).convert("RGB").resize((240 * scale, 135 * scale), Image.NEAREST)
    meta = json.load(open(ppm[:-4] + ".json"))
    d = ImageDraw.Draw(img)
    for t in meta["texts"]:
        anchor = {0: "lt", 1: "mt", 2: "rt", 4: "lm", 5: "mm", 6: "rm", 8: "lb", 9: "mb", 10: "rb"}[t["d"]]
        d.text((t["x"] * scale, t["y"] * scale), t["s"], fill=c565(t["c"]), font=hud_font(HUD_SIZES[t["f"]] * scale), anchor=anchor)
    return img


def outlined(d, xy, text, f, fill, stroke=(0, 0, 0), w=3, anchor="la"):
    d.text(xy, text, font=f, fill=fill, stroke_width=w, stroke_fill=stroke, anchor=anchor)


def logo(img, x0, y0, s=1.0, sub=None):
    """DRIFT (orange, extruded) KING (cyan, glow), as in the banner."""
    big, mid = logo_font(int(84 * s)), logo_font(int(46 * s))
    d = ImageDraw.Draw(img)
    for i, col in enumerate([(255, 110, 10), (255, 40, 170), (10, 210, 255)]):
        y = int(y0 + 98 * s + i * 11 * s)
        d.polygon([(x0 - 10, y), (x0 + (330 - i * 30) * s, y), (x0 + (322 - i * 30) * s, y + 6 * s), (x0 - 18, y + 6 * s)], fill=col)
    for k in range(int(5 * s), 0, -1):
        d.text((x0 + k, y0 + k), "DRIFT", font=big, fill=(90 - k * 6, 24, 10))
    d.text((x0, y0), "DRIFT", font=big, fill=(255, 112, 12))
    kx, ky = x0 + d.textlength("DRIFT", font=big) + 11 * s, y0 + 31 * s
    glow = Image.new("RGB", img.size)
    ImageDraw.Draw(glow).text((kx, ky), "KING", font=mid, fill=(0, 200, 255))
    img.paste(ImageChops.add(img, glow.filter(ImageFilter.GaussianBlur(6 * s))))
    d = ImageDraw.Draw(img)
    d.text((kx + 2, ky + 2), "KING", font=mid, fill=(0, 40, 70))
    d.text((kx, ky), "KING", font=mid, fill=(120, 236, 255))
    if sub:
        outlined(d, (x0 + 2, y0 + 136 * s), sub, ui_font(int(14 * s)), (230, 230, 245), w=2)


def shade_left(img, amount=200, frac=0.6):
    W, H = img.size
    m = Image.new("L", (W, H))
    md = ImageDraw.Draw(m)
    for x in range(W):
        md.line([(x, 0), (x, H)], fill=int(amount * max(0.0, 1 - x / (W * frac)) ** 1.4))
    return Image.composite(Image.new("RGB", (W, H), (8, 6, 20)), img, m)


def save_gif(frames, path, ms, colors=128, local=False):
    """GIF with one shared palette (or one per frame when the shots change,
    like the trailer); halves the frames if it is over 3 MB."""
    while True:
        if local:
            q = [f.quantize(colors=colors, method=Image.MEDIANCUT, dither=Image.NONE) for f in frames]
        else:
            pal = frames[len(frames) // 2].convert("P", palette=Image.ADAPTIVE, colors=colors)
            q = [f.quantize(palette=pal, dither=Image.NONE) for f in frames]
        q[0].save(path, save_all=True, append_images=q[1:], duration=ms, loop=0, optimize=True, disposal=1)
        if os.path.getsize(path) <= GIF_MAX or len(frames) < 12:
            return
        frames, ms = frames[::2], ms * 2


def build(tmp):
    exe = os.path.join(tmp, "showcase")
    subprocess.check_call(["g++", "-O2", "-std=c++17", "-DDK_HOST_SIM", "-I", os.path.join(ROOT, "DriftKing"),
                           os.path.join(ROOT, "tools/showcase/showcase.cpp")] +
                          [os.path.join(ROOT, "DriftKing", s + ".cpp") for s in SRC] + ["-o", exe])
    for job in ["maps", "hero", "clips", "trailer"]:
        subprocess.check_call([exe, tmp, job], stdout=subprocess.DEVNULL)


def maps(tmp):
    os.makedirs(os.path.join(DOCS, "mapas"), exist_ok=True)
    rows = [l.strip().split("|") for l in open(os.path.join(tmp, "maps.txt")) if l.strip()]
    thumbs = []
    for mid, name, theme in rows:
        img = frame(os.path.join(tmp, "maps", mid + ".ppm"), 2)
        d = ImageDraw.Draw(img)
        outlined(d, (14, 222), name.upper(), logo_font(30), (255, 214, 0), w=3)
        outlined(d, (16, 256), theme, ui_font(13), (230, 230, 245), w=2)
        img.save(os.path.join(DOCS, "mapas", mid + ".png"), optimize=True)
        thumbs.append(img.resize((320, 180), Image.LANCZOS))
    cols = 4
    rws = (len(thumbs) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * 320 + (cols + 1) * 6, rws * 180 + (rws + 1) * 6), (10, 10, 18))
    for i, t in enumerate(thumbs):
        sheet.paste(t, (6 + (i % cols) * 326, 6 + (i // cols) * 186))
    sheet.save(os.path.join(DOCS, "mapas.png"), optimize=True)
    return rows


def hero(tmp):
    frames = []
    # a dark panel with the logo on the left, the scene on the right fading into it
    W, H, X0 = 1000, 405, 300
    fade = Image.new("L", (720, H))
    fd = ImageDraw.Draw(fade)
    for x in range(720):
        fd.line([(x, 0), (x, H)], fill=int(255 * min(1.0, x / 150.0)))
    base = Image.new("RGB", (W, H), (8, 6, 20))
    logo(base, 26, 120, 1.0, "DRIFT 3D NO M5STICKS3")
    ImageDraw.Draw(base).text((28, 274), "controle pelo celular", font=ui_font(15), fill=(160, 166, 190))
    for p in sorted(glob.glob(os.path.join(tmp, "hero", "*.ppm")))[:48]:
        img = base.copy()
        img.paste(frame(p, 3).crop((0, 0, W - X0, H)), (X0, 0), fade.crop((0, 0, W - X0, H)))
        frames.append(img.resize((800, 324), Image.LANCZOS))
    save_gif(frames, os.path.join(DOCS, "hero.gif"), 50, colors=160)


CLIPS = {"combo": "Combo subindo até ×5", "zona": "Zona de drift com estrelas", "kiri": "Monte Kiri: valeta e medalha",
         "chuva": "Chuva à noite no Centro", "trem": "Pátio de Trem: o trem cruza a pista", "fumaca": "Fumaça colorida no combo ×5",
         "corrida": "Corrida com 5 rivais", "farois": "Faróis escamoteáveis ao anoitecer"}


def clips(tmp):
    for c in CLIPS:
        fs = sorted(glob.glob(os.path.join(tmp, "clip_" + c, "*.ppm")))
        if not fs:
            print("sem quadros:", c)
            continue
        save_gif([frame(p, 2) for p in fs], os.path.join(DOCS, c + ".gif"), 50)


TITLES = {0: "DRIFT KING", 2: "23 MAPAS", 3: "TOUGE À NOITE", 5: "CHUVA E NEON", 6: "CORRIDA COM 5 RIVAIS",
          8: "CÂMERAS DE TV", 9: "12 CARROS", 11: "FESTIVAL", 12: "CIDADE VIVA", 14: "CONTROLE PELO CELULAR"}


def trailer(tmp):
    shots = {}
    for l in open(os.path.join(tmp, "trailer.txt")):
        f0, name, tag = l.strip().split("|")
        shots[int(f0)] = name
    starts = sorted(shots)
    fs = sorted(glob.glob(os.path.join(tmp, "trailer", "*.ppm")))
    vid = os.path.join(tmp, "vid")
    os.makedirs(vid, exist_ok=True)
    gif = []
    k = 0
    for i, p in enumerate(fs):
        s = max(j for j, f0 in enumerate(starts) if f0 <= i)
        local = i - starts[s]
        img = frame(p, 4)
        d = ImageDraw.Draw(img)
        # letterbox + map name, the title of the shot pops in on the beat
        d.rectangle([0, 0, 960, 34], fill=(0, 0, 0))
        d.rectangle([0, 506, 960, 540], fill=(0, 0, 0))
        outlined(d, (16, 510), shots[starts[s]].upper(), ui_font(20), (230, 230, 245), w=0)
        if s in TITLES and local >= 4:
            ff = logo_font(66)
            outlined(d, (480, 250), TITLES[s], ff, (255, 214, 0) if s else (255, 112, 12), w=5, anchor="mm")
        img.save(os.path.join(vid, "%04d.png" % k))
        k += 1
        if i % 2 == 0 and i < 47 * 8:
            gif.append(img.resize((480, 270), Image.LANCZOS))
    # the end card: the logo, 3 s
    card = Image.new("RGB", (960, 540), (8, 6, 20))
    logo(card, 210, 150, 1.6, "DRIFT 3D NO M5STICKS3  •  CONTROLE PELO CELULAR")
    for _ in range(75):
        card.save(os.path.join(vid, "%04d.png" % k))
        k += 1
    gif += [card.resize((480, 270), Image.LANCZOS)] * 12
    mp4 = os.path.join(DOCS, "trailer.mp4")
    if shutil.which("ffmpeg"):
        subprocess.check_call(["ffmpeg", "-y", "-loglevel", "error", "-framerate", "25", "-i", os.path.join(vid, "%04d.png"),
                               "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "24", "-movflags", "+faststart", mp4])
    save_gif(gif, os.path.join(DOCS, "trailer.gif"), 80, colors=96, local=True)


def cars():
    d = os.path.join(ROOT, "sim", "out_cars")
    if not os.path.exists(os.path.join(d, "cars.txt")):
        subprocess.check_call(["bash", "-c", "cd '%s' && g++ -O2 -std=c++17 -DDK_HOST_SIM -I DriftKing sim/showroom.cpp DriftKing/render3d.cpp "
                               "DriftKing/carmesh.cpp DriftKing/cars.cpp -o sim/dkshow && ./sim/dkshow sim/out_cars" % ROOT])
    os.makedirs(os.path.join(DOCS, "carros"), exist_ok=True)
    rows = [l.strip().split("|") for l in open(os.path.join(d, "cars.txt")) if l.strip()]
    side = []
    for tag, name, cls in rows:
        im = Image.open(os.path.join(d, tag + "_frente34.ppm")).convert("RGB").resize((480, 270), Image.NEAREST)
        dd = ImageDraw.Draw(im)
        outlined(dd, (12, 226), name.upper(), logo_font(26), (255, 214, 0), w=3)
        outlined(dd, (456, 230), "CLASSE " + cls, ui_font(16), (120, 236, 255), w=2, anchor="ra")
        im.crop((60, 40, 420, 270)).save(os.path.join(DOCS, "carros", tag + ".png"), optimize=True)
        side.append(Image.open(os.path.join(d, tag + "_lado.ppm")).convert("RGB").crop((40, 30, 200, 115)))
    # the garage: the cars side by side, two rows
    n = len(side)
    per = (n + 1) // 2
    g = Image.new("RGB", (per * 160, 2 * 85), (14, 16, 28))
    for i, s in enumerate(side):
        g.paste(s, ((i % per) * 160, (i // per) * 85))
    g = g.resize((g.width * 2, g.height * 2), Image.NEAREST)
    g.save(os.path.join(DOCS, "garagem.png"), optimize=True)
    return rows


def device(tmp):
    """The M5StickS3 (orange body, the game on its screen) next to the phone
    with the controller: a montage until there is a real photo."""
    W, H = 1280, 560
    img = Image.new("RGB", (W, H), (12, 12, 22))
    d = ImageDraw.Draw(img)
    for y in range(H):  # a soft floor
        d.line([(0, y), (W, y)], fill=(12 + y // 30, 12 + y // 40, 22 + y // 20))
    # phone (landscape)
    ph = os.path.join(ROOT, "tools", "ctltest", "out", "ctl_drive.png")
    if not os.path.exists(ph):
        cand = sorted(glob.glob(os.path.join(ROOT, "tools", "ctltest", "out", "*.png")))
        ph = cand[0] if cand else None
    px, py, pw, phh = 470, 120, 760, 352
    d.rounded_rectangle([px - 18, py - 18, px + pw + 18, py + phh + 18], 46, fill=(24, 24, 30), outline=(70, 70, 86), width=3)
    if ph:
        shot = Image.open(ph).convert("RGB").resize((pw, phh), Image.LANCZOS)
        mask = Image.new("L", (pw, phh), 0)
        ImageDraw.Draw(mask).rounded_rectangle([0, 0, pw, phh], 30, fill=255)
        img.paste(shot, (px, py), mask)
    # M5StickS3 standing up (screen in landscape: the body is long and thin)
    sx, sy = 60, 150
    d.rounded_rectangle([sx, sy, sx + 360, sy + 250], 34, fill=(255, 104, 10), outline=(150, 50, 0), width=4)
    d.rounded_rectangle([sx + 22, sy + 22, sx + 338, sy + 200], 14, fill=(10, 10, 12))
    game = sorted(glob.glob(os.path.join(tmp, "trailer", "*.ppm")))
    if game:
        scr = frame(game[min(len(game) - 1, 120)], 1).resize((288, 162), Image.NEAREST)
        img.paste(scr, (sx + 36, sy + 30))
    d.rounded_rectangle([sx + 140, sy + 212, sx + 220, sy + 238], 10, fill=(60, 60, 66))  # the big button
    outlined(d, (sx + 180, sy + 300), "M5StickS3", ui_font(22), (230, 230, 245), w=0, anchor="mm")
    outlined(d, (px + pw // 2, py + phh + 60), "o celular é o volante, os pedais e o menu", ui_font(22), (230, 230, 245), w=0, anchor="mm")
    # Wi-Fi waves between them
    for r in (40, 62, 84):
        d.arc([420 - r, 270 - r, 420 + r, 270 + r], -40, 40, fill=(10, 210, 255), width=5)
    img.save(os.path.join(DOCS, "aparelho.png"), optimize=True)


def main():
    os.makedirs(DOCS, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix="dkshow_")
    build(tmp)
    only = set(sys.argv[1:])
    run = lambda k: not only or k in only
    if run("maps"):
        maps(tmp)
    if run("hero"):
        hero(tmp)
    if run("clips"):
        clips(tmp)
    if run("trailer"):
        trailer(tmp)
    if run("cars"):
        cars()
    if run("device"):
        device(tmp)
    shutil.rmtree(tmp, ignore_errors=True)
    for f in sorted(glob.glob(os.path.join(DOCS, "*")) + glob.glob(os.path.join(DOCS, "*", "*"))):
        if os.path.isfile(f):
            print("%8.0f KB  %s" % (os.path.getsize(f) / 1024, os.path.relpath(f, ROOT)))


if __name__ == "__main__":
    main()
