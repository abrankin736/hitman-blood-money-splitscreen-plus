"""The briefing's background for any width, laid out like the original's 640x480 page (all places are its units) and drawn new.
Usage: python page.py <folder with logo.py's pictures> <width> <height> <picture>"""
import math, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

IN, PW, PH, OUT = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
S = PH / 480                       # pixels per unit
UW = PW / S                        # the page's width in units
CX = UW / 2
F = 3                              # finer while drawing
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


def rough(pts, amount, seed, times=4):
    """a coast: every side is broken again and again, each time by less"""
    g = np.random.default_rng(seed)
    p = np.array(pts, float)
    for _ in range(times):
        q = np.roll(p, -1, 0); d = q - p
        m = (p + q) / 2 + np.stack([-d[:, 1], d[:, 0]], 1) * g.uniform(-amount, amount, (len(p), 1))
        p = np.stack([p, m], 1).reshape(-1, 2)
    return [tuple(v) for v in p]


def cloud(shape, size, seed):
    """soft patches, 0 to 1"""
    g = np.random.default_rng(seed)
    i = Image.fromarray((g.random((max(2, round(shape[0] / S / size)), max(2, round(shape[1] / S / size)))) * 255).astype(np.uint8))
    return np.asarray(i.resize(shape[::-1], Image.BICUBIC), np.float32) / 255


AT = CX - 320                      # what stands in the middle of the original stays in the middle


# ---- head
# all numbers from here on are measured on the original: rays from above the middle, 1.7 degrees apart; land; two dials
h0, h1 = 4, 80
a, b = round(h0 * S), round(h1 * S)
gx, gy = np.meshgrid(xx, yy[a:b])
fx = (gx - CX) * 640 / UW
ang = np.degrees(np.arctan2(gy + 8, np.abs(fx) + 6))
rays = .5 + .5 * np.cos((ang - 5.1) / 1.7 * math.tau + .5 * np.sin(ang * .9))
rays *= smooth(6, 60, np.abs(fx))
near = np.exp(-(fx / 230) ** 2)
page[a:b] = np.array((10.5, 26, 31), np.float32) + near[..., None] * np.array((6, 13, 13.5), np.float32) + (rays * (.6 + .4 * near))[..., None] * np.array((4.5, 9.5, 10.5), np.float32)
grain = .45 + .75 * cloud(gx.shape, 1.3, 5) * (.4 + .9 * cloud(gx.shape, 5, 6))
LAND = (  # the pieces of coast, their colour and how strong they are
    ([(135, 56), (150, 42), (168, 24), (172, 20), (180, 30), (178, 50), (162, 58), (150, 57)], '1f5054', .45, 2.0),
    ([(250, 58), (262, 50), (283, 39), (293, 42), (287, 52), (282, 60), (283, 79), (255, 79), (247, 72), (258, 68), (245, 62)], '3f5c59', .75, 1.0),
    ([(347, 42), (355, 43), (359, 52), (353, 59)], '3f605e', .7, .8),
    ([(387, 52), (413, 47), (450, 42), (453, 40), (478, 47), (480, 42), (495, 42), (500, 53), (500, 60), (493, 67), (505, 79), (383, 79), (388, 70), (386, 60)], '39625e', .75, .8),
    ([(471, 10), (480, 7), (497, 14), (505, 9.5), (506, 17), (501, 20), (508, 29), (515, 35), (520, 44), (530, 51), (537, 57), (543, 70), (540, 74), (532, 69), (531, 60), (523, 52), (517, 44), (510, 35), (497, 27), (480, 19), (472, 17)], '2b5f60', .85, .8),
)
for n, (pts, c, k, soft) in enumerate(LAND):
    m = Mask(h0, h1); m.poly([(x + AT, y) for x, y in rough(pts, .24, 40 + n, 5)]); m.lay(c, k, soft * .8, by=grain)
for (x0, y0, x1, y1), w, k in (((152.5, 58, 172, 47), 1.5, .5), ((247, 14.5, 274, 8), 1.2, .45), ((453, 40.5, 480, 57.5), 1.6, .5), ((356, 58, 364, 60), 1.0, .5)):
    m = Mask(h0, h1); m.line([(x0 + AT, y0), (x1 + AT, y1)], w); m.lay('6f8f88', k, .45)


def dial(circle, side, first, fifth):
    """a dial's rim through the places measured, its marks 6.6 units apart pointing outwards, every fifth longer"""
    cx, cy, r = circle
    cx = UW - 640 + cx if side > 0 else cx
    at = lambda q, w: (cx + side * q * math.cos(math.radians(w)), cy - q * math.sin(math.radians(w)))
    thin, thick, rim = Mask(h0, h1), Mask(h0, h1), Mask(h0, h1)
    rim.line([at(r, w / 4) for w in range(4 * 20, 4 * 80)], .7)
    step = math.degrees(6.6 / r)
    for n in range(-14, 15):
        w = first + n * step
        big = (n - fifth) % 5 == 0
        (thick if big else thin).line([at(r + .3, w), at(r + (20 if big else 14), w)], 2.7 if big else 1.35)
    rim.lay('2f7476', .75, .2); thin.lay('4f726e', .8, .25); thick.lay('5b7972', .8, .3)


