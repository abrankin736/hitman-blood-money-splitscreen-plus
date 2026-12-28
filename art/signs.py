"""The small pictures of the pages for weapons, drawn new from shapes after the original's (all places are its dots):
python signs.py <folder for the pictures> [dots per unit]
The upgrades' signs in three colours, the small signs, the three white ones and the name Kruger & Schmidt in its four metals."""
import math, os, sys
import cv2
import numpy as np

OUT, Z = sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 4
F = 4  # finer while drawing
N = Z * F
os.makedirs(OUT, exist_ok=True)


def round_(pts, rad=0.0, n=7):
    """a polygon with round corners; a point may bring its own radius"""
    out = []
    for i, q in enumerate(pts):
        p, r, c = np.array(pts[i - 1][:2], float), np.array(pts[(i + 1) % len(pts)][:2], float), np.array(q[:2], float)
        k = q[2] if len(q) > 2 else rad
        u, v = p - c, r - c
        k = min(k, np.hypot(*u) * .5, np.hypot(*v) * .5)
        if k <= 0:
            out.append(tuple(c))
            continue
        a, b = c + u / np.hypot(*u) * k, c + v / np.hypot(*v) * k
        out += [tuple((1 - t) ** 2 * a + 2 * (1 - t) * t * c + t * t * b) for t in np.linspace(0, 1, n)]
    return out


