#!/usr/bin/env python3
"""Draws the panel as the plugin will: material, print, then the rendered parts. Lengths are panel units (2560 x 1080).
   python3 tools/preview/panel.py OUT.png     the preview
   python3 tools/preview/panel.py --export    what the plugin draws from: res/panel.jpg (no pointers, no light, an empty display),
                                              res/case.jpg, res/led.png and src/Layout.h (where everything sits, in this file's order)"""
import sys, math, os, random
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
R = os.path.dirname(os.path.abspath(__file__)) + "/../../"
W, H, S = 2560, 1080, 2
EXPORT = sys.argv[1] == "--export"
rnd = random.Random(7); npr = np.random.default_rng(7)
_f = {}
def font(size, wt=600, wd=112):
    k = (size, wt, wd)
    if k not in _f:
        f = ImageFont.truetype(R + "fonts/Saira.ttf", int(size * S)); ax = f.get_variation_axes()
        f.set_variation_by_axes([wt if b"eight" in (a["name"] if isinstance(a["name"], bytes) else a["name"].encode()) else wd for a in ax]); _f[k] = f
    return _f[k]
def noise(w, h, cell):
    a = npr.normal(0, 1, (int(h / cell) + 3, int(w / cell) + 3)).astype(np.float32)
    return np.asarray(Image.fromarray(a).resize((w, h), Image.BICUBIC))
w, h = W * S, H * S
yy, xx = np.mgrid[0:h, 0:w].astype(np.float32); xx /= w; yy /= h
lamp = np.exp(-(((xx - .20) / .42) ** 2 + ((yy - .10) / .75) ** 2)) * 1.0 + np.exp(-(((xx - .80) / .30) ** 2 + ((yy - 1.0) / .30) ** 2)) * .25
def powder(base, grain, gloss):
    g = noise(w, h, 2.2) * .6 + noise(w, h, 4.5) * .5; g = g - np.roll(g, (2, 2), (0, 1)) * .75      # little bumps, lit from the upper left
    m = noise(w, h, 260) * .010 + noise(w, h, 70) * .005
    l = (0.88 + gloss * lamp + m)[..., None] * np.array(base, np.float32); return l + (g * grain)[..., None]
img = powder((66, 64, 61), 5.4, .36)
Rm = lambda: Image.new("L", (w, h), 0)
def poly(pts, r=14):
    """a polygon with rounded corners, as points"""
    out = []; n = len(pts)
    for i in range(n):
        p0, p1, p2 = [np.array(pts[(i + k) % n], float) for k in (-1, 0, 1)]
        a = p1 + (p0 - p1) / np.linalg.norm(p0 - p1) * r; b = p1 + (p2 - p1) / np.linalg.norm(p2 - p1) * r
        for t in np.linspace(0, 1, 12): out.append(tuple(((1 - t) ** 2 * a + 2 * t * (1 - t) * p1 + t * t * b) * S))
    return out
boxes = [
    [(265, 140), (1657, 140), (1657, 518), (56, 518), (56, 347), (228, 347)],                          # arp, matrix, modulators, oscillators
    [(1825, 140), (2486, 140), (2486, 518), (1825, 518)],
    [(56, 562), (750, 562), (750, 822), (574, 822), (530, 988), (56, 988)],
    [(1825, 562), (2486, 562), (2486, 750), (1825, 750)], [(1825, 794), (2486, 794), (2486, 988), (1825, 988)]]
inner = Rm(); d = ImageDraw.Draw(inner)
for b in boxes: d.polygon(poly(b), fill=255)
mix = Rm(); ImageDraw.Draw(mix).rectangle([1657 * S, 140 * S, 1825 * S, 988 * S], fill=255)
def lay(mask, tex):
    global img
    a = (np.asarray(mask).astype(np.float32) / 255)[..., None]; img = img * (1 - a) + tex * a
if EXPORT:
    cs = np.clip(img, 0, 255).astype(np.uint8)
    Image.fromarray(cs).resize((W, H), Image.LANCZOS).save(R + "res/case.jpg", quality=82)
