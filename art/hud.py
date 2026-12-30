"""The display while playing, drawn new after the original's measurements, and the signs of the buttons:
python hud.py <glyphs.txt> [part ...]        writes art/hud/*.png, src/hud.inc and the lines of src/pics.rc
glyphs.txt: where each letter lies in the game's font ("glyph <font> <code> <texture> x0 y0 x1 y1", from our log); the letters
themselves are ours (art/letters). All places are dots of the original's pictures, ours have four for each."""
import math, os, sys
import cv2
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as nd

HERE = os.path.dirname(os.path.abspath(__file__))
OUT, GLYPHS, PARTS = HERE + '/hud', sys.argv[1], sys.argv[2:]
os.makedirs(OUT, exist_ok=True)
sys.argv = ['signs.py', OUT]
sys.path.insert(0, HERE)
import signs as S  # the drawing board: Sheet, stroke, round_, disc, ring

WHITE, DARK = (238, 240, 240), (0, 0, 0)


def shade(s, m, a, r=.8, dx=.5, dy=.6):  # a soft shadow of what is drawn next
    q = cv2.GaussianBlur(np.roll(m, (int(dy * S.N), int(dx * S.N)), (0, 1)), (0, 0), r * S.N)
    s.lay(q * a, DARK)


def band(s, y0, y1): return ((s.y >= y0) & (s.y < y1)).astype(np.float32)


# how the lines and the dark ground fade out to the side: the original's own values, a few dots apart
LINE_X = [(0, 1), (46, .98), (54, .94), (58, .86), (61, .79), (64, .69), (67, .565), (70, .43), (73, .30), (76, .18), (79, .09), (84, 0)]
BACK_X = [(0, .425), (12, .40), (57, .392), (63, .365), (66, .34), (68, .275), (71, .205), (74, .135), (77, .08), (80, .04), (84, 0)]
BOX_LINE = [(16, 0), (20, .02), (24, .067), (28, .165), (32, .33), (36, .53), (40, .71), (44, .85), (48, .92), (56, .97), (64, 1)]
BOX_BACK = [(16, 0), (20, .01), (24, .024), (28, .055), (32, .115), (36, .19), (40, .263), (44, .33), (48, .365), (56, .392), (64, .40)]
over = lambda s, t: np.interp(s.x, *zip(*t)).astype(np.float32)


def lines(s, fade, ys=(1, 45, 62)):
    m = sum(band(s, y, y + 1) for y in ys) * fade
    s.lay(cv2.GaussianBlur(np.roll(m, int(.7 * S.N), 0), (0, 0), .45 * S.N) * .55 * band(s, 1, 63), DARK)
    s.lay(m, WHITE)


def health():  # the frame; the coloured bars are put into it by the game
    s = S.Sheet(128, 64)
    s.lay(over(s, BACK_X) * band(s, 2, 62), DARK)
    lines(s, over(s, LINE_X))
    for x in (14, 39): s.lay(((s.x >= x) & (s.x < x + 8)) * band(s, 5, 43) * .72, (74, 75, 76))
    d = s.mask([S.disc(18, 54, 5)]).astype(np.float32)
    shade(s, d, .75); s.lay(d, WHITE)
    s.lay(s.mask([S.box(17, 50, 19, 58), S.box(14, 53, 22, 55)]).astype(np.float32), (218, 10, 10))
    b = s.mask([S.round_([(40.4, 48.1), (44.6, 48.1), (43.4, 55.3), (41.6, 55.3)], .35), S.disc(42.5, 57.8, 1.75)]).astype(np.float32)
    shade(s, b, .85); s.lay(b, WHITE)
    s.save('health')


def box():  # round the weapon: 128 dots that fade in, and 64 more, of which 52 are seen
    s = S.Sheet(128, 64); s.lay(over(s, BOX_BACK) * band(s, 2, 62), DARK); lines(s, over(s, BOX_LINE)); s.save('box-left')
    s = S.Sheet(64, 64); e = (s.x < 52).astype(np.float32); s.lay(.4 * e * band(s, 2, 62), DARK); lines(s, e); s.save('box-right')


def compass():  # goes round: 64 dots are half a circle, two spokes in them. The line is the last dot, the spokes stand on it
    s = S.Sheet(64, 64)
    far = lambda x: np.abs((s.x - x + 32) % 64 - 32)
    d = np.minimum(far(.5), far(32.5))
    high = np.where(far(.5) < far(32.5), 57, 58)  # the original's: one of the two is a dot shorter
    m = np.maximum(band(s, 62.8, 63.8), np.clip((.5 - d) * S.N + .5, 0, 1) * (s.y >= high) * (s.y < 63.4)).astype(np.float32)
    q = np.hstack([m, m, m]); q = cv2.GaussianBlur(np.roll(q, (int(.3 * S.N), int(.4 * S.N)), (0, 1)), (0, 0), .55 * S.N)[:, m.shape[1]:2 * m.shape[1]]
    s.lay(q * .7 * band(s, 54, 64), DARK); s.lay(m, WHITE); s.save('compass')


