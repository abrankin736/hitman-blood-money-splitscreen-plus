"""The signs of the map, drawn new after the original's sheet, and the corner of its frame:
python mapsigns.py        writes art/hud/mapsigns.png and art/hud/mapframe.png
Every number is a place on the original's sheet (256 x 256), measured dot by dot; the cell is the piece the game cuts out for that
sign (guide: s_aIconDefs). White, as the game colours them itself. Which cell holds what: MAPSIGN in src/ownmap.h."""
import math, os, sys
import cv2, numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
CELL, IN, BIG = 256, 224, 4  # dots of a cell, of the sign in it (the rest keeps the smaller copies apart), drawn that much larger

# sign: how many dots of the original's sheet its cell has
SIZE = dict(person=(63, 63), dead=(63, 63), note=(47, 47), power=(31, 31), ladder=(31, 31), lift=(31, 31), hole=(31, 31), car=(47, 47),
            stairs=(32, 31), star=(31, 31), animal=(31, 31), disc=(31, 31), mark=(63, 63), exit=(63, 31), ica=(63, 31), heli=(64, 35))
PLACE = [['person', 'dead', 'note', 'power', 'ladder', 'lift', 'hole', 'car'], ['stairs', 'star', 'animal', 'disc', 'mark'],
         ['exit', None, 'ica', None, 'heli', None]]


class Board:
    def __init__(self, w, h, zx, zy):
        self.im = Image.new('L', (round(w * zx), round(h * zy)))
        self.d, self.z = ImageDraw.Draw(self.im), (zx, zy)

    def at(self, pts): return [(x * self.z[0], y * self.z[1]) for x, y in pts]

    def disc(self, x, y, r, c=255, ry=None):
        ry = ry or r
        self.d.ellipse([v for p in self.at([(x - r, y - ry), (x + r, y + ry)]) for v in p], fill=c)

    def ring(self, x, y, out, inner): self.disc(x, y, out), self.disc(x, y, inner, 0)

    def line(self, pts, w, c=255):
        self.d.line(self.at(pts), fill=c, width=round(w * self.z[0]), joint='curve')
        for x, y in (pts[0], pts[-1]): self.disc(x, y, w / 2, c)

    def poly(self, pts, c=255): self.d.polygon(self.at(pts), fill=c)

    def rect(self, x0, y0, x1, y1, c=255, r=0):
        self.d.rounded_rectangle([v for p in self.at([(x0, y0), (x1, y1)]) for v in p], r * self.z[0], fill=c)


def person(d): d.ring(32, 37, 23.8, 19.6), d.line([(32, 5.3), (32, 28.8)], 6.2)


def cross(d, x, y, r, w):
    for a in (1, -1): d.line([(x - a * r, y - r), (x + a * r, y + r)], w)


def dead(d): d.ring(32, 32, 23.8, 19.6), cross(d, 32, 32, 15.4, 3.9)


def note(d):
    d.ring(24.1, 24, 21.4, 18.3), d.disc(24.3, 13, 4.15)
    d.poly([(20.2, 13.6), (28.4, 13.6), (25.2, 28.9), (23.4, 28.9)]), d.disc(24.3, 28.6, .95), d.disc(24.3, 35.1, 4.05, 255, 3.8)


def power(d): d.ring(16.6, 15.4, 14.4, 12.4), d.poly([(14.1, 5), (20.8, 5), (18.2, 11.5), (24.8, 9.3), (14.2, 26), (16.5, 16), (11.8, 17.9)])


def ladder(d):
    d.rect(6.9, 1.9, 27.1, 29.9)
    for a, b in ((-3, 6), (9.5, 14.2), (17.6, 22.3), (25.8, 34)): d.rect(11, a, 23.1, b, 0, 1.5)


def lift(d):
    d.rect(15, 1.8, 18.1, 10), d.rect(5, 8.9, 28.1, 28.9), d.rect(7.1, 12.9, 26.1, 26.9, 0)
    for x in (8.9, 18): d.rect(x, 15, x + 6.1, 25, 134)
    for x in (7, 22): d.rect(x, 28, x + 4.1, 29.9)


def hole(d):
    d.disc(15.4, 23.8, 11.5, 175, 6.2), d.disc(15.4, 23.8, 9.9, 0, 4.8), d.rect(10.8, 1.8, 19.2, 15)
    d.poly([(8.2, 14.2), (21.9, 14.2), (18.6, 18), (15.1, 21.7), (11.8, 18)])