dial((244, 205.3, 236.5), -1, 42.4, 0)
dial((340.3, 251.1, 298.4), 1, 39.7, 0)
from PIL import ImageFont


def number(t, x, y, turn, size, strength):  # large and hardly to be seen
    f = ImageFont.truetype('C:/Windows/Fonts/bahnschrift.ttf', round(size * S * 2))
    i = Image.new('L', (round(size * S * 6),) * 2); ImageDraw.Draw(i).text((i.width / 2,) * 2, t, fill=255, font=f, anchor='mm')
    i = i.rotate(turn, Image.BICUBIC).resize((i.width // 2,) * 2, Image.LANCZOS); k = np.asarray(i, np.float32)[..., None] / 255 * strength
    X, Y = round(x * S - i.width / 2), round(y * S - i.height / 2)
    y0, y1, x0, x1 = max(a, Y), min(b, Y + i.height), max(0, X), min(PW, X + i.width)
    if y1 > y0 and x1 > x0: page[y0:y1, x0:x1] += k[y0 - Y:y1 - Y, x0 - X:x1 - X] * (hexa('1e4a4c') - page[y0:y1, x0:x1])


number('10', 30, 34, 50, 20, .5)
number('10', UW - 23, 22, -38, 20, .5)
number('50', UW - 40, 35, -38, 20, .5)
shade = (.25 + .75 * smooth(4, 17, gy)) * (.2 + .8 * smooth(4, 13, gx) * smooth(4, 13, UW - gx))
page[a:b] *= shade[..., None]

# ---- middle with its grid; a line every 9.2 and 9.6 units, counted from the middle, every fifth and fourth stronger
g0, g1 = 116, 404
a, b = round(g0 * S), round(g1 * S)
gx, gy = np.meshgrid(xx, yy[a:b])
cell = np.interp((gy - 125.3) / 19.16 % 1, [0, .3, .42, .46, .7, .95, 1], [1, .97, .62, .55, .45, 0, 1])  # each cell gets darker downwards
page[a:b] = np.array((5, 7.5, 9), np.float32) + cell[..., None] * np.array((7.5, 10, 11), np.float32)


def rule(v, step, every, off, w, strong):  # soft lines, every so many a little wider
    n = np.round((v - off) / step); d = np.abs(v - off - n * step)
    w = np.where(n % every == 0, strong, w)
    return np.exp(-(d / w) ** 2 * 1.2)


grid = np.maximum(rule(xx - CX, 9.2, 5, 1.9, .78, 1.1)[None, :], rule(yy[a:b], 9.58, 2, 125.4, .78, 1.1)[:, None])
page[a:b] += grid[..., None] * (np.array((18, 32.5, 36), np.float32) - page[a:b])
page[a:b] *= (.2 + .8 * smooth(4, 14, gx) * smooth(4, 14, UW - gx))[..., None]

# ---- the two bands; the lower one is the upper one upside down
def band(flip):
    y = lambda v: 519 - v if flip else v
    strip = (403, 440) if flip else (79, 116)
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
    m.poly([(80, y(86.8)), (UW - 80, y(86.8)), (UW - 94, y(108.9)), (94, y(108.9))]); m.lay('2f4447')
    m = Mask(*strip)
    m.poly([(83.2, y(89.2)), (UW - 83.2, y(89.2)), (UW - 94.6, y(106.4)), (94.6, y(106.4))]); m.lay('000000')
    m = Mask(*strip); q = [(84.9, y(90.1)), (UW - 84.9, y(90.1)), (UW - 94.6, y(105)), (94.6, y(105))]; m.poly(q); k = m.get(); m.lay('182526')
    X, Y = np.meshgrid(xx, yy[m.r0:m.r1]); u, w = (X - CX - 1.5) / 4, (Y - y(97.5)) / 4
    dark = lambda t: np.exp(-((t - np.round(t)) * 4 / .95) ** 2)  # narrow dark lines, soft
    page[m.r0:m.r1] += (k * (1 - np.maximum(dark(u), dark(w))))[..., None] * (hexa('3e5558' if flip else '37494c') - hexa('182526'))
    m = Mask(*strip)
    for l, w in ((81, 1.7), (114.9, 2.1)): m.line([(0, y(l)), (UW, y(l))], w)
    m.lay('33494c')
    m = Mask(*strip)
    for p in both([(0, 87.6), (68, 87.6), (81.2, 108), (0, 108)]): m.line(p, 1.8)
    m.lay('2f4447')
    if flip:                       # the money's own field
        for x in (CX - 71, CX + 52.5):
            for w, c in ((3.4, '000000'), (1.2, '3a5254')):
                m = Mask(*strip); m.line([(x, 413), (x, 430)], w); m.lay(c)
        m = Mask(*strip)
        m.poly([(CX - 59 + (6.8 if i % 2 == 0 else 2.72) * math.sin(i * math.pi / 5), 422 - (6.8 if i % 2 == 0 else 2.72) * math.cos(i * math.pi / 5)) for i in range(10)])
        m.lay('000000', .8, .8); m.lay('a9d8cc')
band(False); band(True)

# ---- foot
f0, f1 = 440, 476
a, b = round(f0 * S), round(f1 * S)
gx, gy = np.meshgrid(xx, yy[a:b])
fx = (gx - CX) * 640 / UW
page[a:b] = np.array((8.5, 16.5, 20.5), np.float32) + (np.exp(-((fx + 60) / 260) ** 2) * (.8 + .4 * cloud(gx.shape, 14, 9)))[..., None] * np.array((5, 9, 11), np.float32)
grain = .85 + .3 * cloud(gx.shape, 1.6, 7) * cloud(gx.shape, 9, 8) * 2
for n, (pts, c, k) in enumerate((([(95, 478), (94, 466), (98, 461), (108, 462), (117, 470), (133, 471), (142, 465), (141, 452), (145, 452), (148, 459), (147, 466), (160, 471), (160, 478)], '3a464b', .8),
                                 ([(152, 458), (160, 447), (167, 443), (183, 441.5), (205, 441.5), (210, 445), (213, 451), (203, 453), (197, 457), (188, 461), (185, 466), (190, 478), (160, 478), (157, 470)], '464d50', .85))):
    p = [(x + AT, y) for x, y in rough(pts, .22, 60 + n, 5)]
    m = Mask(f0, f1); m.poly(p); m.lay(c, k * .45, 1.6, by=grain); m.lay(c, k * .7, .5, by=grain)
m = Mask(f0, f1)
m.line([(CX + 178 * math.cos(math.radians(w / 2)), 281 + 178 * math.sin(math.radians(w / 2))) for w in range(361)], .75)
m.lay('3c4f55', .85, .2)
m = Mask(f0, f1)
for p in ([(81, 440), (100, 460), (121, 477)], [(152, 441), (161, 449)], [(484, 442), (466, 461), (446, 477)], [(555, 441), (545, 458), (532, 476)]): m.line([(x + AT, y) for x, y in p], .7)
m.lay('34474d', .7, .25)
rim, marks = Mask(f0, f1), Mask(f0, f1)
for side in (1, -1):
    X = lambda x: x if side > 0 else UW - x
    rim.line([(X(25.5), 442.5), (X(47), 479)], 2.2)
    for n in range(-1, 7):
        x, y = 26 + (n * 5.9 + 2) * .508, 443.5 + (n * 5.9 + 2) * .862
        big = n % 5 == 2
        q = 29 if big else 15
        marks.line([(X(x), y), (X(x - q * .88), y + q * .47)], 3 if big else 2.5)
rim.lay('28353a', .95, .3); marks.lay('2b383c', .95, .3)
page[a:b] *= ((.6 + .4 * smooth(f0, f0 + 5, gy)) * (.2 + .8 * smooth(4, 13, gx) * smooth(4, 13, UW - gx)))[..., None]

# ---- frame
R = Image.new('RGB', (PW, PH)); A = Image.new('L', (PW, PH)); d, t = ImageDraw.Draw(R), ImageDraw.Draw(A)
t.rectangle((0, 0, PW, PH), fill=255)
for inset, c in ((0, '4a585c'), (1, '12191b'), (2, '23302f'), (3, '2d3d40')):
    q = round(inset * S); d.rounded_rectangle((q, q, PW - 1 - q, PH - 1 - q), radius=round((5 - inset) * S), fill='#' + c)
q = round(4 * S); t.rounded_rectangle((q, q, PW - 1 - q, PH - 1 - q), radius=round(1.5 * S), fill=0)
k = np.asarray(A, np.float32)[..., None] / 255
page = page * (1 - k) + np.asarray(R, np.float32) * k

# ---- letters, stars, emblem, with a glow behind the emblem
X0, Y0, W, H = 110, 6, 402, 72
a = np.exp(-(((xx[None, :] - CX) / 24) ** 2 + ((yy[:, None] - 53) / 22) ** 2)) * (yy[:, None] > h0) * (yy[:, None] < h1)
page += a[..., None].astype(np.float32) * hexa('2f6664') * .62
im = Image.fromarray(np.clip(page + np.random.default_rng(47).normal(0, .6, page.shape), 0, 255).astype(np.uint8)).convert('RGBA')
for n in ('title', 'words', 'emblem'):
    i = Image.open(f'{IN}/{n}.png').convert('RGBA').resize((round(W * S), round(H * S)), Image.LANCZOS)
    im.alpha_composite(i, (round((CX - 320.6 + X0) * S), round(Y0 * S)))
im.convert('RGB').save(OUT)
print(OUT, im.size)