def marker():  # the arrow under it; the game has it in two pieces, 16x8 and 16x4
    s = S.Sheet(16, 12); m = s.mask([S.round_([(3.9, 2.8, .5), (6, 7.2, 2), (7.6, 11.8, .3), (.2, 11.8, .3), (1.8, 7.2, 2)])]).astype(np.float32)
    shade(s, m, .75, .7, .7, .2); s.lay(m, WHITE); s.save('marker')


FOCUS_X = [(0, 1), (88, 1), (94, .95), (100, .82), (106, .65), (112, .48), (118, .30), (124, .13), (130, .04), (137, 0)]


def focus():  # the two lines the chosen entry stands between; the lower one has a hook when there is more below
    for name, more in (('focus', 0), ('more', 1)):
        s = S.Sheet(160, 24); f = over(s, FOCUS_X); m = (band(s, 0, 1) + band(s, 16, 17)) * f
        if more:
            m = m * (1 - s.mask([[(54.6, 15), (60.4, 15), (60.4, 18), (54.6, 18)]]))
            m = np.maximum(m, s.mask(S.stroke([(54.2, 16.5), (57.5, 20.2), (60.8, 16.5)], 1.25)).astype(np.float32))
        s.lay(m, (255, 255, 255)); s.save(name)  # no shadow in the original either


def drop(x0, y0, r0, x1, y1, r1, n=24):  # a teardrop: a large and a small circle and what lies between them
    turn = math.atan2(y1 - y0, x1 - x0); half = math.acos((r0 - r1) / math.hypot(x1 - x0, y1 - y0))
    part = lambda x, y, r, a, b: [(x + r * math.cos(a + (b - a) * k / n), y + r * math.sin(a + (b - a) * k / n)) for k in range(n + 1)]
    return part(x0, y0, r0, turn + half, turn + 2 * math.pi - half) + part(x1, y1, r1, turn - half, turn + half)


def ringed():  # done / look here, beside the notes in the middle: traced from the game's own 32 x 32 dots (28 December)
    tick = [[(17.35, 9.05), (21.6, 9.05), (21.1, 11.1), (19.05, 11.3), (17, 21.9), (14.35, 21.9), (13.2, 18), (11.5, 18), (11.5, 16), (14.8, 16), (15.45, 18.9)]]
    bang = [drop(16.5, 10.95, 2.1, 16.45, 17.35, .72), S.disc(16.45, 20.95, 2.1)]
    for name, g in (('done', tick), ('look', bang)):
        s = S.Sheet(32, 32); m = s.mask([S.ring(16.5, 15.5, 10.42, 2.15, 0, 360, 120)] + g).astype(np.float32)
        shade(s, m, .85, .6, 1, 1); s.lay(m, WHITE); s.save(name)