lay(inner, powder((41, 45, 46), 1.5, .42)); lay(mix, powder((121, 129, 132), 1.6, .26))
paint = Image.new("RGBA", (w, h), (0, 0, 0, 0)); D = ImageDraw.Draw(paint)
WHT, GRY, CHIP, DARK = (228, 231, 231, 255), (152, 160, 162, 255), (98, 107, 110, 255), (38, 42, 43, 255)
for b in boxes: q = poly(b); D.line(q + [q[0], q[1]], fill=WHT, width=int(4.4 * S), joint="curve")
D.rectangle([1657 * S, 140 * S, 1825 * S, 988 * S], outline=WHT, width=int(4.0 * S))
BOX = []
def text(x, y, s, size=20.5, col=WHT, wt=640, wd=112, a="mm", room=None):
    """print; with room, the letters get narrower, then smaller, until they fit"""
    while room and font(size, wt, wd).getlength(s) / S > room:
        if wd > 84: wd -= 4
        else: size -= .5
    q = D.textbbox((x * S, y * S), s, font=font(size, wt, wd), anchor=a); BOX.append((s, *[c / S for c in q])); D.text((x * S, y * S), s, font=font(size, wt, wd), fill=col, anchor=a)
def tab(x, y, s):
    tw = font(18, 560).getlength(s) / S; x2 = x + tw + 46
    D.polygon([(p[0] * S, p[1] * S) for p in [(x, y + 1), (x + 3, y - 18), (x + 10, y - 26), (x2 - 14, y - 26), (x2 - 6, y - 18), (x2, y + 1)]], fill=WHT); text((x + x2) / 2, y - 12, s, 18, DARK, 600)
for t in [(258, 140, "MATRIX"), (462, 140, "MODULATORS"), (980, 140, "OSCILLATORS"), (1682, 140, "MIXER"), (1848, 140, "FILTERS"), (60, 347, "ARP"), (60, 562, "EFFECTS"), (1848, 562, "FILTER ENVELOPE"), (1848, 794, "AMPLIFIER ENVELOPE")]: tab(*t)
def chip(x0, y, x1, col=CHIP, hh=11.5): D.rounded_rectangle([x0 * S, (y - hh) * S, x1 * S, (y + hh) * S], 4 * S, fill=col)
def frame(x0, y0, x1, y1): D.rounded_rectangle([x0 * S, y0 * S, x1 * S, y1 * S], 6 * S, outline=GRY, width=int(2 * S))
def sep(x, y0, y1): D.line([x * S, y0 * S, x * S, y1 * S], fill=(84, 82, 78, 255), width=int(7 * S))
sep(247, 362, 512); sep(441, 146, 512); sep(955, 146, 512); D.line([(445 * S), 180 * S, 716 * S, 180 * S], fill=(84, 82, 78, 255), width=5 * S)
knobs, btns, leds = [], [], []
def knob(x, y, name, v=.5, lo="0", hi="12", sub=None, col=WHT, lab=True, mark=None):
    knobs.append((x, y, v))
    for i in range(11):
        if i in (0, 10): continue
        a = math.radians(-150 + 30 * i); tx, ty = x + 66 * math.sin(a), y - 66 * math.cos(a)
        if mark and i == 5: D.line([(p[0] * S, p[1] * S) for p in [(x - 7, y - 70), (x + 7, y - 70), (x, y - 59), (x - 7, y - 70)]], fill=col, width=int(2.2 * S)); continue
        D.ellipse([(tx - 3.3) * S, (ty - 3.3) * S, (tx + 3.3) * S, (ty + 3.3) * S], fill=col)
    text(x - 37, y + 55, lo, 17.5, col); text(x + 37, y + 55, hi, 17.5, col)
    if lab: text(x, y + 82, name, 20.5, col, room=136)
def btn(x, y, name=None, on=None, dy=57):
    btns.append((x, y))
    if name: text(x, y + dy, name, 19.5, wd=104, room=62)
    if on is not None: leds.append((x, y - 58, on))
def lst(x, y, items, on, dy=28.6, room=66):
    for i, n in enumerate(items): leds.append((x, y + i * dy, i in on)); text(x + 16, y + i * dy, n, 17.8, WHT, 620, 100, "lm", room)
