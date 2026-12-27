"""The briefing's background for any width, laid out like the original's 640x480 page (all places are its units) and drawn new.
Usage: python page.py <folder with logo.py's pictures and land50.json> <width> <height> <picture>"""
import json, math, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

IN, PW, PH, OUT = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
S = PH / 480                       # pixels per unit
UW = PW / S                        # the page's width in units
CX = UW / 2
F = 2                              # finer while drawing
hexa = lambda c: np.array([int(c[i:i + 2], 16) for i in (0, 2, 4)], float)
page = np.zeros((PH, PW, 3), np.float32)
yy = (np.arange(PH) + .5) / S
xx = (np.arange(PW) + .5) / S


def smooth(a, b, v):
    t = np.clip((v - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


class Mask:
    """a strip of the page, drawn finer, from y0 to y1"""
    def __init__(s, y0, y1):
        s.r0, s.r1 = round(y0 * S), round(y1 * S)
        s.i = Image.new('L', (PW * F, (s.r1 - s.r0) * F))
        s.d = ImageDraw.Draw(s.i)
    def p(s, pts): return [(x * S * F, (y * S - s.r0) * F) for x, y in pts]
    def poly(s, pts, v=255): s.d.polygon(s.p(pts), fill=v)
    def line(s, pts, w, v=255): s.d.line(s.p(pts), fill=v, width=max(1, round(w * S * F)), joint='curve')
    def get(s, blur=0):
        i = s.i.resize((PW, s.r1 - s.r0), Image.BOX)
        if blur: i = i.filter(ImageFilter.GaussianBlur(blur * S))
        return np.asarray(i, np.float32) / 255
    def lay(s, colour, strength=1, blur=0, add=False, by=None):
        a = s.get(blur)[..., None] * strength
        if by is not None: a = a * by[..., None]
        t = page[s.r0:s.r1]
        t += a * hexa(colour) if add else a * (hexa(colour) - t)


def flat(y0, y1, colour): page[round(y0 * S):round(y1 * S)] = hexa(colour)


def land(strip, lon0, lat0, scale, y0):
    """coastlines: lon0 in the middle of the page, lat0 at y0"""
    m = Mask(*strip)
    for f in json.load(open(IN + '/land50.json'))['features']:
        g = f['geometry']
        for poly in ([g['coordinates']] if g['type'] == 'Polygon' else g['coordinates']):
            for n, ring in enumerate(poly):
                pts = [(CX + (x - lon0) * scale, y0 - (y - lat0) * scale) for x, y in ring]
                if len(pts) > 3 and max(q[0] for q in pts) > 0 and min(q[0] for q in pts) < UW and max(q[1] for q in pts) > strip[0] and min(q[1] for q in pts) < strip[1]:
                    m.poly(pts, 0 if n else 255)
    return m


# ---- head
h0, h1 = 4, 80
a, b = round(h0 * S), round(h1 * S)
gx, gy = np.meshgrid(xx, yy[a:b])
ang = np.arctan2(gy - 100, gx - CX)
rays = .5 + .5 * np.sin(ang * 95 + 1.7 * np.sin(ang * 13))
near = np.exp(-((gx - CX) / (UW * .33)) ** 2)
page[a:b] = hexa('0b171c') + (hexa('16343a') - hexa('0b171c')) * (.18 + .5 * near + .22 * rays * (.4 + near))[..., None]
m = land((h0, h1), 12, 39.5, max(2.55, UW / 345), 44)
hatch = .72 + .28 * (((gx * 1.3 + gy * 1.3) % 1.6) < .8)
m.lay('2f5a58', .22, by=hatch)
e = np.clip(m.get(.25) - m.get(1.1), 0, 1)[..., None]
page[a:b] += e * hexa('4d8480') * .2
def dial(cx, cy, r, side, strip, first, last, step=1.62, numbers=True):
    """a dial's rim with its marks pointing outwards; side 1 = right, -1 = left"""
    thin, thick, rim = Mask(*strip), Mask(*strip), Mask(*strip)
    at = lambda q, w: (cx + side * q * math.cos(math.radians(w)), cy - q * math.sin(math.radians(w)))
    rim.line([at(r, w / 4) for w in range(first * 4, last * 4 + 1)], .5)
    n = 0
    w = first
    while w <= last:
        big = n % 5 == 0
        (thick if big else thin).line([at(r + .4, w), at(r + (18 if big else 11.5), w)], 1.7 if big else .75)
        n, w = n + 1, w + step
    rim.lay('3f807b', .55); thin.lay('7fa39c', .5); thick.lay('6f8a82', .55)
# circles through three points each of the original's rims, moved to the corners
dial(UW - 640 + 422, 160, 178, 1, (h0, h1), 20, 78)
dial(218, 160, 178, -1, (h0, h1), 20, 78)
from PIL import ImageFont
def number(t, x, y, turn, size, strength):
    f = ImageFont.truetype('C:/Windows/Fonts/bahnschrift.ttf', round(size * S * 2))
    i = Image.new('L', (round(size * S * 6),) * 2); ImageDraw.Draw(i).text((i.width / 2,) * 2, t, fill=255, font=f, anchor='mm')
    i = i.rotate(turn, Image.BICUBIC).resize((i.width // 2,) * 2, Image.LANCZOS); k = np.asarray(i, np.float32)[..., None] / 255 * strength
    X, Y = round(x * S - i.width / 2), round(y * S - i.height / 2)
    y0, y1, x0, x1 = max(a, Y), min(b, Y + i.height), max(0, X), min(PW, X + i.width)
    if y1 > y0 and x1 > x0: page[y0:y1, x0:x1] += k[y0 - Y:y1 - Y, x0 - X:x1 - X] * hexa('3f7a76')
for t, w in (('10', 57.5), ('20', 49.4), ('30', 41.3), ('40', 33.2)):
    for side, cx in ((1, UW - 640 + 422), (-1, 218)):
        number(t, cx + side * 207 * math.cos(math.radians(w)), 160 - 207 * math.sin(math.radians(w)), side * (w - 90), 11, .5)
shade = smooth(3, 17, gy) * (.35 + .65 * smooth(4, 16, gx) * smooth(4, 16, UW - gx)) * (1 - .25 * smooth(70, 80, gy))
page[a:b] *= shade[..., None]

# ---- middle with its grid; a line every 9.2 and 9.6 units, counted from the middle, every fifth and fourth stronger
g0, g1 = 115, 403
a, b = round(g0 * S), round(g1 * S)
gx, gy = np.meshgrid(xx, yy[a:b])
cell = .5 + .5 * np.sin((gy - g0) / 19.2 * math.tau - .6)
page[a:b] = hexa('05090b') + (hexa('0b1316') - hexa('05090b')) * cell[..., None]
glow = np.exp(-((gx - CX) / (UW * .42)) ** 2 - ((gy - 259) / 150) ** 2)
page[a:b] *= (.8 + .35 * glow)[..., None]
def rule(v, step, every, w, off=0):
    n = np.round((v - off) / step); d = np.abs(v - off - n * step)
    px = 1 / S
    return np.clip((w / 2 - d) / px + .5, 0, 1) * np.where(n % every == 0, 1, .62)
v = rule(xx - CX, 9.2, 5, .75); h = rule(yy[a:b], 9.6, 4, .75, 259)
grid = np.maximum(v[None, :], h[:, None]) * (.75 + .4 * glow)
page[a:b] += grid[..., None] * (hexa('16292d') - hexa('05090b'))
page[a:b] *= (.25 + .75 * smooth(4, 14, gx) * smooth(4, 14, UW - gx))[..., None]

# ---- the two bands; the lower one is the upper one upside down
def band(flip):
    y = lambda v: 518 - v if flip else v
    strip = (403, 439) if flip else (79, 115)
    flat(*strip, '0b1617')
    both = lambda pts: ([(p, y(q)) for p, q in pts], [(UW - p, y(q)) for p, q in pts])
    m = Mask(*strip)
    for p in both([(66, 80), (82, 80), (99, 116), (83, 116)]): m.poly(p)
    m.lay('1d2e2f', .8, 1.6)
    m = Mask(*strip)
    for p in both([(-5, 87.4), (68, 87.4), (81.4, 108.2), (-5, 108.2)]): m.poly(p)
    inside = m.get(); m.lay('0f1b1d')
    m = Mask(*strip)
    for p in both([(-5, 91.5), (66.5, 91.5), (74.5, 104.2), (-5, 104.2)]): m.poly(p)
    m.lay('30474a', 1, 1.5, by=inside)
    m = Mask(*strip)
    m.poly([(80, y(87.4)), (UW - 80, y(87.4)), (UW - 93.6, y(108.2)), (93.6, y(108.2))]); m.lay('2c4244')
    m = Mask(*strip)
    m.poly([(83.2, y(89.2)), (UW - 83.2, y(89.2)), (UW - 94.6, y(106.4)), (94.6, y(106.4))]); m.lay('000000')
    m = Mask(*strip); q = [(84.8, y(90)), (UW - 84.8, y(90)), (UW - 95.2, y(105.6)), (95.2, y(105.6))]; m.poly(q); k = m.get(); m.lay('182526')
    X, Y = np.meshgrid(xx, yy[m.r0:m.r1]); u, w = (X - CX) / 4 % 1, (Y - y(97.8)) / 4 % 1
    soft = lambda t: np.clip((.33 - np.abs(t - .5)) * 4 * S + .5, 0, 1)
    page[m.r0:m.r1] += (k * soft(u) * soft(w))[..., None] * (hexa('3a5153') - hexa('182526'))
    m = Mask(*strip)
    for l in (80.4, 114.6): m.line([(0, y(l)), (UW, y(l))], 1.3)
    m.lay('3a5254')
    m = Mask(*strip)
    for p in both([(0, 87.6), (68, 87.6), (81.2, 108), (0, 108)]): m.line(p, 1.3)
    m.lay('33494b')
    if flip:                       # the money's own field
        for x in (CX - 71, CX + 52.5):
            for w, c in ((3.4, '000000'), (1.2, '3a5254')):
                m = Mask(*strip); m.line([(x, 412), (x, 429)], w); m.lay(c)
        m = Mask(*strip)
        m.poly([(CX - 59 + (6.8 if i % 2 == 0 else 2.72) * math.sin(i * math.pi / 5), 421.6 - (6.8 if i % 2 == 0 else 2.72) * math.cos(i * math.pi / 5)) for i in range(10)])
        m.lay('000000', .8, .8); m.lay('a9d8cc')
band(False); band(True)

# ---- foot
f0, f1 = 439, 476
a, b = round(f0 * S), round(f1 * S)
gx, gy = np.meshgrid(xx, yy[a:b])
page[a:b] = hexa('0a1419') + (hexa('0f2027') - hexa('0a1419')) * np.exp(-((gx - CX) / (UW * .4)) ** 2)[..., None]
m = land((f0, f1), 12, -16, max(2.55, UW / 345), 457)
m.lay('3a4a4a', .36, by=.75 + .25 * (((gx * 1.3 + gy * 1.3) % 1.6) < .8))
m = Mask(f0, f1)
for r, cy in ((150, 309), (330, 215)):
    m.line([(CX + r * math.cos(math.radians(w / 2)), cy + r * math.sin(math.radians(w / 2))) for w in range(0, 361)], .55)
m.lay('4a6366', .55)
rim, thin, thick = Mask(f0, f1), Mask(f0, f1), Mask(f0, f1)
for side in (1, -1):
    X = lambda x: x if side > 0 else UW - x
    rim.line([(X(24), 440), (X(46), 478)], 1.4)
    for n in range(-1, 8):
        x, y = 24 + (n * 5.1 + 2) * .5, 440 + (n * 5.1 + 2) * .87
        big = n % 5 == 2
        (thick if big else thin).line([(X(x), y), (X(x - (24 if big else 13)), y + (24 if big else 13) * .57)], 2.6 if big else 1.7)
rim.lay('3c4848', .8); thin.lay('3c4848', .75); thick.lay('3c4848', .85)
page[a:b] *= ((.55 + .45 * smooth(f0, f0 + 8, gy)) * (.35 + .65 * smooth(4, 14, gx) * smooth(4, 14, UW - gx)))[..., None]

# ---- frame
R = Image.new('RGB', (PW, PH)); A = Image.new('L', (PW, PH)); d, t = ImageDraw.Draw(R), ImageDraw.Draw(A)
t.rectangle((0, 0, PW, PH), fill=255)
for inset, c in ((0, '4b5a5e'), (1, '161e20'), (2, '2a393d'), (3, '35464a')):
    q = round(inset * S); d.rounded_rectangle((q, q, PW - 1 - q, PH - 1 - q), radius=round((5 - inset) * S), fill='#' + c)
q = round(4 * S); t.rounded_rectangle((q, q, PW - 1 - q, PH - 1 - q), radius=round(1.5 * S), fill=0)
k = np.asarray(A, np.float32)[..., None] / 255
page = page * (1 - k) + np.asarray(R, np.float32) * k

# ---- letters, stars, emblem, with a glow behind the emblem
X0, Y0, W, H = 110, 6, 402, 72
a = np.exp(-(((xx[None, :] - CX) / 34) ** 2 + ((yy[:, None] - 52) / 26) ** 2)) * (yy[:, None] > h0) * (yy[:, None] < h1)
page += a[..., None].astype(np.float32) * hexa('2f6664') * .75
im = Image.fromarray(np.clip(page + np.random.default_rng(47).normal(0, .6, page.shape), 0, 255).astype(np.uint8)).convert('RGBA')
for n in ('title', 'words', 'emblem'):
    i = Image.open(f'{IN}/{n}.png').convert('RGBA').resize((round(W * S), round(H * S)), Image.LANCZOS)
    im.alpha_composite(i, (round((CX - 320.6 + X0) * S), round(Y0 * S)))
im.convert('RGB').save(OUT)
print(OUT, im.size)