def hands():
    s = S.Sheet(128, 64); at = lambda p: [(14 + x / 14, y / 14) for x, y in p]
    tips = at([(273, 52), (357, 64), (443, 94), (520, 142), (580, 213), (606, 300), (594, 386), (580, 470), (520, 545), (443, 604), (357, 634), (273, 620), (188, 604), (114, 545), (52, 470), (38, 386), (38, 300), (66, 213), (110, 142), (188, 86)])
    c = np.array(at([(318, 340)])[0]); star = []
    for i, t in enumerate(tips):
        n = tips[(i + 1) % 20]; v = np.array(t) + np.array(n) - 2 * c; out = np.array(t) - c; r = np.hypot(*out); out /= r; side = np.array((-out[1], out[0]))
        star += [tuple(c + out * a + side * w) for a, w in ((r - 4.6, -.75), (r, -.5), (r, .5), (r - 4.6, .75))] + [tuple(c + v / np.hypot(*v) * 13)]  # thin rays on a broad foot
    s.lay(s.mask([star]).astype(np.float32), (255, 252, 255))
    # measured on the original: the gaps between the fingers get wider downwards and lean in, for each finger ends in a curled tip.
    # A third number is how round that corner is
    whole = [(23.9, 25, 2.5), (25.3, 20.4, 2), (28, 18.1, 1.5), (33.8, 15.3, 1), (36.9, 13.6, 1.2), (39, 14.7, 1), (44.5, 14.7, 1.6), (46, 17, 1.2),
             (46, 24.6, .8), (47.6, 27.3, 1), (47.6, 31, 1.5), (45.8, 33.3, 1.4), (39.2, 33.3, 1.4), (37, 31.9, .6), (28.2, 31.9, 1.8), (24.7, 28.8, 2)]
    hand = [(25.9, 25.2, 2), (27.2, 21.6, 2), (29.4, 19.9, 1.5), (34.4, 17.9, 1), (36.9, 16.4, .9), (38.8, 17.3, 1), (43.7, 17.1, 1.2), (43.9, 25.9, .7),
            (41, 25.9, 1.2), (40.5, 23.2, 1.2), (41.2, 20.2, .45), (40.1, 19.8, .45), (39, 23, 1.2), (39, 26, 1.2), (38.3, 27.8, 1.1), (36.5, 27.8, 1.2),
            (35.4, 25, 1.2), (34.9, 21.8, .4), (34, 21.6, .4), (33.6, 24.8, 1.2), (34.2, 28.2, .8), (33.7, 29.9, .8), (32.2, 29.9, 1), (30.9, 27.3, 1.2),
            (30.6, 24.1, .35), (29.8, 24, .35), (29.5, 27, 1.2), (30.1, 29, .5), (29.6, 29.9, .5), (28.3, 29.9, 1), (26.7, 28, 1.5)]
    thumb = [(39.1, 29.8, .5), (40.7, 28.4, .7), (43.2, 28, .8), (45, 27.4, .7), (45.7, 29.4, .8), (45.1, 31.2, .8), (40.3, 31.2, .9)]
    for p, c in ((whole, (8, 10, 8)), (hand, (255, 252, 255)), (thumb, (255, 252, 255))): s.lay(s.mask([S.round_(p)]).astype(np.float32), c)
    s.save('fist')
    s = S.Sheet(128, 64)
    p = [(758, 250, 6), (758, 160, 30), (772, 104, 14), (800, 90, 14), (880, 101, 60), (960, 104, 60), (1080, 78, 60), (1155, 59, 40), (1226, 58, 22), (1229, 96, 22), (1188, 118, 30), (1138, 138, 8), (1215, 158, 50), (1325, 184, 40),
         (1374, 204, 24), (1368, 242, 20), (1300, 234, 50), (1172, 204, 3), (1172, 212, 3), (1282, 240, 50), (1386, 266, 22), (1400, 292, 18), (1374, 314, 18), (1290, 296, 50), (1170, 264, 3), (1168, 272, 3), (1300, 302, 50), (1350, 322, 20),
         (1344, 350, 18), (1275, 344, 50), (1146, 313, 3), (1146, 321, 3), (1200, 338, 40), (1290, 362, 20), (1287, 398, 18), (1230, 394, 40), (1120, 370, 80), (1000, 336, 80), (940, 314, 50), (885, 271, 50), (806, 255, 40)]
    s.lay(s.mask([S.round_([(8 + (x - 710) / 12, 2 + y / 12, r / 12) for x, y, r in p])]).astype(np.float32), (255, 252, 255)); s.save('hand')


# ---- the buttons: every shape in a field of 100 x 100
N, Q, CELL = 512, 2, 128
FONT = {'9F6': 502, '9F7': 503, '9F8': 504, '9F9': 505, '9FA': 506, '9FB': 507, '9FC': 508, '9FD': 509, '9FE': 510}
PALE = (208, 210, 210)
YY = np.linspace(1, -1, N)[:, None] * np.ones((1, N))
L, G = {}, {}


def letters():
    for k, v in FONT.items(): L[k] = np.asarray(Image.open(f'{HERE}/letters/{v}.png')).astype(np.float32) / 255
    for l in open(GLYPHS):
        p = l.split('glyph ')[1].split(); G[int(p[0]), bytes([int(p[1], 16)]).decode('cp1252', 'replace')] = (p[2], *map(int, p[3:7]))


def mask(fn):
    q = Image.new('L', (N * Q, N * Q)); fn(ImageDraw.Draw(q), N * Q / 100)
    return np.asarray(q.resize((N, N), Image.LANCZOS)).astype(np.float32) / 255


def disc(r, cx=50, cy=50): return mask(lambda d, s: d.ellipse(((cx - r) * s, (cy - r) * s, (cx + r) * s, (cy + r) * s), fill=255))


def poly(p, rad=5):
    m = mask(lambda d, s: d.polygon([(x * s, y * s) for x, y in p], fill=255)); r = rad * N / 100
    return np.clip(r - nd.distance_transform_edt(~(nd.distance_transform_edt(m > .5) > r)) + .5, 0, 1).astype(np.float32)


def rect(x0, y0, x1, y1, r): return mask(lambda d, s: d.rounded_rectangle((x0 * s, y0 * s, x1 * s, y1 * s), r * s, fill=255))


def strokes(ls, w):
    def f(d, s):
        for l in ls:
            d.line([(x * s, y * s) for x, y in l], fill=255, width=round(w * s), joint='curve')
            for x, y in (l[0], l[-1]): d.ellipse(((x - w / 2) * s, (y - w / 2) * s, (x + w / 2) * s, (y + w / 2) * s), fill=255)
    return mask(f)