R1, R2 = 222, 428
# --- upper left
knob(123, 225, "VOLUME", .74, "", ""); 
btn(119, R2, "EDIT", False); btn(191, R2, "ARP ON", True)
btn(302, 244); btn(374, 244); text(338, 298, "TARGET"); 
for sx, m in ((276, 1), (400, 1)): D.polygon([(p[0] * S, p[1] * S) for p in ([(sx - 6, 304), (sx + 6, 304), (sx, 292)] if sx < 300 else [(sx - 6, 292), (sx + 6, 292), (sx, 304)])], fill=WHT)
chip(268, 372, 336); text(302, 372, "MOD", 18.5); btn(302, R2, "SELECT"); lst(358, 343, [f"SLOT {i}" for i in range(1, 7)], {0, 1, 3})
# --- modulators
for i, (lx, o) in enumerate(((498, 1), (576, 0), (654, 0))): leds.append((lx, 164, o)); text(lx + 14, 164, f"LFO {i+1}", 17.5, WHT, 600, 104, "lm")
btn(497, 244, "EDIT", None, 54); btn(569, 244, "ENV", None, 54); btn(684, 244, "SHAPE", None, 54)
for i in range(5):
    y = 180 + i * 29.5; leds.append((740, y, i == 1)); p = [[(-9 + k, -6 * math.sin(k / 18 * 2 * math.pi)) for k in range(19)], [(-9, 6), (0, -6), (9, 6)], [(-9, 6), (-9, -6), (9, 6)], [(-9, 6), (-9, -6), (1, -6), (1, 6), (9, 6)]]
    if i < 4: D.line([((768 + a) * S, (y + b) * S) for a, b in p[i]], fill=WHT, width=int(2.4 * S), joint="curve")
    else: text(757, y, "RND", 17.8, WHT, 620, 100, "lm")
knob(868, R1, "RATE", .58)
for x, n, it, on in ((497, "LFO 1", ["OSC 1", "OSC 2/3", "PW", "RESO", "GAIN", "ASSIGN"], {1}), (684, "LFO 2", ["CUTOFF 1", "CUTOFF 2", "SHAPE", "FM AMT", "PAN", "ASSIGN"], {0, 2})):
    chip(x - 35, 372, x + 35); text(x, 372, n, 18.5); btn(x, R2, "SELECT"); lst(x + 57, 343, it, on)
chip(845, 372, 915); text(880, 372, "LFO 3", 18.5); btn(880, R2, "SELECT")
# --- oscillators
chip(976, 304, 1617, CHIP, 13)
for x, n, v, lo, hi, m in ((1042, "SHAPE", .62, "WAVE", "PULSE", 0), (1208, "WAVE / PW", .4, "0", "12", 0), (1382, "SEMITONE", .5, "-48", "+48", 1), (1552, "DETUNE", .27, "0", "12", 0)): knob(x, R1, n, v, lo, hi, mark=m)
frame(976, 331, 1210, 357)
for i, x in enumerate((1002, 1080, 1156)): leds.append((x - 6, 344, i == 0)); text(x + 7, 344, f"OSC {i+1}", 17, WHT, 620, 92, "lm")
btn(1010, R2, "SELECT"); btn(1082, R2, "MODEL"); btn(1154, R2, "OSC3 ON"); leds.append((1154, 378, True))
lst(1232, 343, ["CLASSIC", "HYPER", "WAVE", "GRAIN", "FORMANT"], {3}, 31, 72)
btn(1367, R2, "MONO", False); btn(1439, R2, "SYNC", True); knob(1552, R2 - 14, "FM AMOUNT", .33)
# --- mixer
knob(1740, R1, "OSC BALANCE", .5, "1", "2", mark=1); knob(1740, 412, "SUB OSC", .45); knob(1740, 680, "OSC VOLUME", .72); knob(1740, 878, "NOISE", .1)
# --- filters
chip(2004, 304, 2308, CHIP, 13); FX = (1921, 2078, 2233, 2389)
knob(FX[0], R1, "CUTOFF", .56); knob(FX[1], R1, "RESONANCE", .38); knob(FX[2], R1, "ENV AMOUNT", .64); knob(FX[3], R1, "BALANCE", .5, "1", "2", mark=1)
knob(FX[0], R2 - 14, "CUTOFF 2", .5, "-6", "+6", mark=1); btn(2043, R2, "EDIT", False); btn(2115, R2, "FILT 1")
for i, n in enumerate(("AF", "LP", "HP", "BP", "BS")): y = 343 + i * 28.6; leds.append((2174, y, i == 0)); leds.append((2223, y, i == 1)); text(2198, y, n, 18.5)
text(2198, 485, "MODE"); btn(2283, R2, "FILT 2"); btn(2355, R2); btn(2427, R2); text(2391, 485, "SELECT"); leds.append((2355, 370, True)); leds.append((2427, 370, True))
for yy0, vs in ((640, (.02, .46, .3, .4)), (870, (.05, .6, .82, .52))):
    for x, n, v in zip(FX, ("ATTACK", "DECAY", "SUSTAIN", "RELEASE"), vs): knob(x, yy0, n, v)
# --- effects
def strip(y, items, on, x1):
    frame(82, y - 14, x1, y + 14)
    for i, (x, n) in enumerate(items): leds.append((x, y, i in on)); text(x + 14, y, n, 18.5, WHT, 620, 104, "lm")