def car(d): d.rect(11, 4, 34.1, 39, r=1.8), d.rect(15, 8.1, 30, 35.3, 0, .6), d.line([(22.5, 32.6), (22.5, 44.9)], 2.5)


def stairs(d):
    d.ring(16.6, 16.2, 14.4, 12.4)
    d.poly([(8.9, 10.8), (14.2, 10.8), (14.2, 14.2), (19.2, 14.2), (19.2, 17.7), (25, 17.7), (25, 22.8), (20, 22.8), (8.9, 15.6)])


def star(d):  # a sheriff's badge: arms that grow narrow, a ball on each
    tip = [(15.8, 5.1), (28.1, 14.0), (23.4, 28.3), (8.2, 28.3), (3.5, 14.0)]
    mid = [(19.3, 12.7), (22.0, 20.3), (15.8, 24.9), (9.6, 20.3), (12.3, 12.7)]
    d.poly(mid)
    for i, (x, y) in enumerate(tip):
        a, b = mid[i - 1], mid[i]
        m = ((a[0] + b[0]) / 2 - x, (a[1] + b[1]) / 2 - y)
        s = (-m[1] / math.hypot(*m), m[0] / math.hypot(*m))
        if (a[0] - x) * s[0] + (a[1] - y) * s[1] < 0: s = (-s[0], -s[1])
        d.poly([(x + s[0], y + s[1]), a, b, (x - s[0], y - s[1])]), d.disc(x, y, 2.15)
    d.line([(19.4, 16.3), (18.3, 15.1), (14.6, 15.1), (13, 16), (13.1, 17.6), (14.6, 18.4), (17.6, 18.9), (19.1, 19.9), (19.1, 21.3),
            (17.6, 22.2), (14, 22.2), (12.8, 21)], 2.05, 0)


def animal(d):
    d.disc(15.7, 18, 11.95), d.disc(15.7, 2.4, 1.4)
    d.poly([(14.3, 2.2), (17.1, 2.2), (17.4, 4.8), (19.2, 7), (12.2, 7), (14, 4.8)])


def disc(d): d.disc(15.5, 15.5, 12)


def heli(d):
    d.ring(18, 18.3, 15.7, 13.3), cross(d, 18, 18.3, 9.8, 2.7), d.rect(33, 17.6, 43.5, 20.8)
    d.ring(50, 19.5, 7.6, 5.9), cross(d, 50, 19.5, 4.6, 1.5)


def exit(d):
    b = 2.1
    d.rect(7.8, 11.4, 7.8 + b, 24.1)
    for y, x in ((11.4, 19.8), (16.6, 15.8), (22, 19.8)): d.rect(7.8, y, x, y + b)
    for x0, x1 in ((22.8, 36.3), (33.6, 25.5)): d.poly([(x0, 11.4), (x0 + 2.7, 11.4), (x1, 24.1), (x1 - 2.7, 24.1)])
    d.rect(41.2, 11.4, 43.5, 24.1), d.rect(46.8, 11.4, 60.2, 11.4 + b), d.rect(52.3, 11.4, 54.6, 24.1)
    q = np.asarray(d.im).copy()  # the two lines fade out to the sides
    t = (np.arange(q.shape[1]) + .5) / d.z[0]
    for a in (5.1, 26.7): q[round(a * d.z[1]):round((a + 2) * d.z[1])] = np.clip(np.minimum((t - 2) / 12, (61.5 - t) / 11), 0, 1) * 255
    d.im = Image.fromarray(q)


def ica(d):
    d.rect(12.3, 9.3, 16.4, 24.4), d.rect(18.8, 9.3, 35.7, 24.4, r=3), d.rect(23.2, 13.2, 31.4, 20.4, 0, .8), d.rect(30.5, 14.4, 37, 18.6, 0)
    d.poly([(42.7, 9.3), (49.1, 9.3), (55.4, 24.4), (50.4, 24.4), (49, 20.9), (42.8, 20.9), (41.5, 24.4), (36.6, 24.4)])
    d.poly([(45.9, 12.4), (48, 17.6), (43.8, 17.6)], 0)


def mark(d):  # not in the original: the mark a player sets
    d.ring(32, 32, 17.5, 12.9), d.disc(32, 32, 4.6)
    for x, y in ((0, 1), (1, 0), (0, -1), (-1, 0)): d.line([(32 + x * 21.5, 32 + y * 21.5), (32 + x * 27, 32 + y * 27)], 4.6)


def white(a):  # white dots that let as much through as a says
    q = np.full(a.shape + (4,), 255, np.uint8)
    q[..., 3] = a
    return Image.fromarray(q)