def digit(ch, k=8):  # 1, 2 and 3 on the buttons, drawn anew: at that size the ends of the game's 3 run into its middle bar
    wide = {'1': 45, '2': 59, '3': 59}[ch] * k; im = Image.new('L', (wide, 100 * k)); d = ImageDraw.Draw(im)
    R = lambda x0, y0, x1, y1, r=0, f=255: d.rounded_rectangle((x0 * k, y0 * k, x1 * k - 1, y1 * k - 1), r * k, fill=f)
    pl = lambda p, f=255: d.polygon([(x * k, y * k) for x, y in p], fill=f)
    if ch == '1': pl([(23, 0), (45, 0), (45, 100), (18, 100), (18, 31), (0, 31), (0, 17), (10, 14), (18, 8)])
    if ch == '2':
        R(0, 0, 59, 60, 17); R(25, 15, 34, 70, 3, 0); d.rectangle((0, 34 * k, 34 * k, 100 * k), fill=0); d.rectangle((0, 44 * k, wide, 100 * k), fill=0)
        pl([(34, 43), (59, 43), (58, 51), (53, 58), (30, 74), (27, 79), (27, 83), (0, 83), (0, 76), (3, 67), (10, 60), (30, 48)]); R(0, 82, 59, 100)
    if ch == '3':
        R(0, 0, 59, 54, 17); R(0, 46, 59, 100, 17); pl([(59, 45), (54, 50), (59, 55), (62, 50)], 0)
        R(25, 15, 34, 43, 3, 0); R(25, 57, 34, 85, 3, 0); R(-9, 31, 27, 69, 0, 0); R(17, 43, 40, 57)
    return np.asarray(im.resize((round(wide * 1.2), 120 * k), Image.LANCZOS)).astype(np.float32) / 255


def word(t, h=43, cx=50, cy=50, wide=None):  # the game's lettering, h = height of the capitals
    qs = []
    for ch in t:
        if ch in '123': qs.append(digit(ch)); continue
        k, x0, y0, x1, y1 = G[1, ch]; q = L[k][y0 * 8:y1 * 8, x0 * 8:x1 * 8]
        r, c = np.flatnonzero((q > .4).any(1)), np.flatnonzero((q > .4).any(0)); qs.append(q[r[0]:r[-1] + 1, c[0]:c[-1] + 1])
    if any(c in '123' for c in t):  # all as high as the first
        qs = [np.asarray(Image.fromarray((q * 255).astype(np.uint8)).resize((round(q.shape[1] * 800 / q.shape[0]), 800), Image.LANCZOS)) / 255. for q in qs]
    high = max(q.shape[0] for q in qs); gap = round(high * .1); o = np.zeros((high, sum(q.shape[1] for q in qs) + gap * (len(qs) - 1)), np.float32); x = 0
    for q in qs: o[high - q.shape[0]:, x:x + q.shape[1]] = q; x += q.shape[1] + gap
    hh = h * N / 100; ww = hh * o.shape[1] / high
    if wide and ww > wide * N / 100: hh *= wide * N / 100 / ww; ww = wide * N / 100
    q = np.asarray(Image.fromarray((o * 255).astype(np.uint8)).resize((round(ww), round(hh)), Image.LANCZOS)) / 255.
    a = np.zeros((N, N), np.float32); y, x = round(cy * N / 100 - hh / 2), round(cx * N / 100 - ww / 2); a[y:y + q.shape[0], x:x + q.shape[1]] = q
    return a


class Tile:  # as the original's: grey, seen through, a dark edge, light along the upper side
    def __init__(s, shape, k=1):
        s.c, s.a = np.zeros((N, N, 3), np.float32), np.zeros((N, N), np.float32)
        d = nd.distance_transform_edt(shape > .5) / N * 100
        s.lay(shape, (12, 13, 14), .62); inn = np.clip((d - 4.2) * N / 100 + .5, 0, 1) * (shape > .5); s.a = s.a * (1 - inn)
        gy, gx = np.gradient(nd.gaussian_filter(np.sin(np.clip((d - 4.2) / 9, 0, 1) * np.pi / 2), 4)); l = np.clip((gy * .85 + gx * .5) * N / 100 * 7, -1, 1)
        s.lay(inn, np.clip(.50 + .04 * YY + np.where(l > 0, l * .26, l * .16), 0, 1)[..., None] * np.array((255, 257.5, 258.8)), .74); s.c = np.clip(s.c * k, 0, 1)

    def lay(s, m, c, k=1):
        k = np.clip(m * k, 0, 1); a = k + s.a * (1 - k); c = np.array(c, np.float32) / 255 * np.ones((N, N, 1))
        s.c = (c * k[..., None] + s.c * (s.a * (1 - k))[..., None]) / np.maximum(a, 1e-4)[..., None]; s.a = a

    def ink(s, m, c=PALE):
        s.lay(nd.gaussian_filter(nd.shift(m, (N / 130, N / 130)), N / 220), DARK, .95); s.lay(nd.gaussian_filter(nd.grey_dilation(m, 5), 1.2), DARK, .52)
        s.lay(m, tuple(min(255, v * 1.18 + 10) for v in c)); return s

    def cell(s):
        q = np.dstack([s.c * s.a[..., None], s.a]).astype(np.float32); q = cv2.resize(q, (CELL, CELL), interpolation=cv2.INTER_AREA)
        c = q[..., :3] / np.maximum(q[..., 3:], 1e-5); return np.clip(np.dstack([c, q[..., 3]]) * 255 + .5, 0, 255).astype(np.uint8)