strip(588, [(105, "DELAY"), (226, "REVERB"), (361, "LOW EQ"), (470, "MID EQ"), (580, "HIGH EQ")], {0, 1}, 706)
btn(119, 690, "SELECT"); btn(191, 690, "EDIT", False)
for x, n, v in ((308, "SEND", .42), (476, "TIME / COLOR", .55), (646, "FEEDBACK", .36)): knob(x, 676, n, v)
frame(82, 780, 560, 806)
for x, n, o in ((100, "DIST", 0), (177, "CHAR", 0), (258, "CHORUS", 1), (358, "PHASER", 0), (452, "ATOMIZER", 1)): leds.append((x, 793, o)); text(x + 13, 793, n, 17.2, WHT, 620, 96, "lm")
btn(119, 888, "SELECT"); btn(191, 888, "EDIT", False); knob(308, 878, "TYPE / MIX", .5); knob(462, 878, "INTENSITY", .64)
for i in range(5): leds.append((595 + i * 28.5, 868, i == 2))
D.polygon([(p[0] * S, p[1] * S) for p in [(582, 838), (644, 847), (582, 847)]], fill=WHT); D.polygon([(p[0] * S, p[1] * S) for p in [(723, 838), (661, 847), (723, 847)]], fill=WHT)
btn(616, 922); btn(688, 922); text(652, 978, "OCTAVE"); text(594, 977, "–", 24); text(710, 977, "+", 24)
# --- middle
for y, a, b in ((579, "UNDO", "REDO"), (692, "INIT", "MUTATE"), (805, "STORE", "BROWSE"), (918, "HOLD", "TAP")): btn(807, y, a, None, 53); btn(879, y, b, None, 53)
def arrows(y, s):
    text(1568, y, s); D.polygon([(p * S, q * S) for p, q in [(1510, y - 6), (1510, y + 6), (1500, y)]], fill=WHT); D.polygon([(p * S, q * S) for p, q in [(1626, y - 6), (1626, y + 6), (1636, y)]], fill=WHT)
for y, a, b in ((579, None, "PRESET"), (692, "PANEL", "SOUND"), (805, None, "PAGE"), (918, None, "VALUE")):
    btn(1532, y, a, None, 53); btn(1604, y, b if a else None, None, 53)
    if not a: arrows(y + 53, b)
for x, n in ((1037, "VALUE 1"), (1204, "VALUE 2"), (1370, "VALUE 3")): knob(x, 888, n, {1037: .3, 1204: .62, 1370: .45}[x], "–", "+")
# --- names
text(66, 66, "MÄNNERSCHNUPFEN", 60, WHT, 800, 125, "lm")
def germ(cx, cy, r, col):
    """our own sign: a germ, eight studs round a ring"""
    D.ellipse([(cx - r) * S, (cy - r) * S, (cx + r) * S, (cy + r) * S], outline=col, width=int(r * .30 * S))
    for i in range(8):
        a = i * math.pi / 4 + .2; q = r * 1.52; D.line([(cx + r * .9 * math.cos(a)) * S, (cy + r * .9 * math.sin(a)) * S, (cx + q * math.cos(a)) * S, (cy + q * math.sin(a)) * S], fill=col, width=int(r * .17 * S))
        D.ellipse([(cx + q * math.cos(a) - r * .2) * S, (cy + q * math.sin(a) - r * .2) * S, (cx + q * math.cos(a) + r * .2) * S, (cy + q * math.sin(a) + r * .2) * S], fill=col)
germ(1740, 562, 20, DARK); leds.append((1740, 562, True))
for x, s in ((2404, "♥"), (2458, "?")):
    D.ellipse([(x - 17) * S, 45 * S, (x + 17) * S, 79 * S], outline=GRY, width=2 * S)
    if s == "?": text(x, 62, "?", 22, GRY)
    else: D.rounded_rectangle([(x - 8) * S, 55 * S, (x + 4) * S, 69 * S], 3 * S, fill=GRY); D.arc([(x + 1) * S, 57 * S, (x + 10) * S, 66 * S], -90, 90, fill=GRY, width=int(2.4 * S))