class Sheet:
    def __init__(s, w, h):
        s.w, s.h = w, h
        s.c = np.zeros((h * N, w * N, 3), np.float32)
        s.a = np.zeros((h * N, w * N), np.float32)
        s.x, s.y = np.meshgrid((np.arange(w * N, dtype=np.float32) + .5) / N, (np.arange(h * N, dtype=np.float32) + .5) / N)

    def mask(s, adds, cuts=()):
        m = np.zeros((s.h * N, s.w * N), np.uint8)
        for v, group in ((1, adds), (0, cuts)):
            for p in group:
                cv2.fillPoly(m, [np.round((np.array(p) * N - .5) * 16).astype(np.int32)], v, shift=4)
        return m

    def dist(s, m):  # in units, positive inside
        return ((cv2.distanceTransform(m, cv2.DIST_L2, 5) - cv2.distanceTransform(1 - m, cv2.DIST_L2, 5)) / N).astype(np.float32)

    def lay(s, k, colour):  # k: how much of it, 0 to 1
        k = np.clip(k, 0, 1).astype(np.float32)
        a = k + s.a * (1 - k)
        c = colour if isinstance(colour, np.ndarray) and colour.ndim == 3 else np.array(colour, np.float32)[None, None]
        s.c = (c * k[..., None] + s.c * (s.a * (1 - k))[..., None]) / np.maximum(a, 1e-6)[..., None]
        s.a = a

    def save(s, name, x0=0, x1=None):
        q = np.dstack([s.c * s.a[..., None], s.a])[:, x0 * N:(x1 or s.w) * N]
        q = cv2.resize(q, (q.shape[1] // F, q.shape[0] // F), interpolation=cv2.INTER_AREA)
        c = q[..., :3] / np.maximum(q[..., 3:], 1e-6)
        # the colour goes on under what cannot be seen, so nothing dark creeps in when it is made smaller
        seen = (q[..., 3] > .02).astype(np.float32)
        soft = cv2.GaussianBlur(np.dstack([c * seen[..., None], seen]), (0, 0), Z)
        c = np.where(seen[..., None] > 0, c, soft[..., :3] / np.maximum(soft[..., 3:], 1e-4))
        cv2.imwrite(f'{OUT}/{name}.png', np.clip(np.dstack([c[..., ::-1], q[..., 3] * 255]) + .5, 0, 255).astype(np.uint8), [cv2.IMWRITE_PNG_COMPRESSION, 9])


def stroke(pts, w0, w1=None):
    """a line that may get thinner, as discs and trapezia"""
    w1 = w0 if w1 is None else w1
    q = [np.array(p, float) for p in pts]
    L = np.cumsum([0] + [np.hypot(*(b - a)) for a, b in zip(q, q[1:])]); out = []
    for i, p in enumerate(q):
        w = w0 + (w1 - w0) * L[i] / L[-1]
        out.append(disc(p[0], p[1], w / 2))
        if i:
            o, v = q[i - 1], w0 + (w1 - w0) * L[i - 1] / L[-1]
            d = (p - o) / max(np.hypot(*(p - o)), 1e-9); n = np.array((-d[1], d[0]))
            out.append([tuple(o + n * v / 2), tuple(p + n * w / 2), tuple(p - n * w / 2), tuple(o - n * v / 2)])
    return out


def curve(pts, n=10):  # through all points, smooth
    p = [np.array(v, float) for v in [pts[0]] + list(pts) + [pts[-1]]]; out = []
    for i in range(1, len(p) - 2):
        for t in np.arange(n) / n:
            out.append(tuple(.5 * (2 * p[i] + (p[i + 1] - p[i - 1]) * t + (2 * p[i - 1] - 5 * p[i] + 4 * p[i + 1] - p[i + 2]) * t * t + (3 * p[i] - p[i - 1] - 3 * p[i + 1] + p[i + 2]) * t ** 3)))
    return out + [tuple(p[-1])]


def disc(x, y, r, ry=None, n=48):
    return [(x + r * math.cos(i * math.tau / n), y + (ry or r) * math.sin(i * math.tau / n)) for i in range(n)]


def ring(x, y, r, w, a0, a1, n=24):  # part of a ring, degrees
    t = np.radians(np.linspace(a0, a1, n))
    return [(x + (r + w / 2) * math.cos(v), y + (r + w / 2) * math.sin(v)) for v in t] + [(x + (r - w / 2) * math.cos(v), y + (r - w / 2) * math.sin(v)) for v in t[::-1]]


CX, CY = 53.4, 37.7
box = lambda x0, y0, x1, y1, r=0: round_([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], r)


def careful(): return [round_([(50.2, 27.6, 3), (50.5, 24, 3), (54.1, 22.8, 3), (57.7, 24, 3), (58, 27.6, 3), (56.4, 34, 3), (54.7, 43, .6), (53.5, 43, .6), (51.8, 34, 3)]), disc(54.1, 48.5, 3.7)], []


def key(): return [disc(53.8, 30.4, 7, 6.5), round_([(48.8, 34), (59, 34), (56.9, 37.2), (56.9, 43, .4), (56, 44.4, .3), (57.1, 45.8, .4), (56, 47.1, .3), (57.1, 48.6, .4), (56.1, 50, .3), (56.8, 50.9, .4), (55.6, 53, .6), (54, 54.2, .8), (52.9, 53, .5), (52.9, 43.8, .3), (51.2, 43, .3), (51.2, 37.2)])], [disc(53.9, 28, 2)]


def taper(p, widths):  # a stroke whose width changes along the way: widths at even steps
    p = np.array(p, float); w = np.interp(np.linspace(0, 1, len(p)), np.linspace(0, 1, len(widths)), widths) / 2
    d = np.gradient(p, axis=0); d /= np.hypot(*d.T)[:, None] + 1e-9; side = np.stack([-d[:, 1], d[:, 0]], 1) * w[:, None]
    quads = [[tuple(p[k] - side[k]), tuple(p[k + 1] - side[k + 1]), tuple(p[k + 1] + side[k + 1]), tuple(p[k] + side[k])] for k in range(len(p) - 1)]
    return quads + [disc(x, y, r) for (x, y), r in zip(p, w)]


def snake():  # the sword of Paracelsus: pommel, grip and blade, a snake winds down it; its places are traced from the game's own
    sword = [round_([(52.7, 22.4, .9), (53.4, 21.3, .7), (55, 21.3, .7), (55.7, 22.4, .9), (55.5, 23.6, .5), (55, 24.4, .3), (55, 29), (55.2, 30), (55.05, 46), (54.2, 57.4, .1), (53.4, 46), (53.3, 30), (53.45, 29), (53.4, 24.4, .3), (52.9, 23.6, .5)])]
    body = curve([(47.4, 29.2), (50, 29.3), (53.5, 29), (57.6, 28.7), (60.8, 29.5), (61.8, 31.4), (60.4, 33.4), (56.6, 34.6), (51.5, 35.1), (48.2, 36.1), (47.3, 37.6), (48.6, 39.2), (52.2, 39.9), (56.4, 40.3), (58.9, 41.4), (58.9, 43), (56.6, 44), (52.8, 44.3), (50.5, 45.1), (50.3, 46.5), (52.4, 47.4), (55, 47.9), (55.9, 49), (54.9, 50.1), (52.9, 50.8), (52.5, 51.9), (53.7, 52.9), (54.5, 54), (54, 55.6)])
    head = round_([(42.7, 29.4, .5), (44.2, 28, 1), (46.4, 27, 1.2), (48.4, 27.4, .8), (49.6, 28.1), (49.6, 30.6), (48.2, 31.2, .7), (45.8, 31, 1), (43.2, 30.4, .5)])
    return sword + taper(body, [2.4, 2.6, 2.9, 3.0, 3.1, 3.0, 2.9, 2.8, 2.7, 2.6, 2.1, .5]) + [head], []


def phones():
    p = [ring(53.5, 34.6, 7.55, 2.1, 180, 360)]
    for m in (1, -1):
        x = lambda v: 53.5 + m * v
        p += [[(x(6.5), 34), (x(8.6), 34), (x(8.6), 45.3), (x(6.5), 45.3)], round_([(x(6.4), 37.6, .6), (x(9.4), 37.6, .8), (x(9.8), 38.4, .8), (x(12.3), 39.6, 2), (x(12.5), 43.5, 2.4), (x(10.3), 45.6, 1.4), (x(6.4), 45.6, .5)])]
    return p, []


def target():
    p = [ring(CX, CY, 10.4, 2.3, a + 12, a + 78) for a in (0, 90, 180, 270)] + [box(CX - 7.6, CY - 1.35, CX + 7.6, CY + 1.35, 1.3), box(CX - 1.35, CY - 7.6, CX + 1.35, CY + 7.6, 1.3)]
    return p + [disc(CX + a, CY + b, 1.75) for a, b in ((14.1, 0), (-14.1, 0), (0, 14.1), (0, -14.1))], []


def bullet(): return [round_([(53.6, 20.4, .5), (54.8, 24, 3), (55.4, 28.4, 3), (55.5, 31.6), (56.1, 33.6), (56.1, 50.6), (56.4, 51.4), (56.4, 52.7, .5), (50.8, 52.7, .5), (50.8, 51.4), (51.1, 50.6), (51.1, 33.6), (51.7, 31.6), (51.8, 28.4, 3), (52.4, 24, 3)])], []


def blast():  # the sign for explosives: dark rays, rough lumps and a ball burst open at the top; its places are traced from the game's own
    rays = [[(51.2, 14), (55, 14), (55, 21), (54.3, 30), (53.5, 43), (53.1, 43), (52.3, 30)], [(58.3, 19), (60.9, 21), (59, 30), (56.9, 38.6), (56.4, 38.6), (57.4, 30)],
            [(64.2, 25.5), (66.4, 27.5), (61.4, 35.5), (58.3, 40), (57.8, 39.6), (60.6, 33.5)], [(67.7, 30), (69.3, 31.2), (64.6, 35.8), (64.2, 35.4)],
            [(69.9, 31.7), (71.6, 33.1), (64.6, 39.4), (57.6, 45.5), (56.9, 44.7), (63.6, 38)], [(74.6, 36.4), (72.3, 42.6), (68.6, 42.5), (64, 44.1), (58, 47.6), (57.5, 46.8), (64.3, 42), (67.6, 40.7)],
            [(70, 43.8), (66.4, 48.6), (63.8, 47.8), (57.6, 50), (57.2, 49.1), (62.8, 46.6)], [(49.2, 18), (43, 24.6), (47.7, 26.4), (49.3, 31.4), (50.8, 37.6), (51.3, 37.4), (50.3, 29.4)],
            [(45.6, 26.6), (43.4, 28.8), (44.8, 30.6), (44.3, 33.6), (46.6, 36.2), (51, 43.2), (51.7, 42.9), (48.6, 36), (46.4, 30.4)],
            [(40.6, 27.8), (36, 31.6), (39.6, 34.4), (42.4, 37.4), (49.3, 45.4), (49.9, 44.8), (43.8, 36.8), (39.4, 31.4)],
            [(32.4, 37), (33.4, 40.6), (40.8, 43), (49.2, 46.5), (49.6, 45.8), (41.2, 41.6), (36.6, 38.8)], [(35.4, 42), (40.4, 48.4), (43, 47.2), (50.2, 48.7), (50.8, 47.6), (42.2, 45)],
            [(49, 15), (49.2, 21), (48.2, 26.5), (46, 27.9), (44.6, 29.6), (43.2, 29.5), (42.1, 31), (40.6, 29.5), (39.1, 30.2), (38.1, 32.3), (36, 34), (31, 38), (30, 34)]]
    rough = lambda x, y, a, b, turned, seed: [(x + a * r * math.cos(t) * math.cos(turned) - b * r * math.sin(t) * math.sin(turned), y + a * r * math.cos(t) * math.sin(turned) + b * r * math.sin(t) * math.cos(turned))
                                             for t, r in zip(np.arange(11) * 2 * math.pi / 11, 1 + .2 * np.sin(np.arange(11) * 2.4 + seed) + .08 * np.cos(np.arange(11) * 5.1 + seed))]
    lumps = [rough(39.3, 35.8, 2.5, 2.9, .3, 1), rough(45, 33.9, 1.3, 1.6, .5, 2), rough(48, 38.9, 1.5, 1.2, .9, 4), rough(55.7, 22, 1.25, .95, .2, 5), rough(44, 40.4, 1.5, 1.1, .8, 3), rough(52.8, 43.9, .95, .85, 0, 6), rough(56, 42, 1.4, .8, -.9, 2),
             rough(66.6, 41.3, 1.1, .9, -.4, 1), rough(65, 42.6, 1.1, .7, -.5, 5), rough(55.4, 48.1, .95, 1.1, .2, 3), rough(51.4, 48, 1.1, .8, .4, 4), rough(47.6, 46.2, 1.3, .7, .4, 1)]
    notch = [(51.9, 46.6), (52.7, 48.1), (53, 47.8), (53.5, 49.6), (54.1, 48.6), (54.4, 49.4), (55.4, 50.6), (56.2, 50), (57.4, 49.4), (58, 47), (55, 46.4)]
    return rays, lumps, disc(53.4, 51.7, 4.35), notch


def blasted(s, fit):
    rays, lumps, ball, notch = blast()
    sparks = [[(x - .6, y), (x, y - .6), (x + .6, y), (x, y + .6)] for x, y in ((46.8, 23.2), (45, 25.2))]
    return np.maximum(s.mask(fit([ball]), fit([notch])), s.mask(fit(rays + lumps), fit(sparks))).astype(np.float32)


# ---- signs of our own, for upgrades the original does not have; places are counted from the middle of the sign
at = lambda *g: [[(x + CX, y + CY) for x, y in p] for p in g]
line = lambda pts, w, w1=None: stroke(pts, w, w1)
shell = lambda x, y, w, h: round_([(x, y - h / 2, w * .5), (x + w * .42, y - h * .2, w), (x + w / 2, y - h * .02, w * .3), (x + w / 2, y + h / 2, .5), (x - w / 2, y + h / 2, .5), (x - w / 2, y - h * .02, w * .3), (x - w * .42, y - h * .2, w)])
turn = lambda g, a, k=1.0, x=0, y=0: [[(x + k * (px * math.cos(math.radians(a)) - py * math.sin(math.radians(a))), y + k * (px * math.sin(math.radians(a)) + py * math.cos(math.radians(a)))) for px, py in p] for p in g]


def spring(): return at(*line([(-4.6, -9)] + [(4.6 if i % 2 else -4.6, -7.2 + 2.9 * i) for i in range(6)] + [(4.6, 9)], 1.9), *line([(-5.8, -10.2), (5.8, -10.2)], 2), *line([(-5.8, 10.4), (5.8, 10.4)], 2)), []


def barrel():
    return at(disc(0, 0, 10.4), *[], ), at(disc(0, 0, 6.6)) + []


def barrel_over(): return at(*[q for i in range(6) for q in turn([round_([(5, -1), (7.4, -1.9), (7.4, 1.9), (5, 1)], .5)], i * 60 + 15)], disc(0, 0, 1.7))


def choke(): return at(round_([(-6.6, 11.5, 1), (-6.6, 3, 2), (-3, -3, 1.4), (3, -3, 1.4), (6.6, 3, 2), (6.6, 11.5, 1)]), disc(0, -12, 1.6), disc(-2.8, -7.4, 1.6), disc(2.8, -7.4, 1.6)), at(round_([(-4, 12), (-4, 3.8, 1), (-1, -1.4, .5), (1, -1.4, .5), (4, 3.8, 1), (4, 12)]))


def hollow(): return at(round_([(-7.6, -7, .8), (-6.6, -9.4, 1), (-2, -7.4, 1.5), (0, -2.4, 1.2), (2, -7.4, 1.5), (6.6, -9.4, 1), (7.6, -7, .8), (4.2, -.6, 3), (4.2, 10.6, .8), (-4.2, 10.6, .8), (-4.2, -.6, 3)])), at(box(-4.6, 6.2, 4.6, 7.5))


def heavy():
    a = turn([shell(0, 0, 7.4, 14)], 180, 1, 0, -4.4)
    return at(*a, *line([(-9, 7.4), (-3.2, 5.6)], 1.8), *line([(9, 7.4), (3.2, 5.6)], 1.8), *line([(-5.4, 12), (-1.8, 7.8)], 1.8), *line([(5.4, 12), (1.8, 7.8)], 1.8)), []


def night(): return at(disc(0, 0, 11.2)) + at(), at(disc(0, 0, 8.8))


def night_over(): return at([p for p in disc(-.8, 0, 6.4)]), at(disc(2.6, -1.6, 5.5)), at(star_(4, -2.6, 2.1))


def star_(x, y, r, n=5, k=.42): return [(x + (r if i % 2 == 0 else r * k) * math.sin(i * math.pi / n), y - (r if i % 2 == 0 else r * k) * math.cos(i * math.pi / n)) for i in range(2 * n)]


def marking(): return at(disc(0, -4, 7.2), round_([(-6.5, -1), (6.5, -1), (1, 11.6, 1.2), (-1, 11.6, 1.2)])), at(disc(0, -4, 3))


def dart():
    g = [round_([(-2.1, -4), (2.1, -4), (2.1, 5), (.9, 6.6), (-.9, 6.6), (-2.1, 5)], .7), box(-.55, 6, .55, 13), round_([(-1.3, -4), (-5, -8), (-5, -13, 1), (-1.4, -10.4, .6), (0, -13.6, .5), (1.4, -10.4, .6), (5, -13, 1), (5, -8), (1.3, -4)], .6)]
    return at(*turn(g, 40, .95, -1.6, 1.4)), []


def quiet():
    return at(shell(0, 0, 5.4, 18), ring(0, 0, 8.4, 1.9, -42, 42), ring(0, 0, 8.4, 1.9, 138, 222), ring(0, 0, 12.4, 1.7, -24, 24), ring(0, 0, 12.4, 1.7, 156, 204)), []


def stock():
    return at(round_([(-12, 1, 1.4), (-9.4, -1.6, 1.4), (3.4, -1.6, .8), (3.4, 2.2, .8), (-6, 2.2, 1), (-7.4, 7.4, 1.6), (-12, 7.4, 1.6)]), disc(6.2, .3, 3), ring(-1, -1, 9.6, 1.9, 215, 318), round_([(3.4, -8.4), (9.4, -9.6), (7.4, -3.6)], .5)), at(disc(6.2, .3, 1.2))


def cannon(): return at(disc(-1.4, 3, 8), box(1, -7.6, 6, -3.4, .8)[:], *line(curve([(3.6, -7), (5, -10.6), (8.6, -9.6)]), 1.5), star_(9.4, -8.2, 2.9, 6)), at(ring(-1.4, 3, 5, 1.5, 190, 260))


def gold():
    g = [[((x - 36.5) * .4, (y - 23.5) * .4) for x, y in p] for p in ([round_(q, .45) for q in GUNS['pistol'][0]])]; h = [[((x - 36.5) * .4, (y - 23.5) * .4) for x, y in p] for p in GUNS['pistol'][1]]
    return at(*[[(x * 1.12, y * 1.12 + 1.6) for x, y in p] for p in g], star_(8, 6.4, 3.4, 4, .28), star_(-6.4, -9.2, 2.4, 4, .28)), at(*[[(x * 1.12, y * 1.12 + 1.6) for x, y in p] for p in h])


def endless():
    t = np.linspace(0, math.tau, 80); return at(*stroke([(12 * math.cos(v) / (1 + math.sin(v) ** 2), 15.5 * math.sin(v) * math.cos(v) / (1 + math.sin(v) ** 2)) for v in t], 2.9)), []


def bolt(): return at(round_([(2.8, -13, .8), (-6.4, 1.6, .8), (-.6, 1.6, .5), (-2.8, 13, .8), (6.4, -2.6, .8), (.8, -2.6, .5)])), []


def skull(): return at(round_([(-8.2, -3, 6), (-7.4, -11.4, 6), (7.4, -11.4, 6), (8.2, -3, 6), (6.6, 3.4, 2.4), (4.8, 5, 1), (4.8, 10.6, 1.4), (-4.8, 10.6, 1.4), (-4.8, 5, 1), (-6.6, 3.4, 2.4)])), at(disc(-3.5, -2.2, 2.5, 2.9), disc(3.5, -2.2, 2.5, 2.9), round_([(0, 1.6), (1.5, 4.6), (-1.5, 4.6)], .4), box(-2.2, 7.2, -1.3, 11), box(1.3, 7.2, 2.2, 11))


def swap():
    a = [round_([(-9.6, -6.6), (3, -6.6), (3, -10.4, .6), (10.4, -4.8, .8), (3, .6, .6), (3, -3.2), (-9.6, -3.2)], .5)]
    return at(*a, *turn(a, 180)), []


def hanger(): return at(*line(curve([(-2.6, -8), (-1, -10.6), (2, -10), (2.2, -7), (0, -5), (0, -2.6)]), 1.8), *line([(0, -2.8), (-11.4, 5.4)], 2.2), *line([(0, -2.8), (11.4, 5.4)], 2.2), *line([(-11.4, 5.6), (11.4, 5.6)], 2.2)), []


def burst(): return at(star_(0, 0, 13, 10, .62)), at(shell(0, .3, 5, 11.5))


def duck():
    return at(round_([(-11.6, -1.4, .8), (-8, .8, 2), (0, 1, 2), (1, -2, 1.5), (9.4, 1, 3), (8.4, 8, 4), (3, 9.6, 3), (-4.6, 9.6, 4), (-10.4, 5.4, 4)]), disc(4.2, -4.8, 5), round_([(8, -6.4), (13, -4.6, .8), (12.6, -2.8, .8), (8, -2.6)], .4)), at(disc(5.6, -6, 1.05), ring(-1.6, 3.4, 3.8, 1.1, 20, 160))


def hidden():
    e = lambda a, b: curve([(-a, 0), (-a * .55, -b * .72), (0, -b), (a * .55, -b * .72), (a, 0)]) + curve([(a, 0), (a * .55, b * .72), (0, b), (-a * .55, b * .72), (-a, 0)])
    return at(e(12.4, 7.6)), at(e(9.4, 5.2)) 


def vest():
    return at(round_([(-6.9, -9.8, .8), (-3.4, -9.8, .6), (-2.6, -6, 2), (2.6, -6, 2), (3.4, -9.8, .6), (6.9, -9.8, .8), (6.6, -5, 2), (8.6, -1.6, 1.5), (8.6, 8.8, 1.2), (-8.6, 8.8, 1.2), (-8.6, -1.6, 1.5), (-6.6, -5, 2)])), at(box(-.55, -7, .55, 9), box(-6.6, .6, -2.2, 1.7), box(2.2, .6, 6.6, 1.7), box(-6.6, 4.4, -2.2, 5.5), box(2.2, 4.4, 6.6, 5.5))


def mine():
    dome = [(8 * math.cos(v), 4.6 - 7.6 * math.sin(v)) for v in np.linspace(0, math.pi, 40)]
    return at(dome, box(-10.4, 5.8, 10.4, 8.6, 1), disc(0, -5.6, 1.9), ring(0, -5.6, 4.7, 1.5, 215, 325), ring(0, -5.6, 7.9, 1.5, 225, 315)), at(ring(0, 4.6, 5.1, 1.2, 195, 250))


def coin(): return at(disc(0, 0, 11)), at(ring(0, 0, 8.7, 1.2, 0, 360, 80), star_(0, .3, 5.6))


def syringe():
    g = [box(-2.7, -4.6, 2.7, 5.6, .7), box(-.75, -10, .75, -4.6), box(-3, -11.4, 3, -9.8, .5), box(-4.4, -6, 4.4, -4.4, .5), box(-1.2, 5, 1.2, 7.4, .3), box(-.5, 7, .5, 13.4)]
    return at(*turn(g, 40, 1, -.6, .4)), at(*turn([box(-1.4, -3, 1.4, .4, .3)], 40, 1, -.6, .4))


def shoe():
    return at(round_([(-9.6, -6.4, .8), (-3.2, -6.4, .8), (-2.2, -3, 2), (3.4, -.6, 3), (9.6, 1.4, 2.4), (10.2, 4.6, .6), (-9.6, 4.6, .6)]), round_([(-9.8, 5.7, .4), (10.6, 5.7, .4), (9.8, 8, .9), (-2.4, 8, .5), (-3.4, 7.2, .3), (-4.2, 8.8, .5), (-9.8, 8.8, .6)])), at(*line([(-1.4, -.4), (.2, -2.6)], 1), *line([(1.4, .8), (3, -1.4)], 1))


def ghost():
    top = [(7.8 * math.cos(v), -3 - 7.8 * math.sin(v)) for v in np.linspace(0, math.pi, 40)]
    foot = [(-7.8 + 15.6 * i / 60, 8 + 1.7 * math.cos(i / 60 * 3 * math.tau)) for i in range(61)]
    return at(top + foot), at(disc(-2.9, -3.2, 1.7, 2.3), disc(2.9, -3.2, 1.7, 2.3), disc(0, 2, 1.5, 1.9))


def dice(): return at(*turn([box(-8.2, -8.2, 8.2, 8.2, 2.2)], 12)), at(*turn([disc(x, y, 1.75) for x, y in ((-4.4, -4.4), (4.4, -4.4), (0, 0), (-4.4, 4.4), (4.4, 4.4))], 12))


def party(): return at(*turn([disc(0, 0, 3.7, 2.8)], -18, 1, -5, 7.2), *turn([disc(0, 0, 3.7, 2.8)], -18, 1, 6, 5), box(-3.2, -7, -1.5, 7), box(7.8, -9.2, 9.5, 5), [(-3.2, -7.4), (9.5, -9.9), (9.5, -5.9), (-3.2, -3.4)]), []


def magnet():
    return at(ring(0, -1.6, 6.9, 4.8, 180, 360), box(-9.3, -1.8, -4.5, 3.8), box(4.5, -1.8, 9.3, 3.8), box(-9.3, 5, -4.5, 8.8, .4), box(4.5, 5, 9.3, 8.8, .4)), []


def bounce(): return at(*line([(-9, -5.6), (-2.6, 5.4), (3.6, -4.6)], 2.4), round_([(6.8, -9.8), (7.2, -2.2, .4), (.4, -6.4, .4)], .4), box(-8.6, 7.6, 8.6, 9.6, .8)), []


def rounds(): return at(shell(-3.6, .4, 6.8, 19), box(4.1, -5.6, 6.5, 3, .3), box(1.8, -2.5, 8.8, -.1, .3)), at(box(-7.4, 6.4, .2, 7.6))


def long():
    tube = [box(-12, -3.8, 11.4, .2, .5), box(8.6, -6, 10.4, -3.4, .4), box(-12, -5, -7.4, 1.6, .7)]
    return at(*tube, box(-7, 5.2, 7, 6.9), round_([(-11.4, 6.05, .3), (-6, 2.6, .4), (-6, 9.5, .4)]), round_([(11.4, 6.05, .3), (6, 2.6, .4), (6, 9.5, .4)])), at(box(-5, -2.3, 6.6, -1.3, .4))


def clip():  # a magazine, a little curved, with a round on top
    side = lambda x: curve([(x, -6), (x + .5, 0), (x + 2.2, 5.4), (x + 4.8, 10.4)])
    return side(-5.6) + side(3)[::-1]


def magazine():
    rows = [q for y, dx in ((-2.6, .2), (1, .8), (4.6, 2)) for q in line([(-3.4 + dx, y + .5), (.8 + dx, y - .2)], 1.1)]
    return at(clip(), *turn([shell(0, 0, 3.7, 10.6)], 90, 1, .6, -8.9)), at(*rows)


def trigger():
    guard = line(curve([(-3.4, -5.4), (-3.4, 1), (-.6, 5.6), (4.4, 6.4), (8.8, 3.4), (9.6, -5.4)]), 2)
    return at(box(-5, -8.6, 11, -5, .7), *guard, *line(curve([(3.6, -5.4), (2.4, -1.6), (3, 1.4), (4.8, 3.4)]), 2.5, 1.5), box(-13.2, -3.6, -6.2, -2, .5), box(-11.6, 0, -5.6, 1.6, .5), box(-9.4, 3.6, -4, 5.2, .5)), []


def hands():  # new magazine in, quickly
    tip = lambda a: turn([round_([(-.6, -3.7, .3), (4.8, 0, .3), (-.6, 3.7, .3)])], a + 90, 1, 10.4 * math.cos(math.radians(a)), 10.4 * math.sin(math.radians(a)))
    return at(ring(0, 0, 10.4, 2, -52, 42), ring(0, 0, 10.4, 2, 128, 222), *tip(42), *tip(222), *turn([box(-3.6, -4.2, 3.6, 7.4, .8), *turn([shell(0, 0, 3.4, 7)], 90, 1, .2, -6.7)], 14, .86, 0, -.4)), at(*turn(line([(-1.7, -1), (1.7, -1)], 1.1) + line([(-1.7, 1.9), (1.7, 1.9)], 1.1) + line([(-1.7, 4.8), (1.7, 4.8)], 1.1), 14, .86, 0, -.4))


hidden_over = lambda: at(disc(0, 0, 4.2))
OVER = {'barrel': lambda: (barrel_over(), [], []), 'night': night_over, 'hidden': lambda: (hidden_over(), at(*line([(-9.4, 10.6), (9.4, -8.2)], 4.6)), at(*line([(-9, 9), (9, -9)], 2.4)))}
SIGNS = {'careful': careful, 'snake': snake, 'key': key, 'phones': phones, 'target': target, 'blast': blast, 'bullet': bullet}
# recoil spring, match barrel, tight choke, hollow points, heavy impact, night-vision scope, marking, tranquilliser, subsonic, folding stock
OURS = {'spring': spring, 'barrel': barrel, 'choke': choke, 'hollow': hollow, 'heavy': heavy, 'night': night, 'marking': marking, 'dart': dart, 'quiet': quiet, 'stock': stock}
# cannon, golden gun, endless magazine, hair trigger, zombie, swap, quick change, explosive, decoy, hide anything
WACKY = {'cannon': cannon, 'gold': gold, 'endless': endless, 'bolt': bolt, 'skull': skull, 'swap': swap, 'hanger': hanger, 'burst': burst, 'duck': duck, 'hidden': hidden}
# one sign for a whole kind, normal ones yellow and wacky ones purple: vests, mines, coins, syringes, shoes
SHARED = {'vest': vest, 'mine': mine, 'coin': coin, 'syringe': syringe, 'shoe': shoe}
# weapon upgrades in three steps: stronger rounds, long barrel, bigger magazine, faster trigger, quick hands (spring, barrel and heavy are in OURS)
STEPPED = {'rounds': rounds, 'long': long, 'magazine': magazine, 'trigger': trigger, 'hands': hands}
# wacky only: ghost suit, anything by chance, party rounds and mine, what pulls people, what bounces
WACKY2 = {'ghost': ghost, 'dice': dice, 'party': party, 'magnet': magnet, 'bounce': bounce}
PURPLE = ('snake', 'key', 'target', 'dart')  # signs of ordinary upgrades that wacky ones use too
YELLOW = ('hidden',)  # and the other way round
ALL = {**SIGNS, **OURS, **WACKY, **SHARED, **STEPPED, **WACKY2}
FACE = {'yellow': (255, 216, 95), 'red': (213, 62, 62), 'grey': (124, 124, 124), 'purple': (172, 112, 226)}


AT = {'careful': (.25, .25), 'key': (.1, .25), 'bullet': (.1, .25), 'snake': (.1, .1), 'phones': (-.25, 0)}


def symbol(s, name, fit=lambda g: g):
    adds, cuts = ALL[name](); right, down = AT.get(name, (0, 0))
    adds, cuts = ([[(x + right, y + down) for x, y in g] for g in part] for part in (adds, cuts)); m = s.mask(fit(adds), fit(cuts))
    if name in OVER:
        a, c, b = OVER[name](); 
        if name == 'hidden': m = m | s.mask(fit(a)); m = m & (1 - s.mask(fit(c))); m = m | s.mask(fit(b))
        else: m = m | s.mask(fit(a), fit(c)) | (s.mask(fit(b)) if b else 0)
    return m.astype(np.float32)


def tile(x, y, size, r):  # a square standing on its corner, with round corners: how far inside, straight across its sides
    a, b, h = np.abs(x + y) / math.sqrt(2), np.abs(x - y) / math.sqrt(2), size / math.sqrt(2)
    p, q = a - h + r, b - h + r
    return -(np.minimum(np.maximum(p, q), 0) + np.hypot(np.maximum(p, 0), np.maximum(q, 0)) - r)


def sign(name, colour):
    s = Sheet(96, 64)
    x, y = s.x - CX, s.y - CY
    d, f = tile(x, y, 26, 3.6), tile(x, y, 21.6, 2.6)
    warm = colour in ('yellow', 'purple')
    hard = not warm and name not in ('careful', 'snake', 'key')  # the game's second set: brighter glow, hardly a rim
    s.lay((1.21 if hard else 1.12) * np.interp(-d, [0, .7, 2.1, 3.5, 4.9, 6.3, 7.8, 9.2, 10.6], [.4, .315, .24, .172, .114, .07, .035, .02, 0]).astype(np.float32), (151, 156, 156) if warm or hard else (106, 106, 106))
    edge = lambda v: np.clip(v * N + .5, 0, 1)
    face = np.array(FACE[colour], np.float32) * (1.04 if colour == 'grey' and hard else .97 if colour == 'red' and not hard else 1)
    dark = np.array((30, 27, 32), np.float32) if warm else face * (0 if hard else .15)
    rim = face * (.62 if hard else .8) if colour == 'red' else np.array((104, 104, 104) if hard else (150, 149, 149), np.float32)
    s.lay(edge(d), dark)
    s.lay(edge(d) * np.clip((1.7 - d) / .8, 0, 1) * np.clip((-x - y * .8) / 30 + .3, 0, 1) * (.22 if hard else .95), rim)
    c = np.repeat(face[None, None], s.h * N, 0).repeat(s.w * N, 1)
    if warm: c = c + np.clip(1 - np.abs(f - .7) / .8, 0, 1)[..., None] * np.array((0, 24, 9) if colour == 'yellow' else (22, 26, 22), np.float32)
    s.lay(edge(f), c)
    ink = (14, 11, 16) if warm else (0, 0, 0)
    if name == 'blast':
        s.lay(edge(f) * blasted(s, lambda g: g), dark * .9)
    else: s.lay(symbol(s, name) * edge(f), ink)
    s.save(f'{name}-{colour}')


def little(name, colour='yellow'):
    s = Sheet(64, 64)
    x, y = s.x - 32.4, s.y - 33.1
    d, f = tile(x, y, 19.4, 3.4), tile(x, y, 15, 1.9)
    s.lay(np.exp(-(np.maximum(-d, 0) / 2.7) ** 2) * .42, (147, 145, 85) if colour == 'yellow' else (118, 92, 150))
    s.lay(np.clip(1.7 + d, 0, 1) * .5 * np.clip((x + y) / 10 + .3, 0, 1), (18, 17, 11))
    edge = lambda v: np.clip(v * N + .5, 0, 1)
    s.lay(edge(d), (12, 11, 14))
    light = np.interp(d, [0, .9, 2.3, 3.2], [214, 192, 142, 100]).astype(np.float32)
    s.lay(edge(d) * np.clip((-x - y) / 16 + .12, 0, 1), np.repeat(light[..., None], 3, 2) * np.array((1, .99, .97), np.float32))
    s.lay(edge(d) * np.clip((1.5 - d), 0, 1) * .5 * np.clip((x - y) / 14, 0, 1) * np.clip((-y + 4) / 8, 0, 1), (120, 116, 100))
    c = np.zeros((s.h * N, s.w * N, 3), np.float32) + np.array(FACE[colour], np.float32)
    c += np.clip(1 - np.abs(f - .7) / .8, 0, 1)[..., None] * np.array((0, 32, 16) if colour == 'yellow' else (24, 28, 20), np.float32)
    s.lay(edge(f), c)
    z = .6 if name == 'careful' else .687
    left = {'phones': .55, 'key': .55, 'careful': .65, 'bullet': .3}.get(name, 0)
    fit = lambda g: [[((px - CX) * z + 32.4 - left, (py - CY) * z + 33.1) for px, py in p] for p in g]
    if name == 'blast':
        s.lay(edge(f) * blasted(s, fit), (20, 17, 20))
    else: s.lay(symbol(s, name, fit) * edge(f), (14, 11, 16))
    s.save(f'{name}-small')


def white():  # "Misc. equipment"
    s = Sheet(128, 64)
    put = lambda g, x, y, k: [[((px - 53.9) * k + x, (py - 38) * k + y) for px, py in p] for p in g]
    a, c = snake(); adds, cuts = put(a, 29, 30.6, .98), []
    a, c = key(); adds2, cuts2 = put(a, 60.8, 31.8, 1.13), put(c, 60.8, 31.8, 1.13)
    a, c = careful(); adds3 = put(a, 90.2, 32.9, .95)
    m = np.maximum(np.maximum(s.mask(adds), s.mask(adds2, cuts2)), s.mask(adds3)).astype(np.float32)
    dark = cv2.GaussianBlur(np.roll(m, (N, N), (0, 1)), (0, 0), 1.1 * N)
    s.lay(dark * .75, (0, 0, 0)); s.lay(m, (255, 255, 255)); s.save('equipment')


# ---- the name
def letters():
    H = lambda x: [(x, 14), (x + 11, 14), (x + 11, 23.4, 1), (x + 26, 23.4, 1), (x + 26, 14), (x + 37, 14), (x + 37, 41), (x + 26, 41), (x + 26, 31.4, 1), (x + 11, 31.4, 1), (x + 11, 41), (x, 41)]
    R = lambda x: [(x, 14), (x + 31, 14, 4), (x + 35.2, 18.5, 3), (x + 35.2, 23.5, 3), (x + 32.2, 27, .8), (x + 35.2, 30.5, 2), (x + 35.2, 41), (x + 24.4, 41), (x + 24.4, 31.3, .8), (x + 11.2, 31.3, .8), (x + 11.2, 41), (x, 41)]
    hole = lambda x: [(x + 11.4, 21.6, 1), (x + 24.4, 21.6, 1.4), (x + 25, 23.2, 1), (x + 24.4, 24.8, 1.4), (x + 11.4, 24.8, 1)]
    L = [([(8, 14), (18.8, 14), (18.8, 22.8, 1), (19.6, 23.4, .6), (31, 14, 1), (44, 14, 1), (44, 16.4, 1), (31.2, 26.9, .8), (45, 38.6, 1), (45, 41, 1), (31, 41, 1), (19.6, 31, .6), (18.8, 31.6, .6), (18.8, 41), (8, 41)], []),
         (R(48), [hole(48)]),
         ([(88, 14), (99, 14), (99, 33.4, 1.2), (114.8, 33.4, 1.2), (114.8, 14), (125.2, 14), (125.2, 36.6, 3), (121, 41, 3), (92.2, 41, 3), (88, 36.6, 3)], []),
         ([(134, 14, 3), (163.4, 14, 3), (167.6, 18, 3), (167.6, 23.2), (157.4, 23.2, 1), (156, 21.6, .8), (140.4, 21.6, 1), (140.4, 33.6, 1), (157.4, 33.6, 1), (157.4, 31.8, .6), (146.8, 31.8), (146.8, 25), (167.6, 25), (167.6, 36.8, 3), (163.4, 41, 3), (134, 41, 3), (129.6, 36.8, 3), (129.6, 18, 3)], []),
         ([(173.4, 14), (205, 14), (205, 21.6), (184.2, 21.6, .8), (184.2, 24.4, .8), (205, 24.4), (205, 31.2), (184.2, 31.2, .8), (184.2, 34, .8), (205, 34), (205, 41), (173.4, 41)], []),
         (R(210.9), [hole(210.9)]),
         ([(306, 14, 3), (331.8, 14, 3), (336.2, 18.2, 3), (336.2, 23), (327.4, 23.4, 1), (325.6, 21.4, .8), (313, 21.4, 1), (311.6, 22.6, .8), (313, 24.6, 1), (331.8, 24.6, 3), (336.2, 29, 3), (336.2, 36.6, 3), (331.8, 41, 3), (306, 41, 3), (301.9, 36.6, 3), (301.9, 31.2, 1.6), (310.6, 31.2, .8), (312.8, 33.8, 1), (325.4, 33.8, 1), (327, 32.4, .8), (325.4, 30.8, 1), (306, 30.8, 3), (301.9, 26.6, 3), (301.9, 18.2, 3)], []),
         ([(343.4, 14, 3), (369.8, 14, 3), (374, 18.2, 3), (374, 23.4), (365, 23.4, 1), (363.2, 21.8, .8), (350.6, 21.8, 1), (350.6, 32.8, 1), (363.2, 32.8, .8), (365, 31, 1), (374, 31), (374, 36.6, 3), (369.8, 41, 3), (343.4, 41, 3), (339.2, 36.6, 3), (339.2, 18.2, 3)], []),
         (H(376.6), []),
         ([(416, 14), (431.4, 14, 1), (439.6, 28.6, .6), (446.8, 14, 1), (462.2, 14), (462.2, 41), (452, 41), (452.6, 22.4, .4), (444, 41, 1), (434.4, 41, 1), (426, 22.4, .4), (426, 41), (416, 41)], []),
         ([(466, 14), (477, 14), (477, 41), (466, 41)], []),
         ([(480, 14), (513, 14, 3), (517.4, 18.2, 3), (517.4, 36.6, 3), (513, 41, 3), (480, 41)], [[(490.8, 21.6, .8), (506.8, 21.6, .8), (506.8, 33.2, .8), (490.8, 33.2, .8)]]),
         ([(518, 14), (552, 14), (552, 21.6), (540, 21.6, .8), (540, 41), (529.6, 41), (529.6, 21.6, .8), (518, 21.6)], [])]
    return [round_(p, 1.1) for p, _ in L], [round_(q) for _, h in L for q in h]


def flow(*pts, n=10):
    """a smooth line through the points, closed; a point with a third value is a sharp corner"""
    P = [np.array(p[:2], float) for p in pts]; sharp = [len(p) > 2 for p in pts]; k = len(P); out = []
    for i in range(k):
        a, b, c, d = P[i - 1], P[i], P[(i + 1) % k], P[(i + 2) % k]
        u = (c - b if sharp[i] else (c - a) / 2) * (.6 if sharp[i] else 1); v = (c - b if sharp[(i + 1) % k] else (d - b) / 2) * (.6 if sharp[(i + 1) % k] else 1)
        for t in np.arange(n) / n:
            out.append(tuple((2 * t ** 3 - 3 * t * t + 1) * b + (t ** 3 - 2 * t * t + t) * u + (3 * t * t - 2 * t ** 3) * c + (t ** 3 - t * t) * v))
    return out


def engrave(pts, w0, w1=None):
    """a line through the points, from w0 to w1 wide"""
    w1 = w0 if w1 is None else w1; q = flow(*pts, n=12)[:12 * (len(pts) - 1) + 1]; P = np.array(q); T = np.gradient(P, axis=0); T /= np.hypot(*T.T)[:, None] + 1e-9
    w = np.linspace(w0, w1, len(P))[:, None] / 2; N_ = np.stack([-T[:, 1], T[:, 0]], 1); return [tuple(v) for v in np.concatenate([P + N_ * w, (P - N_ * w)[::-1]])]


C = 1  # marks a corner
GRIFFIN = [
    # wing: the long feathers to the left, each a little shorter, the small ones upright at the shoulder
    flow((257.4, 12, C), (260.4, 13.2), (263.4, 12.9), (266.9, 12.9, C), (266.7, 10.9, C), (268.3, 12.1, C), (269.5, 10.7, C), (270.7, 12.7, C), (272.3, 12, C), (273.6, 13.8), (275.6, 15.2), (281, 17), (283, 21), (279, 27),
         (274.6, 26.4), (272.6, 23), (271.8, 21.9, C), (270.6, 21.5, C), (269.8, 21, C), (267.9, 20.5, C), (267, 19.4, C), (264.8, 18.8, C), (263.9, 17.6, C), (261.7, 16.7, C), (260.9, 15.3, C), (258.9, 13.9)),
    # head: ears, brow, hooked beak, throat
    flow((275.4, 15.4), (275.9, 12.8), (274.7, 9.7, C), (276.6, 11.1, C), (277.1, 9.2, C), (278.6, 10.3), (280.7, 9.9), (282.7, 10.6), (284.6, 11.6), (285.3, 13.6, C), (283.6, 12.9), (282.3, 13.2, C), (282.6, 14.2, C), (281.2, 14.3), (281.4, 16), (283.6, 17.6), (281, 21), (276, 19)),
    # body: chest, belly, thighs, back
    flow((281, 15.8), (284.4, 17.7), (286.1, 20.4), (285.6, 24), (283.8, 27.4), (281.4, 29), (281.7, 31.2), (280.4, 33.2), (277.4, 32.6), (274.6, 34), (272.2, 33.4), (270.9, 31.6), (272.4, 29.8), (274.4, 26.6), (273.4, 22), (276, 17)),
    # upper foreleg with its claws
    engrave([(284.2, 19.6), (286.4, 18.2), (287.1, 16.2), (287.2, 14.8)], 2.1, 1.1),
    engrave([(287.1, 15.2), (286, 14.4), (285.9, 13.2)], .85, .1), engrave([(287.2, 15), (287.7, 13.6), (288.9, 12.9)], .9, .1), engrave([(287.2, 15.4), (288.5, 15.4), (289.3, 16.5)], .85, .1),
    # lower foreleg
    engrave([(284, 23.4), (286.2, 22.9), (288, 22.6), (289.2, 21.8)], 2.1, 1.1),
    engrave([(288.6, 22.3), (289.4, 21), (290.9, 20.4)], .9, .1), engrave([(288.6, 22.2), (290, 22.5), (290.9, 23.6)], .85, .1), engrave([(288.2, 22.5), (288.1, 24), (287.3, 25.3)], .85, .1),
    # hind leg to the front
    engrave([(279.4, 31.2), (281, 33.4), (283, 34.3), (285, 34.2)], 3.1, 1.7),
    flow((283.6, 33.3), (285.4, 32.5), (287, 33), (287.3, 34), (286.4, 34.5, C), (287, 35.1), (286, 35.8), (285.2, 35.5, C), (285, 36.2), (283.6, 35.9), (283, 34.8)),
    # hind leg it stands on
    engrave([(275, 32), (273.2, 34.4), (272.6, 37), (273, 39)], 3.3, 1.6),
    flow((272.2, 38.2), (273.8, 38.2), (275.3, 39.4), (275.4, 40.5), (274.5, 40.7, C), (274.4, 41.5), (273.2, 41.7), (272.8, 41, C), (272, 41.5), (271, 40.9), (271.3, 39.6)),
    # tail with its tuft
    engrave([(272.4, 31.8), (269.8, 31.2), (268.3, 29.4), (269.4, 26.6), (269.5, 23.9), (267.7, 22.6), (265.6, 23.2), (264.2, 24.6)], 1.7, 1.0),
    flow((265.2, 23.6), (263.1, 23.9), (261.7, 25.7, C), (262.9, 25.9, C), (262.9, 27.3, C), (263.9, 26.9, C), (264.8, 28.7, C), (265.6, 26.6), (265.4, 24.8))]
# what is engraved: between the feathers, eye, beak, thigh and shoulder
ENGRAVED = [engrave(l, a, b) for l, a, b in (
    ([(260.6, 14.3), (265, 15), (269.5, 16), (274, 18)], .22, .42), ([(263.6, 16.7), (267.4, 17.1), (271, 18.1), (274, 19.6)], .22, .42), ([(266.8, 18.5), (269.8, 18.9), (272.4, 19.8), (274.4, 21.2)], .22, .42),
    ([(269.6, 20), (271.6, 20.5), (273.4, 21.5), (274.8, 22.9)], .22, .42), ([(267.6, 13.2), (270.6, 14), (273.4, 15.6), (275.2, 17.4)], .2, .4), ([(275.6, 15.6), (277, 18), (276.6, 21.4), (275, 24.4)], .2, .4),
    ([(282.6, 12.9), (281.6, 12.2), (281.5, 11.2)], .15, .3), ([(281.4, 28.6), (279, 28.4), (277.4, 29.8), (277, 31.8)], .2, .4), ([(283.6, 17.8), (282.2, 19.6), (282.6, 21.6), (283.9, 22.2)], .2, .4))]
EYE = [(279.6 + .55 * math.cos(a), 11.7 + .42 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 16)[:-1]]
# how light the metal is, every 16 units, measured; the metals: its colour
SHEEN = [228, 220, 199, 180, 172, 162, 150, 144, 146, 145, 146, 152, 162, 163, 172, 172, 178, 178, 186, 178, 173, 174, 174, 168, 174, 192, 199, 207, 218, 222, 208, 197, 178, 165]
METAL = {'silver': (1.03, 1, .93), 'steel': (1.0, 1.02, 1.08, 1.14), 'gold': (1.22, 1.06, .57), 'blue': (.63, .69, .74)}
# measured: which colour a tone has. The gold is brown in the depth and yellow in the light
DEPTH = {'gold': [(0, 0, 0, 0), (47, 47, 26, 19), (77, 77, 52, 35), (113, 113, 85, 53), (143, 143, 113, 67), (177, 177, 146, 81), (207, 207, 178, 97), (245, 245, 226, 124), (255, 255, 243, 134)]}


def name(metal):
    s = Sheet(560, 64)
    light = np.interp(s.x[0], 8 + 16 * np.arange(len(SHEEN)), SHEEN).astype(np.float32)[None]
    if metal == 'steel': light = 60 + light * .82
    tone = np.array(METAL[metal][:3], np.float32) * (1.0 if metal != 'steel' else 1.0)
    def metal_(v):
        c = np.clip(np.broadcast_to(v, s.x.shape)[..., None] * tone, 0, 255)
        if metal not in DEPTH: return c
        d = np.array(DEPTH[metal], np.float32)
        return np.stack([np.interp(c[..., 0], d[:, 0], d[:, k]) for k in (1, 2, 3)], -1).astype(np.float32)
    adds, cuts = letters(); left, right, top, foot = 250.9, 297.5, 2.6, 49
    if metal != 'silver':  # in the game's own the other three are a dot taller, a little wider, and so is the frame
        wide = lambda x: x + (float(np.interp(x, [4, 60, 184, 240], [-1, -.5, .75, 1.2])) if x < 250 else float(np.interp(x, [300, 360, 466, 520], [-.1, 0, .25, .4])))
        ys = [y for g in adds for _, y in g]; low, high = max(ys), min(ys)
        tall = lambda y: low - (low - y) * (low - high + .9) / (low - high)
        adds, cuts = ([[(wide(x), tall(y)) for x, y in g] for g in part] for part in (adds, cuts))
        right, foot = 298, 50.2
    d = s.dist(s.mask(adds, cuts))
    gy, gx = np.gradient(cv2.GaussianBlur(d, (0, 0), .35 * N)); g = np.hypot(gx, gy) + 1e-6
    side = np.abs(gx) / g  # 1: an upright edge, those are the light ones
    s.lay(np.clip(1.35 + d, 0, 1) * (d > -1.4), (0, 0, 0))
    s.lay(np.clip(d * N + .5, 0, 1), metal_(light * (.6 + .64 * side)))
    s.lay(np.clip((d - 1.35) * N + .5, 0, 1), metal_(light * (.13 + .2 * side)))
    s.lay(np.clip((d - 2.25) * N + .5, 0, 1), metal_(light * (1 + .1 * np.clip(1 - (d - 2.25) / 1.1, 0, 1) * (1 - .3 * side) + .05 * np.cos((s.y - 38) / 11 * math.pi) ** 2)))
    # the emblem's frame, from outside: light line, gap, two dull steps
    e = np.minimum(np.minimum(s.x - left, right - s.x), np.minimum(s.y - top, foot - s.y))
    q = np.hypot(np.maximum(5 - (s.x - left), 0) + np.maximum(5 - (right - s.x), 0), np.maximum(5 - (s.y - top), 0) + np.maximum(5 - (foot - s.y), 0))
    e = np.where((np.minimum(s.x - left, right - s.x) < 5) & (np.minimum(s.y - top, foot - s.y) < 5), 5 - q, e)
    up = np.minimum(s.y - top, foot - s.y) < np.minimum(s.x - left, right - s.x)
    s.lay(np.clip(1.3 + e, 0, 1) * np.clip(7 - e, 0, 1), (0, 0, 0))
    steps = np.interp(e, [0, .3, .7, 1.2, 1.6, 2, 2.6, 3, 3.4, 3.8, 4.1, 4.4, 4.8, 5.1, 5.5, 6, 6.35, 6.7], [150, 205, 240, 214, 120, 40, 38, 100, 144, 136, 96, 56, 60, 130, 186, 150, 70, 30]).astype(np.float32)
    # the light in the corners
    turn = np.hypot(np.minimum(s.x - left, right - s.x) - 4.6, np.minimum(s.y - top, foot - s.y) - 4.6)
    steps = steps * (1 + .75 * np.exp(-(turn / 2.2) ** 2) * (e > 2.6)) * (1 + .08 * np.exp(-(turn / 5) ** 2))
    s.lay(np.clip(e * N + .5, 0, 1) * np.clip((6.7 - e) * N + .5, 0, 1), metal_(steps * np.where(up, .92, 1.0)))
    near = lambda g: [[((left + right) / 2 + .1 + (x - 274.1) * .965, (top + foot) / 2 + .1 + (y - 25.9) * .965) for x, y in p] for p in g]
    d = s.dist(s.mask(near(GRIFFIN)))
    s.lay(np.clip(1.15 + d, 0, 1) * (d > -1.2) * .9, (0, 0, 0))
    s.lay(np.clip(d * N + .5, 0, 1), metal_(np.interp(d, [0, .35, .9, 1.6, 2.6], [206, 238, 220, 202, 194]).astype(np.float32)))
    s.lay(s.mask(near(ENGRAVED + [EYE])).astype(np.float32) * .82, (24, 23, 21))
    s.save(f'name-{metal}')


# ---- the outlines of the weapons: parts, holes, parts over the holes
GUNS = {
    'sniper': ([[(5, 16.2), (38.5, 16.2), (42, 13.4), (51.5, 13.4), (56.5, 16.2), (91.6, 16.2), (91.6, 23.4), (89, 24), (88.8, 26), (47.5, 26), (46.2, 24.8), (43, 24.8), (41.8, 27.8), (37.4, 27), (36.4, 28.8), (37, 33.8), (30.2, 33.8), (28.6, 28.9), (5, 28.9)],
                [(91, 19.4), (94, 18.2), (102, 18.2), (102, 22), (94, 22), (91, 21.2)], [(30, 8), (41, 8), (41, 11.9), (30, 11.9)], [(40, 8.6), (58, 8.6), (58, 11.2), (40, 11.2)],
                [(44.6, 7), (48.4, 7), (48.4, 9), (44.6, 9)], [(53, 8.6), (57, 7), (66, 7), (66, 12), (57, 12), (53, 11.2)], [(42, 11), (44.4, 11), (44.4, 14), (41.6, 14)], [(49, 11), (51.2, 11), (52, 14), (49.4, 14)]],
               [[(60, 17.2), (90.3, 17.2), (90.3, 19.2), (60, 19.2)], [(29.4, 27.4, .8), (31.4, 25.6, .8), (34, 26, .8), (34.6, 28, .8), (32.6, 29.7, .8), (30.2, 29.4, .8)], [(87.4, 21.1), (90, 21.1), (90, 22.2), (87.4, 22.2)]], []),
    'm4': ([[(5, 14), (27, 14), (27.8, 12.2), (29.4, 11.8), (30.2, 7.2), (38.6, 7.2), (48, 8), (49, 8.8), (49, 12.4), (52, 12.6), (52.4, 12), (70, 12), (74.6, 12.4), (75.6, 14.9), (92, 14.9), (92, 16.6), (75.6, 16.6), (74.4, 18), (70.2, 18), (69, 19.8), (52, 19.8), (50.4, 19.4), (48.6, 21), (48.4, 28), (49.8, 37.2), (48, 38.4), (43.6, 38.9), (42.4, 38), (42.2, 33, 3), (41, 26.4), (33.2, 26.4), (28.8, 34.8), (23.2, 33), (24, 31), (27, 26.6), (28.8, 22), (26.8, 20.6), (26, 19), (22, 19.2), (20, 21.6), (14, 23), (10.6, 25.4), (9, 29.7), (6, 29.8), (6, 21), (5, 20.4)],
            [(70.6, 12.6), (71.6, 9), (73.4, 7.8), (74.1, 7.8), (74.1, 12.6)]],
           [[(35.8, 10.3, .4), (37.2, 9.1), (46.8, 9.5), (47.7, 10.4, .4), (47, 11.7), (37.2, 11.7)], [(34, 22.9), (39.3, 22.9), (39.6, 25.2), (33.8, 25.2)], [(72.4, 10.6), (73.1, 10.2), (73.1, 11.8), (72.1, 11.8)]], [[(35.1, 22.6), (36.1, 22.6), (36, 24), (35.4, 24.9), (35, 24)]]),
    'smg': ([[(9, 9.2), (10.8, 8.9), (12, 9.8), (14.4, 9.8), (14.8, 12), (20.2, 12), (20.8, 9.6), (23.6, 7.2), (28, 6.9), (29, 6), (32.6, 6), (34.6, 7), (59.6, 7), (60.4, 7.8), (82.6, 7.8), (82.8, 11.8), (88, 12), (88, 13.7), (81.4, 13.9), (79.6, 15.8), (66, 17.6), (55.9, 18.8), (55.4, 16.6), (54.4, 15.4), (54, 19.4), (54.8, 22), (57, 26, 3), (61.6, 31.4, 3), (65, 35.2), (61.4, 39), (60.2, 38.8), (54.8, 33, 3), (51.4, 26.6, 3), (49, 21.9), (45.6, 21.9), (44, 25.6), (43, 27), (37.6, 27), (35.4, 25.2), (33.8, 26.4), (32.6, 29.8), (30.4, 34.6), (28.4, 35.9), (23.8, 34.8), (22, 32.6), (22.2, 30), (26, 25.6), (28.2, 22), (26.8, 18.2), (24, 17.2), (20.6, 17.6), (20.2, 15.2), (14.6, 15), (13.4, 16.4), (13, 20.4), (11.2, 25.6), (8.6, 26.4), (7, 25.4), (9, 19.6)]],
            [[(36.5, 22.4), (43.7, 22.4), (42.5, 25.9), (38.3, 25.9), (36.5, 24.3)]], [[(38.7, 22), (40, 22), (39.8, 23.6), (39, 25.1), (38.6, 24)]]),
    'shotgun': ([[(8.4, 17, 1), (32, 17), (33, 16), (36.2, 16), (36.6, 14.2), (38.6, 14.4), (39.8, 16), (68, 16), (69.4, 17), (82, 17), (82.6, 15.4), (84.6, 15.2), (85.6, 17), (90, 17.2), (90, 19.4), (74.4, 19.7), (74.4, 21.2), (89, 21.2), (89, 23.2), (75, 23.4), (74.6, 24.3), (67.4, 24.5), (66.8, 25.2), (33, 25.2), (31.4, 24), (24.4, 24), (23, 26.8), (20.6, 27.4), (19, 28.8), (15.8, 28.8), (13.6, 27.4), (12.8, 30.2), (12.2, 36), (10.8, 37), (6.6, 37), (5, 35.4), (5, 32), (7, 29.6), (8, 25.8), (5.4, 23.4), (5, 21.6), (5.8, 18.6)]],
                [[(15.8, 25.6), (17, 24.8), (19.4, 25.2), (19.2, 27.3), (16, 27.3)], [(70, 19.8), (72.2, 19.8), (72.2, 21.1), (70, 21.1)]], []),
    'pistol': ([[(18.2, 7.2), (19.2, 8), (56, 8), (56.4, 7), (60, 7), (60.2, 9.6), (60.9, 10.4), (60.9, 13), (60, 14), (60, 17), (39.8, 17), (39.2, 19.2), (38.8, 23), (37, 24.4), (29.6, 24.5), (28.8, 29), (27, 34.8), (24, 40), (18.4, 40), (17, 39.2), (14, 38.6), (12, 37), (12.2, 35), (14, 31), (16, 25.6), (16.2, 21), (16.4, 19.4), (15, 17.9), (12.2, 17.8), (12, 16.2), (15, 15.6), (16.6, 14.4), (16.6, 12), (15.6, 10.2), (14, 9.8), (14.2, 8.8), (17.6, 8.8)]],
               [[(31.2, 18.2), (38, 18.2), (37.9, 21.8), (36.4, 23.2), (31.2, 23.2)]], [[(31.9, 17.8), (33.1, 17.8), (32.9, 20.4), (32.2, 22), (31.8, 20.4)]]),
}


def gun(name):
    s = Sheet(128, 64)
    adds, cuts, over = ([round_(p, .45) for p in g] for g in GUNS[name])
    s.lay(np.maximum(s.mask(adds, cuts), s.mask(over)).astype(np.float32), (255, 255, 255))
    s.save(f'gun-{name}')


# ---- arrows, eye, buttons, stages
def shadowed(name, w, h, parts, colour, dark=.8, by=(1, 1), blur=1.3, shine=0):
    s = Sheet(w, h); m = s.mask([round_(p, .3) for p in parts]).astype(np.float32)
    if dark: s.lay(np.clip(cv2.GaussianBlur(np.roll(m, (round(by[1] * N), round(by[0] * N)), (0, 1)), (0, 0), blur * N) * dark, 0, 1), (0, 0, 0))
    s.lay(m, colour); s.save(name)


def eye(name, colour, cx=33):  # traced: the corners are blunt, the lids thick, the shadow is large and dark
    s = Sheet(64, 32)
    def lens(a, b, bow, tip=0):  # bow .5: an ellipse, 1: pointed corners
        x = np.linspace(-1, 1, 81); y = np.maximum(b * (1 - x * x) ** bow, tip * (np.abs(x) < 1))
        return [(cx + a * u, 17 - v) for u, v in zip(x, y)] + [(cx + a * u, 17 + v) for u, v in zip(x[::-1], y[::-1])]
    m = s.mask([lens(12.1, 7.1, .6)]).astype(np.float32)
    s.lay(np.clip(cv2.GaussianBlur(np.roll(m, (round(1.4 * N), round(1 * N)), (0, 1)), (0, 0), 2.1 * N) * 1.5, 0, 1), (0, 0, 0))
    s.lay(m, colour); s.lay(s.mask([lens(9, 4.5, .85)]).astype(np.float32), (3, 4, 4)); s.lay(s.mask([disc(cx, 17, 5.9)]).astype(np.float32), colour); s.lay(s.mask([disc(cx, 17, 2.75)]).astype(np.float32), (3, 4, 4))
    s.save(name)


def button(name, w, h, at, colour, light, r):
    s = Sheet(w, h); m = s.mask([box(*at, r)]); d = s.dist(m)
    s.lay(cv2.GaussianBlur(np.roll(m.astype(np.float32), (N, N), (0, 1)), (0, 0), .9 * N) * .8, (0, 0, 0))
    k = np.clip(np.minimum(s.x - at[0], 99), 0, 99); up = np.minimum(k, s.y - at[1])
    v = np.interp(up, [0, 1.2, 2.2], [1, .85, 0]) * np.clip((np.minimum(at[2] - s.x, at[3] - s.y)) / 2, 0, 1)
    s.lay(np.clip(d * N + .5, 0, 1), np.array(colour, np.float32) + v.astype(np.float32)[..., None] * (np.array(light, np.float32) - np.array(colour, np.float32))); s.save(name)


def others():
    mx = lambda p, c: [(c - x, y) for x, y in p]
    tri = [(10.2, 8.9), (23.4, 16.4), (10.2, 24.1)]; shadowed('arrow-right', 32, 32, [tri], (190, 190, 190), 1.25, (1.2, 1.5), 2.3); shadowed('arrow-left', 32, 32, [mx(tri, 32)], (190, 190, 190), 1.25, (1.2, 1.5), 2.3)
    v = [[(11.2, 10.2 + k), (15.5, 13.6 + k), (19.8, 10.2 + k), (19.8, 12.6 + k), (15.5, 16.1 + k), (11.2, 12.6 + k)] for k in (0, 4.2)]
    shadowed('more-down', 32, 32, v, (255, 255, 255), .5); shadowed('more-up', 32, 32, [[(x, 31.1 - y) for x, y in p] for p in v], (255, 255, 255), .5)
    shadowed('arrow-down', 32, 32, [[(12.2, 11.2), (19.2, 11.2), (19.2, 18), (22.2, 18), (15.7, 24.8), (9.2, 18), (12.2, 18)]], (200, 200, 200), .5)
    c = [[(9.2 + k, 11.4), (13.2 + k, 11.4), (17.4 + k, 17.4), (13.2 + k, 23.4), (9.2 + k, 23.4), (13.4 + k, 17.4)] for k in (0, 6.4)]
    shadowed('next', 32, 32, c, (190, 190, 190), 1, (.3, .3), .9); shadowed('before', 32, 32, [mx(p, 32.9) for p in c], (190, 190, 190), 1, (.3, .3), .9)
    eye('eye', (135, 154, 154)); eye('eye-focus', (255, 255, 255), 34)
    button('knob', 64, 32, (4, 6, 27, 24.6), (107, 107, 107), (168, 168, 168), 3); button('bar-grey', 128, 32, (31, 7, 113, 23), (80, 80, 80), (178, 178, 178), 3); button('bar-green', 128, 32, (12, 3, 115, 28), (72, 90, 93), (152, 172, 174), 2.6)
    for n in range(1, 6): shadowed(f'stages-{n}', 64, 32, [box(5 + 11 * i, 12, 13 + 11 * i, 20) for i in range(n)], (255, 255, 255), 0)


if __name__ == '__main__':
    if 'signs' in sys.argv or len(sys.argv) < 4:
        for n in SIGNS:
            for c in ('yellow', 'red', 'grey'): sign(n, c)
            little(n)
        white(); others()
        for g in GUNS: gun(g)
    if 'ours' in sys.argv or len(sys.argv) < 4:
        for n in {**OURS, **WACKY}:
            for c in ('purple' if n in WACKY else 'yellow', 'red', 'grey'): sign(n, c)
            little(n, 'purple' if n in WACKY else 'yellow')
    if 'stepped' in sys.argv or len(sys.argv) < 4:
        for n in STEPPED:
            for c in ('yellow', 'red', 'grey'): sign(n, c)
            little(n)
    if 'shared' in sys.argv or len(sys.argv) < 4:
        for n in {**SHARED, **WACKY2}:
            for c in (['yellow'] if n in SHARED else []) + ['purple', 'red', 'grey']: sign(n, c)
        for n in PURPLE: sign(n, 'purple')
        for n in YELLOW: sign(n, 'yellow')
        for n in (*SHARED, *YELLOW): little(n)
    if 'names' in sys.argv or len(sys.argv) < 4:
        for m in METAL: name(m)