def buttons():  # one sheet: a line for each make, in the order of BTN_NAME in buttons.h, then cross, menu, view; last the keyboard
    letters()
    T = lambda c: tuple(.62 * a + .38 * b for a, b in zip(c, PALE))  # a touch of colour
    GRN, RED, BLU, YEL, PNK, TEA, SKY = map(T, ((122, 200, 70), (232, 70, 58), (66, 140, 236), (246, 196, 52), (232, 132, 194), (72, 200, 158), (120, 166, 240)))
    f = disc(45); mir = lambda p: [(100 - x, y) for x, y in p]
    trig = [(20, 94), (12, 62), (14, 30), (26, 9), (46, 5), (80, 10), (88, 30), (90, 94)]; bump = [(6, 74), (10, 48), (26, 29), (48, 25), (94, 25), (94, 74)]; low = [(10, 92), (10, 34), (26, 9), (74, 9), (90, 34), (90, 92)]
    wd = rect(5, 24, 95, 76, 12); pad = np.maximum(rect(33, 5, 67, 95, 7), rect(5, 33, 95, 67, 7))
    arrow = lambda k: [tuple(np.array([[math.cos(k * math.pi / 2), -math.sin(k * math.pi / 2)], [math.sin(k * math.pi / 2), math.cos(k * math.pi / 2)]]) @ (np.array(p, float) - 50) + 50) for p in ((50, 14), (59, 26), (41, 26))]
    cross = (pad, np.maximum.reduce([poly(arrow(q), 1) for q in range(4)]), PALE)
    row = lambda x0, x1, ys, w: strokes([[(x0, y), (x1, y)] for y in ys], w)
    view = strokes([[(31, 32), (56, 32), (56, 42)], [(31, 32), (31, 55), (41, 55)], [(44, 45), (69, 45), (69, 68), (44, 68), (44, 45), (60, 45)]], 5.4)
    R, B, LT, LB = poly(mir(trig), 7), poly(mir(bump)), poly(trig, 7), poly(bump)
    P = PALE; w = word
    xbox = [(R, w('RT', 32, 48, 51), P), (B, w('RB', 27, 48, 51), P), (LT, w('LT', 32, 52, 51), P), (LB, w('LB', 27, 52, 51), P), (f, w('A'), GRN), (f, w('B'), RED), (f, w('X'), BLU), (f, w('Y'), YEL), (f, w('L', 30), P), (f, w('R', 30), P), cross, (f, row(33, 67, (37, 50, 63), 6), P), (f, view, P)]
    ps = [(poly(low, 9), w('R2', 32, 50, 54), P), (wd, w('R1', 28), P), (poly(low, 9), w('L2', 32, 50, 54), P), (wd, w('L1', 28), P), (f, strokes([[(32, 32), (68, 68)], [(68, 32), (32, 68)]], 7.4), SKY), (f, disc(22) - disc(14.8), RED),
          (f, strokes([[(32, 32), (68, 32), (68, 68), (32, 68), (32, 32), (60, 32)]], 7), PNK), (f, strokes([[(50, 25), (72, 65), (28, 65), (50, 25), (72, 65)]], 7), TEA), (f, w('L3', 30), P), (f, w('R3', 30), P), cross,
          (rect(5, 27, 95, 73, 22), row(35, 65, (40.5, 50, 59.5), 4.6), P), (rect(5, 27, 95, 73, 22), strokes([[(50, 37), (50, 59)], [(36, 41), (41, 60)], [(64, 41), (59, 60)]], 4.6), P)]
    sw = [(R, w('ZR', 32, 48, 51), P), (B, w('R', 29, 48, 51), P), (LT, w('ZL', 32, 52, 51), P), (LB, w('L', 29, 52, 51), P), (f, w('B'), P), (f, w('A'), P), (f, w('Y'), P), (f, w('X'), P), (f, w('L', 30), P), (f, w('R', 30), P), cross,
          (f, strokes([[(50, 30), (50, 70)], [(30, 50), (70, 50)]], 9.5), P), (f, strokes([[(30, 50), (70, 50)]], 9.5), P)]
    # keyboard: an empty key (the letters are written by the mod, whatever key was chosen), its left edge, middle and right edge
    # come out of the same picture; the mouse with left, right, middle, and the wheel
    mb = rect(20, 5, 80, 95, 29); ml = np.maximum(rect(48.4, 9, 51.6, 43, 0), rect(24, 42, 76, 45, 0)); none = np.zeros((N, N), np.float32)
    kb = [(rect(5, 5, 95, 95, 7), none, P)] + [(mb, np.maximum(ml, mb * rect(*q)), P) for q in ((24, 9, 47, 40, 8), (53, 9, 76, 40, 8), (45, 14, 55, 36, 5))]
    # the Steam Deck (owner, 30 December): dark keys, letters without colour, L1 and R1 flat, small keys for menu and view
    dt = [(10, 93), (8, 44), (20, 14), (44, 7), (84, 7), (92, 18), (92, 93)]; db = [(5, 72), (9, 44), (26, 32), (95, 28), (95, 72)]; small = rect(16, 24, 84, 76, 26)
    deck = [(poly(mir(dt), 8), w('R2', 32, 50, 53), P), (poly(mir(db), 7), w('R1', 27, 49, 52), P), (poly(dt, 8), w('L2', 32, 50, 53), P), (poly(db, 7), w('L1', 27, 51, 52), P), (f, w('A'), P), (f, w('B'), P), (f, w('X'), P), (f, w('Y'), P), (f, w('L3', 36), P), (f, w('R3', 36), P), cross,
            (small, row(35, 65, (41, 50, 59), 4.8), P), (small, strokes([[(33, 36), (54, 36), (54, 43)], [(33, 36), (33, 54), (42, 54)], [(45, 46), (67, 46), (67, 64), (45, 64), (45, 46), (60, 46)]], 4.6), P)]
    sheet = np.zeros((5 * CELL, 16 * CELL, 4), np.uint8)
    for y, line in enumerate((xbox, ps, sw, kb, deck)):
        for x, (shape, m, c) in enumerate(line): sheet[y * CELL:(y + 1) * CELL, x * CELL:(x + 1) * CELL] = Tile(shape, .42 if line is deck else 1).ink(m, c).cell()
    Image.fromarray(sheet, 'RGBA').save(f'{OUT}/buttons.png', optimize=True)