# --- nothing may touch: every word against words, buttons, knobs and lamps
def hit(a, b, m=0): return a[0] < b[2] - m and b[0] < a[2] - m and a[1] < b[3] - m and b[1] < a[3] - m
bad = [(BOX[i][0], BOX[j][0]) for i in range(len(BOX)) for j in range(i) if hit((BOX[i][1] - 3, *BOX[i][2:4], BOX[i][4]), BOX[j][1:])]
bad += [(b[0], "button", x, y) for b in BOX for x, y in btns if hit(b[1:], (x - 37, y - 37, x + 37, y + 37))]
bad += [(b[0], "knob", x, y) for b in BOX for x, y, _ in knobs if math.hypot(max(b[1] - x, 0, x - b[3]), max(b[2] - y, 0, y - b[4])) < 48]
bad += [(b[0], "lamp", x, y) for b in BOX for x, y, _ in leds if hit(b[1:], (x - 8, y - 8, x + 8, y + 8))]
bad += [("lamp", "button", x, y) for x, y, _ in leds for u, v in btns if abs(x - u) < 43 and abs(y - v) < 43]
bad += [("lamp", "knob", x, y) for x, y, _ in leds for u, v, _ in knobs if math.hypot(x - u, y - v) < 60]
print("overlaps:", bad or "none")
# the print is worn a little and takes the light with the panel
pa = np.asarray(paint).astype(np.float32); wear = np.clip(1.0 - np.clip(noise(w, h, 3) * .5 + noise(w, h, 90) * .55 - 1.45, 0, 1) * .32, 0, 1)
al = pa[..., 3:] / 255 * wear[..., None] * .97; img = img * (1 - al) + pa[..., :3] * (0.90 + .14 * lamp)[..., None] * al
tag = Image.open(R + "res/swtdr34mz-tag.png").convert("RGBA"); th = 44 * S; tag = tag.resize((int(tag.width * th / tag.height), th), Image.LANCZOS)
base = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).convert("RGBA")
ta = np.asarray(tag).astype(np.float32); m = ta[..., 3] * (ta[..., :3].mean(-1) / max(ta[..., :3].max(), 1)); t2 = Image.new("RGBA", tag.size, (205, 209, 209, 0)); t2.putalpha(Image.fromarray(m.astype(np.uint8))); base.alpha_composite(t2, (int(2486 * S - tag.width), 1002 * S))
# --- display: a smoked plate let into the panel, the LCD behind it
def soft(box, r, blur, col, dx=0, dy=0):
    l = Image.new("L", (w, h), 0); ImageDraw.Draw(l).rounded_rectangle([(c + (dx, dy)[i % 2]) * S for i, c in enumerate(box)], r * S, fill=255); l = l.filter(ImageFilter.GaussianBlur(blur * S)); q = Image.new("RGBA", (w, h), col); q.putalpha(l.point(lambda v: v * col[3] // 255)); base.alpha_composite(q)
PL = (940, 560, 1472, 812); LC = (968, 580, 1444, 756)
soft(PL, 16, 3, (0, 0, 0, 200)); soft(PL, 16, 1, (150, 150, 148, 70), 0, 1.5)
dd = ImageDraw.Draw(base); dd.rounded_rectangle([c * S for c in PL], 15 * S, fill=(15, 17, 18, 255))
pw, ph = 238, 88; L = Image.new("L", (pw, ph), 0); g = ImageDraw.Draw(L); g.fontmode = "1"; J = lambda z: ImageFont.truetype(R + "fonts/Jersey10-Regular.ttf", z)
if not EXPORT: g.text((4, 0), "39.2  I'M DYING, HONEY", font=J(20), fill=255); g.text((pw - 4, 1), "PAD", font=J(20), fill=255, anchor="ra"); g.line([2, 20, pw - 3, 20], fill=255)
N = pw - 8; prev = None
for i in range(0 if EXPORT else N):
    p = i / N * 3 * 2 * math.pi; gr = math.exp(-((i % 76 - 30) / 17) ** 2); y = 41 - 15 * gr * math.sin(p * 5.0) - 3 * math.sin(p)
    if prev: g.line([3 + i, prev, 4 + i, y], fill=255)
    prev = y
for x, a, b in () if EXPORT else ((40, "Table", "Fever 7"), (119, "Shape", "62"), (198, "Wave", "45")): g.text((x, 59), a, font=J(15), fill=255, anchor="ma"); g.text((x, 71), b, font=J(18), fill=255, anchor="ma")
lw, lh = (LC[2] - LC[0]) * S, (LC[3] - LC[1]) * S; on = np.asarray(L.resize((lw, lh), Image.NEAREST)).astype(np.float32) / 255
gx = (np.arange(lw) % (lw / pw) < .55).astype(np.float32); gy = (np.arange(lh) % (lh / ph) < .55).astype(np.float32); grid = np.maximum(gx[None], gy[:, None])
u, v = np.meshgrid(np.linspace(0, 1, lw), np.linspace(0, 1, lh)); back = (.92 + .10 * np.exp(-((u - .5) ** 2 * 3 + (v - .5) ** 2 * 3)))[..., None] * np.array((163, 196, 197), np.float32)
sh = np.asarray(Image.fromarray((on * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.6 * S))).astype(np.float32) / 255; sh = np.roll(sh, (3 * S // 2, 3 * S // 2), (0, 1))
lcd = back * (1 - .16 * sh[..., None]) * (1 - .025 * (1 - grid))[..., None]; o = (on * (1 - .22 * grid) * .9)[..., None]; lcd = lcd * (1 - o) + np.array((32, 44, 52), np.float32) * o
ed = np.minimum(np.minimum(u * lw, (1 - u) * lw), np.minimum(v * lh, (1 - v) * lh)) / S; lcd *= (0.55 + .45 * np.clip(ed / 7, 0, 1) ** .6)[..., None]
base.paste(Image.fromarray(np.clip(lcd, 0, 255).astype(np.uint8)), (LC[0] * S, LC[1] * S))
gl = np.zeros((h, w), np.float32); X, Y = xx * W, yy * H; gl += .11 * np.exp(-(((X - Y * .35) - 800) / 70) ** 2) + .05 * np.exp(-((Y - 556) / 22) ** 2)        # a soft window in the glass
mk = Image.new("L", (w, h), 0); ImageDraw.Draw(mk).rounded_rectangle([c * S for c in PL], 15 * S, fill=255); ga = Image.new("RGBA", (w, h), (225, 238, 245, 0)); ga.putalpha(Image.fromarray(np.clip(gl * np.asarray(mk), 0, 255).astype(np.uint8))); base.alpha_composite(ga)
dl = ImageDraw.Draw(base); dl.text((1206 * S, 785 * S), "MAN FLU SYNTHESIZER", font=font(22, 700, 125), fill=(196, 202, 203, 255), anchor="mm")
for a, b in ((968, 1044), (1368, 1444)): dl.line([a * S, 785 * S, b * S, 785 * S], fill=(150, 156, 158, 255), width=3)
# --- parts
def part(n, u): i = Image.open(R + f"res/parts/{n}.png").convert("RGBA"); return i.resize((round(u * S), round(u * S)), Image.LANCZOS)
B = [part(f"button{i}", 130) for i in range(3)]; K = [part(f"knob{i}", 50 * 4.4) for i in range(4)]; L0, L1 = part("led0", 40), part("led1", 40); KS = part("knob_shadow", 50 * 4.4)
def put(i, cx, cy): base.alpha_composite(i, (round(cx * S - i.width / 2), round(cy * S - i.height / 2)))
for n, (x, y) in enumerate(btns): put(B[(n * 7 + 1) % 3].rotate(rnd.uniform(-.35, .35), Image.BICUBIC), x + 6 + rnd.uniform(-.4, .4), y + 6 + rnd.uniform(-.4, .4))
for n, (x, y, v) in enumerate(knobs):
    put(KS if EXPORT else K[(n * 5 + n // 4) % 4], x + 27.5, y + 27.5)        # (the plugin draws the knobs itself, they turn: only their shadow is on the panel)
    if EXPORT: continue
    a = math.radians(-150 + 300 * v); q = 4
    p = Image.new("RGBA", (110 * S * q // 2, 110 * S * q // 2), (0, 0, 0, 0)); pd = ImageDraw.Draw(p); c = p.width / 2; k = S * q / 2
    for wd, col, o in ((10.5, (0, 0, 0, 120), 1.2), (8.6, (150, 152, 150, 255), .0), (6.4, (216, 217, 212, 255), -.5)):
        x0, y0, x1, y1 = [c + z * k + o * k for z in (4 * math.sin(a), -4 * math.cos(a), 35 * math.sin(a), -35 * math.cos(a))]
        pd.line([x0, y0, x1, y1], fill=col, width=int(wd * k)); r = wd * k / 2
        for X0, Y0 in ((x0, y0), (x1, y1)): pd.ellipse([X0 - r, Y0 - r, X0 + r, Y0 + r], fill=col)
    put(p.resize((110 * S, 110 * S), Image.LANCZOS), x, y)
glow = np.zeros((h // 4, w // 4), np.float32)
if EXPORT: LED = leds; leds = [(x, y, False) for x, y, _ in leds]
for x, y, o in leds:
    put(L1 if o else L0, x, y)
    if o:
        for amp, sg in ((.95, 5.5), (.42, 13), (.13, 30)):
            cx, cy, s4 = x * S / 4, y * S / 4, sg * S / 4; r = int(s4 * 4) + 1; y0, x0 = max(int(cy) - r, 0), max(int(cx) - r, 0); Yq, Xq = np.mgrid[y0:min(int(cy) + r, h // 4), x0:min(int(cx) + r, w // 4)]; glow[Yq, Xq] += amp * np.exp(-((Xq - cx) ** 2 + (Yq - cy) ** 2) / (2 * s4 * s4))
G = np.asarray(Image.fromarray(glow).resize((w, h), Image.BICUBIC)); F = np.asarray(base.convert("RGB")).astype(np.float32) / 255
G = np.clip(G, 0, 1.6)[..., None]; F = 1 - (1 - F) * (1 - np.clip(G * np.array((.95, .115, .12)), 0, 1)); core = Image.new("L", (w, h), 0); cd = ImageDraw.Draw(core)
for x, y, o in leds:
    if o: cd.ellipse([(x - 3.6) * S, (y - 3.6) * S, (x + 3.6) * S, (y + 3.6) * S], fill=235)
c = np.asarray(core.filter(ImageFilter.GaussianBlur(1.7 * S))).astype(np.float32)[..., None] / 255; F = F * (1 - c) + np.array((1, .86, .80)) * c
# --- ten years on a desk: dust between the parts, a few hairlines, the edge of the case
E = Image.new("L", (w, h), 0); e = ImageDraw.Draw(E); busy = [(x, y, 52) for x, y, _ in knobs] + [(x, y, 46) for x, y in btns]
free = lambda x, y: all(max(abs(x - a), abs(y - b)) > r for a, b, r in busy) and not (930 < x < 1482 and 550 < y < 822)
for _ in range(1500):
    x, y = rnd.uniform(24, W - 24), rnd.uniform(12, H - 12)
    if free(x, y): r = rnd.choice((.35, .45, .5, .8)); e.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], fill=rnd.randint(28, 92))
for _ in range(26):
    x, y, a, l = rnd.uniform(40, W - 40), rnd.uniform(20, H - 20), rnd.uniform(0, 3.1), rnd.uniform(10, 46)
    if free(x, y) and free(x + l * math.cos(a), y + l * math.sin(a)): e.line([x * S, y * S, (x + l * math.cos(a)) * S, (y + l * math.sin(a)) * S], fill=rnd.randint(18, 42), width=1)
dm = np.asarray(E.filter(ImageFilter.GaussianBlur(.7))).astype(np.float32)[..., None] / 255; F = F * (1 - dm) + np.array((.80, .79, .75)) * dm
bx = np.minimum(xx * W, W - xx * W); by = np.minimum(yy * H, H - yy * H); side = np.clip(1 - bx / 26, 0, 1); F *= (1 - .55 * side ** 2)[..., None]; F += (.10 * np.exp(-((bx - 30) / 5) ** 2))[..., None]; F += (.12 * np.exp(-((yy * H - 3) / 2.2) ** 2))[..., None]; F *= (1 - .5 * np.clip(1 - (H - yy * H) / 9, 0, 1))[..., None]
full = Image.fromarray(np.clip(F * 255 + npr.uniform(-.5, .5, F.shape), 0, 255).astype(np.uint8))
if EXPORT:
    full.save(R + "res/panel.jpg", quality=88, subsampling=0)
    # a lamp that is on, with its light on the panel: 200 units wide, straight alpha
    n = 400; yq, xq = np.mgrid[0:n, 0:n].astype(np.float32); d2 = ((xq - n / 2 + .5) ** 2 + (yq - n / 2 + .5) ** 2) / S / S; e = np.clip((98 - np.sqrt(d2)) / 30, 0, 1); e = e * e * (3 - 2 * e)
    a = np.clip(sum(k * np.exp(-d2 / (2 * q * q)) for k, q in ((.95, 5.5), (.42, 13), (.13, 30))) * e, 0, 1) * .93; col = np.zeros((n, n, 3), np.float32) + np.array((255, 62, 62)); hot = np.clip(np.exp(-d2 / (2 * 3.9 ** 2)) * 1.05, 0, 1)[..., None]; col = col * (1 - hot) + np.array((255, 222, 208)) * hot
    lp = np.asarray(L1.resize((40 * S, 40 * S))).astype(np.float32); o = n // 2 - 40; sub = slice(o, o + 80); la = lp[..., 3:] / 255 * np.clip((9.5 - np.sqrt(d2[sub, sub])) / 1.5, 0, 1)[..., None]
    ca = np.concatenate([col, a[..., None] * 255], -1); base_a = la[..., 0]; A2 = ca[sub, sub, 3] / 255; Ao = A2 + base_a * (1 - A2); ca[sub, sub, :3] = (ca[sub, sub, :3] * A2[..., None] + lp[..., :3] * (base_a * (1 - A2))[..., None]) / np.maximum(Ao, 1e-4)[..., None]; ca[sub, sub, 3] = Ao * 255
    Image.fromarray(np.clip(ca, 0, 255).astype(np.uint8)).save(R + "res/led.png")
    # what years of fingers leave on a cap, four of them side by side, 72 units each: hairlines, a worn patch, dust (they turn with it)
    wr = np.random.default_rng(7); Z = 72 * 4; strip = Image.new("RGBA", (Z * 4, Z)); yw, xw = np.mgrid[0:Z, 0:Z].astype(np.float32); rad = np.hypot(xw - Z / 2, yw - Z / 2) / 4
    for v in range(4):
        sc = Image.new("L", (Z, Z), 0); gw = ImageDraw.Draw(sc)
        for _ in range(26 + 5 * v):
            a0, l0, x0, y0 = wr.uniform(0, 6.3), wr.uniform(14, 90), wr.uniform(0, Z), wr.uniform(0, Z); bend = wr.uniform(-.5, .5); pts = [(x0 + np.cos(a0 + bend * t) * l0 * t, y0 + np.sin(a0 + bend * t) * l0 * t) for t in np.linspace(0, 1, 9)]; gw.line(pts, fill=int(wr.uniform(18, 62)), width=1 if wr.random() < .85 else 2)
        al = np.asarray(sc.filter(ImageFilter.GaussianBlur(.6))).astype(np.float32); ax, ay = Z / 2 + wr.uniform(-40, 40), Z / 2 + wr.uniform(-40, 40); al += 15 * np.exp(-((xw - ax) ** 2 / 3200 + (yw - ay) ** 2 / 1500))
        for _ in range(9): dx, dy, dr = wr.uniform(30, Z - 30), wr.uniform(30, Z - 30), wr.uniform(1, 2.4); al = np.maximum(al, wr.uniform(40, 95) * np.exp(-((xw - dx) ** 2 + (yw - dy) ** 2) / (2 * dr * dr)))
        al *= np.clip((33.5 - rad) / 2, 0, 1); out = np.zeros((Z, Z, 4), np.uint8); out[..., :3] = (206, 208, 206); out[..., 3] = np.clip(al, 0, 255); strip.paste(Image.fromarray(out), (Z * v, 0))
    strip.save(R + "res/wear.png", optimize=True)
    f = lambda q: ", ".join("{%g, %g}" % (x[0], x[1]) for x in q)
    open(R + "src/Layout.h", "w").write("// made by tools/preview/panel.py --export: where everything sits, in panel units, in the order of that file\n#pragma once\nstruct At { float x, y; };\nconstexpr int PANEL_W = %d, PANEL_H = %d;\nstatic const At KNOBS[] = {%s};\nstatic const At BTNS[] = {%s};\nstatic const At LEDS[] = {%s};\nconstexpr float LCD_X = %d, LCD_Y = %d, LCD_W = %d, LCD_H = %d;\n" % (W, H, f(knobs), f(btns), f(LED), LC[0], LC[1], LC[2] - LC[0], LC[3] - LC[1]))
    # the display's letters as dots
    from fontTools.ttLib import TTFont
    ft = TTFont(R + "fonts/Jersey10-Regular.ttf"); cm = ft.getBestCmap(); pf = ImageFont.truetype(R + "fonts/Jersey10-Regular.ttf", 1400 / 75 * 8); rows = []
    for c in list(range(32, 127)) + [0xC4, 0xD6, 0xDC, 0xDF, 0xE4, 0xF6, 0xFC]:
        adv = max(1, round(ft["hmtx"][cm[c]][0] / 75)); g8 = Image.new("L", (16 * 8, 16 * 8), 0); ImageDraw.Draw(g8).text((8, 12 * 8), chr(c), font=pf, fill=255, anchor="ls"); q = np.asarray(g8)[4::8, 4::8] > 127
        rows.append("{%d, {%s}}" % (adv, ", ".join(str(sum(1 << k for k in range(15) if q[r][k + 1])) for r in range(16))))
    open(R + "src/PixelFont.h", "w").write("// made by tools/preview/panel.py --export from Jersey 10 (SIL Open Font License, fonts/): 32..126, then the umlauts; 16 rows a letter, base line under row 11\n#pragma once\n#include <cstdint>\nstruct Glyph { uint8_t adv; uint16_t row[16]; };\nstatic const Glyph GLYPHS[] = {\n" + ",\n".join(rows) + "};\n")
else: full.save("/tmp/full.png"); full.resize((W, H), Image.LANCZOS).save(sys.argv[1])