def signs():
    sheet = np.zeros((len(PLACE) * CELL, 8 * CELL), np.uint8)
    for row, names in enumerate(PLACE):
        for col, n in enumerate(names):
            if not n: continue
            w, h = SIZE[n]
            wide = CELL * (2 if w > h * 1.4 else 1)
            to = (wide - CELL + IN, IN)
            b = Board(w, h, to[0] * BIG / w, to[1] * BIG / h)
            globals()[n](b)
            q = np.asarray(b.im.resize(to, Image.LANCZOS))
            edge = (CELL - IN) // 2
            sheet[row * CELL + edge:row * CELL + edge + IN, col * CELL + edge:col * CELL + edge + to[0]] = q
    white(sheet).save(HERE + '/hud/mapsigns.png', optimize=True)


# the original's frame from outside to inside, three dots of a picture 1280 wide from one to the next
TONES = [(89, 96, 85), (89, 96, 85), (90, 97, 86), (90, 98, 86), (91, 99, 87), (93, 101, 90), (103, 114, 102), (106, 120, 107), (107, 121, 109),
         (100, 113, 103), (93, 106, 96), (87, 99, 90), (82, 93, 86), (77, 88, 81), (71, 81, 75), (65, 75, 70), (62, 73, 67), (61, 72, 66)]


def frame():  # the upper left corner, 32 dots of a view 480 high; its last row and column go on along the edges
    n, z, edge, r = 128, 4, 6, 9
    y, x = (np.mgrid[0:n, 0:n] + .5) / z
    ax, ay = edge + r - x, edge + r - y
    d = np.hypot(np.maximum(ax, 0), np.maximum(ay, 0)) + np.minimum(np.maximum(ax, ay), 0) - r  # below 0: inside
    at = np.clip((48 - d * 1.725) / 3, 0, len(TONES) - 1)
    c = np.stack([np.interp(at, range(len(TONES)), [t[k] for t in TONES]) for k in range(3)], 2) * 1.12
    inside = np.clip(-d * z + .5, 0, 1)
    shade = .38 * np.clip(1 + d / 7, 0, 1) * (d < 0)  # what the edge throws onto the map
    q = np.zeros((n, n, 4), np.uint8)
    a = 1 - inside + inside * shade
    q[..., :3] = np.clip(c * ((1 - inside) / np.maximum(a, 1e-6))[..., None], 0, 255)
    q[..., 3] = np.round(a * 255)
    Image.fromarray(q).save(HERE + '/hud/mapframe.png', optimize=True)


def grid(Z):  # what lies behind the plans, 128 x 64, a line every 32; tones measured across a line and near a crossing
    at = lambda n: np.abs(((np.arange(n * Z) + .5) / Z - 16.5 + 16) % 32 - 16)  # how far from the next line
    tone = np.array([(82.5, 121, 99), (82.5, 121, 99), (39.5, 72.7, 63.5), (16, 48, 42.3)])
    line = lambda d: np.stack([np.interp(d, (0, .3, 1, 1.7), tone[:, k]) for k in range(3)], -1) - tone[3]
    x, y = at(128)[None, :], at(64)[:, None]
    a, b = line(x), line(y)
    near = np.clip(1 - np.maximum(x, y) / 8, 0, 1)[..., None] * .22
    return np.clip(tone[3] + np.maximum(a, b) + np.minimum(a, b) * .75 + np.maximum(a, b) * near, 0, 255)


def plan():  # the second sheet: the wide stairs and the quarter circle in the floor plans, four dots for each of the original's
    Z, SS = 4, 4  # below them the grid
    y, x = (np.mgrid[0:128 * Z * SS, 0:256 * Z * SS].astype(np.float32) + .5) / (Z * SS)
    q = np.zeros(x.shape + (3,), np.float32)
    q[x < 80] = (99, 97, 107)
    q[(y > 6) & (y < 121.5) & ((y - 5.5) % 8 < 4) & (np.abs(x - 40) < 4 + (y - 6) * .2018)] = 255
    q[(x >= 120) & (y < 72) & (np.hypot(x - 120, y - 72) < 72)] = (156, 154, 156)
    q = np.vstack([cv2.resize(q, (256 * Z, 128 * Z), interpolation=cv2.INTER_AREA), np.hstack([grid(Z)] * 2)])
    Image.fromarray(q.round().astype(np.uint8)).save(HERE + '/hud/mapplan.png', optimize=True)


if __name__ == '__main__':
    for fn in (signs, frame, plan):
        if len(sys.argv) < 2 or fn.__name__ in sys.argv[1:]: fn()