def items():  # one white sign for each kind of thing in the inventory, in the order of ITEMS (inv.h); weapons have their outlines
    r, d, p = rect, disc, poly
    ln = lambda w, *l: strokes(list(l), w)
    big = lambda *g: np.maximum.reduce(g)
    cut = lambda m, *g: np.clip(m - big(*g), 0, 1)
    turn = lambda pts, a, cx=50, cy=50: [((x - cx) * math.cos(a) - (y - cy) * math.sin(a) + cx, (x - cx) * math.sin(a) + (y - cy) * math.cos(a) + cy) for x, y in pts]
    bar = lambda x0, y0, x1, y1, a=math.pi / 4, k=1.5: p(turn([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], a), k)
    arc = lambda cx, cy, rx, ry, a0, a1, n=30: [(cx + rx * math.cos(t), cy + ry * math.sin(t)) for t in np.linspace(math.radians(a0), math.radians(a1), n)]
    half = ln(4.5, [(16, 30)] + arc(50, 44, 34, 34, 180, 0) + [(84, 30)])
    glass = lambda x: big(p([(x - 7, 18), (x + 7, 18), (x + 14, 74), (x - 14, 74)], 5), r(x - 16, 70, x + 16, 86, 6))
    out = [
        big(half, r(9, 10, 23, 42, 5), r(77, 10, 91, 42, 5)),  # fiber wire
        cut(big(bar(43, 24, 57, 66), bar(37, 21, 63, 26), bar(48, 6, 52, 24), bar(42, 3, 58, 7), bar(47, 64, 53, 74), bar(49, 72, 51, 97, k=.4)), bar(47.5, 34, 52.5, 37), bar(47.5, 43, 52.5, 46), bar(47.5, 52, 52.5, 55)),  # syringe
        big(p([(18, 74), (28, 52), (72, 52), (82, 74)], 4), r(12, 77, 88, 86, 3), r(44, 40, 56, 54, 2), d(5, 50, 34), ln(4, arc(50, 34, 14, 14, 215, 325)), ln(4, arc(50, 34, 24, 24, 215, 325))),  # mine
        cut(big(r(34, 26, 66, 94, 7), ln(4.5, [(60, 28), (60, 6)])), d(8, 50, 43), r(42, 60, 58, 64, 1), r(42, 69, 58, 73, 1), r(42, 78, 58, 82, 1)),  # detonator
        big(cut(d(38), d(30)), mask(lambda q, s: q.polygon([((50 + (21 if i % 2 == 0 else 8.6) * math.sin(i * math.pi / 5)) * s, (51 - (21 if i % 2 == 0 else 8.6) * math.cos(i * math.pi / 5)) * s) for i in range(10)], fill=255))),  # coin
        big(glass(30), glass(70), r(42, 30, 58, 52, 3)),  # binoculars
        cut(big(r(10, 34, 90, 84, 7), cut(r(34, 18, 66, 44, 6), r(41, 25, 59, 50, 2))), r(10, 55, 43, 58.5, 0), r(57, 55, 90, 58.5, 0), cut(r(43, 51, 57, 63, 2), r(46, 54, 54, 60, 1))),  # case
        cut(r(8, 24, 92, 76, 8), r(8, 34, 92, 44, 0), r(18, 58, 34, 66, 2), r(44, 58, 78, 61, 1), r(44, 65, 66, 68, 1)),  # keycard
        cut(big(d(19, 28, 50), r(44, 45, 92, 55, 2), r(72, 50, 78, 68, 1.5), r(84, 50, 90, 64, 1.5)), d(8.5, 24, 50)),  # key
        cut(p([(22, 8), (62, 8), (80, 26), (80, 92), (22, 92)], 3), r(32, 36, 70, 40, 1), r(32, 48, 70, 52, 1), r(32, 60, 70, 64, 1), r(32, 72, 56, 76, 1), ln(3, [(61, 10), (61, 27), (78, 27)])),  # note
        cut(r(10, 16, 90, 84, 4), cut(r(18, 24, 82, 76, 1), p([(18, 76), (40, 46), (54, 62), (64, 52), (82, 76)], .5), d(6.5, 64, 38))),  # photo
        cut(p([(43, 6), (57, 6), (57, 30), (68, 46), (68, 94), (32, 94), (32, 46), (43, 30)], 4), r(38, 58, 62, 80, 2)),  # bottle
        big(p(turn([(46, 4), (56, 20), (56, 60), (44, 60)], math.pi / 4), 1), bar(38, 60, 62, 65), bar(45, 66, 55, 96, k=3)),  # knife
        big(bar(46, 26, 54, 98, k=2), bar(30, 8, 70, 28, k=4)),  # hammer
        cut(big(p([(50, 8), (90, 27), (90, 73), (50, 92), (10, 73), (10, 27)], 3)), ln(3.6, [(12, 29), (50, 47), (88, 29)]), ln(3.6, [(50, 47), (50, 90)])),  # box
        cut(p([(26, 10), (38, 10), (50, 24), (62, 10), (74, 10), (78, 34), (88, 44), (86, 90), (14, 90), (12, 44), (22, 34)], 4), r(48.4, 24, 51.6, 90, 0), r(20, 60, 42, 63, 1), r(58, 60, 80, 63, 1)),  # vest
        big(ln(5, [(16, 86), (72, 30), (86, 34)]), ln(5, [(34, 92), (84, 56), (80, 46)]), bar(44, 72, 56, 98, k=4)),  # lock pick
        cut(big(r(8, 30, 92, 82, 7), p([(34, 32), (40, 18), (60, 18), (66, 32)], 2)), cut(d(19, 50, 56), d(12, 50, 56)), d(3.2, 80, 41)),  # camera
        cut(big(r(32, 18, 68, 94, 6), r(37, 4, 43, 22, 2)), r(39, 26, 61, 46, 2), *[r(39 + 8 * i, 54 + 9 * j, 45 + 8 * i, 60 + 9 * j, 1) for i in range(3) for j in range(4)]),  # radio
        big(cut(bar(34, 8, 66, 92, k=15), bar(34, 48, 66, 52, k=.5), bar(41, 58, 59, 82, k=8)),),  # pills
        cut(p([(8, 32), (30, 26), (50, 34), (70, 26), (92, 32), (86, 58), (66, 70), (50, 58), (34, 70), (14, 58)], 5), p([(22, 42), (36, 40), (42, 50), (30, 54)], 2), p([(78, 42), (64, 40), (58, 50), (70, 54)], 2)),  # mask
        cut(big(p([(20, 26), (72, 26), (67, 84), (25, 84)], 5), cut(d(17, 74, 50), d(9.5, 74, 50))), ln(3, [(27, 38), (65, 38)])),  # food and drink
        big(*[p([(x - 8, 40), (x - 6, 24), (x, 10), (x + 6, 24), (x + 8, 40), (x + 8, 80), (x - 8, 80)], 1.5) for x in (26, 50, 74)], *[r(x - 9, 84, x + 9, 91, 1.5) for x in (26, 50, 74)]),  # bullets
        cut(r(20, 20, 80, 80, 8), r(29, 29, 71, 71, 4)),  # anything else
        ln(9, [(26, 26), (74, 74)], [(74, 26), (26, 74)])]  # nothing
    sheet = np.zeros((2 * CELL, 16 * CELL, 4), np.uint8); sheet[..., :3] = 255
    for k, m in enumerate(out): sheet[k // 16 * CELL:(k // 16 + 1) * CELL, k % 16 * CELL:(k % 16 + 1) * CELL, 3] = np.clip(cv2.resize(m.astype(np.float32), (CELL, CELL), interpolation=cv2.INTER_AREA) * 255 + .5, 0, 255)
    Image.fromarray(sheet, 'RGBA').save(f'{OUT}/items.png', optimize=True)


def crosshair():  # cross and ring, white and red, with a thin dark edge (draft B of 28 December); 32 dots each
    s = S.Sheet(64, 64); soft = lambda d: np.clip(d * S.N + .5, 0, 1).astype(np.float32)

    def cross(cy, e=0):
        a = np.zeros(s.x.shape, np.float32)
        for u, v in ((s.x - 16, s.y - cy), (s.y - cy, s.x - 16)):
            r = abs(u); a = np.maximum(a, soft(np.minimum(1 + e - abs(v), np.minimum(r - (5 - e), 13.2 + e - r))) * np.clip((13.4 + e - r) / 5.5, 0, 1) ** .8)
        return np.maximum(a, soft(1 + e - np.maximum(abs(s.x - 16), abs(s.y - cy))))

    def ring(cy, e=0): return soft(1 + e - abs(np.hypot(s.x - 48, s.y - cy) - 10))
    for fn, cy, c in ((cross, 17, (255, 255, 255)), (ring, 17.4, (255, 255, 255)), (cross, 48, (236, 20, 28)), (ring, 48.4, (236, 20, 28))):
        s.lay(cv2.GaussianBlur(fn(cy, .45), (0, 0), .28 * S.N) * .6, DARK); s.lay(fn(cy), c)
    s.save('crosshair')


def pointer():  # the mouse pointer: the original's arrow, its dark edge and its shadow
    s = S.Sheet(128, 64); p = [(x + 1, y + 1.9) for x, y in ((0, 0), (0, 11), (2.55, 8.75), (5.6, 15.4), (7.75, 14.45), (4.75, 7.95), (8.2, 7.65))]
    d = s.dist(s.mask([p])); soft = lambda v: np.clip(v * S.N + .5, 0, 1).astype(np.float32); edge = soft(d + .95)
    s.lay(cv2.GaussianBlur(np.roll(edge, (int(1.5 * S.N), int(2.2 * S.N)), (0, 1)), (0, 0), 1.1 * S.N) * .5, DARK); s.lay(edge, (17, 18, 20)); s.lay(soft(d), (255, 255, 255))
    s.save('pointer')


# which of the game's pictures ours stand for: the sum as the mod works it out (brief.h, PictureSum), and the piece of ours
ID = {n: 401 + k for k, n in enumerate(('health', 'box-left', 'box-right', 'compass', 'marker', 'focus', 'more', 'done', 'look', 'fist', 'hand', 'buttons', 'items', 'crosshair', 'pointer', 'dial', 'title', 'gamelogo', 'mapsigns', 'mapframe', '', '', '', '', 'scope-word', 'scope-digits', 'news-words', 'mapplan')) if n}  # from 'dial' on: loading.h, art/gamelogo.py, art/mapsigns.py, art/scopeletters.py, art/newswords.py
GAME = [(0x9BB63758, 'health', 0, 0, 128, 64), (0xD821152F, 'box-left', 0, 0, 128, 64), (0xCCA165E5, 'box-right', 0, 0, 64, 64), (0x9B5CA802, 'compass', 0, 0, 64, 64), (0x8205CC1A, 'marker', 0, 0, 16, 8), (0xB988315D, 'marker', 0, 8, 16, 4),
        (0xA2351BB9, 'focus', 0, 0, 128, 16), (0xA2029DE0, 'focus', 0, 16, 128, 8), (0xE183C4B3, 'more', 0, 0, 128, 16), (0xCBF9A6D4, 'more', 0, 16, 128, 8), (0x7886301A, 'focus', 128, 0, 32, 16), (0x493B65B3, 'focus', 128, 16, 32, 8),
        (0xF3134130, 'more', 128, 16, 32, 8), (0x0C7345D8, 'done', 0, 0, 32, 32), (0x9B9FDA64, 'look', 0, 0, 32, 32), (0xCC208B70, 'fist', 0, 0, 128, 64), (0x1A481B25, 'hand', 0, 0, 128, 64), (0x33046193, 'crosshair', 0, 0, 64, 64), (0xB066A5B7, 'pointer', 0, 0, 128, 64), (0x26F1C0BF, 'scope-word', 0, 0, 256, 64), (0xDE881DF8, 'scope-digits', 0, 0, 256, 32), (0xFCC00CB6, 'mapplan', 0, 0, 256, 128), (0x7DB734A7, 'mapplan', 0, 128, 128, 64),
        (0, 'mapplan', 20, 148, 8, 8)]  # the last: the ground between the lines, for the small map in the corner


def table():
    src = os.path.dirname(HERE) + '/src'
    rows = [f'    {{ 0x{s:08X}, {ID[n]}, {x}, {y}, {w}, {h}, {1 if n == "compass" else 2 if (n, h) == ("mapplan", 64) else 0} }},  // {n}' for s, n, x, y, w, h in GAME]
    open(src + '/hud.inc', 'w', newline='\n').write('// written by art/hud.py\n' + '\n'.join(rows) + '\n')
    s = open(src + '/pics.rc', newline='').read(); a, b = '// the display while playing', '// the small pictures'
    if a in s: s = s[:s.index(a)] + s[s.index(b):]
    new = a + ' (art/hud.py)\n' + '\n'.join(f'{i} RCDATA "../art/hud/{n}.png"' for n, i in ID.items()) + '\n'
    open(src + '/pics.rc', 'w', newline='\n').write(s.replace(b, new + b, 1))


if __name__ == '__main__':
    for fn in (health, box, compass, marker, focus, ringed, hands, buttons, items, crosshair, pointer, table):
        if not PARTS or fn.__name__ in PARTS: fn()
