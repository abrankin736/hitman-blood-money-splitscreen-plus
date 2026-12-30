"""The letters of the game's three fonts, drawn new as shapes and fitted to the originals.

Every letter is given here as corners (shape). fit() then moves the corners until the letter, made as small as the original, is as
close to it as possible: so it has the original's look and exact place, but clean edges at any size. Only the original's picture is
used to measure; nothing of it is in what comes out. What fits badly or is not drawn here stays as it is in the game.

letters.py <folder with the sheets t502.png.. and glyphs.txt> <folder for the result>
glyphs.txt: the lines "glyph ..." of a log with letterlog=1. Result: one picture a sheet, 8 dots for each of the game's."""
import sys, unicodedata
import cv2, numpy as np
from PIL import Image
from scipy.optimize import least_squares

UP, FINE = 8, 16
SHEET = {'9F6': 502, '9F7': 503, '9F8': 504, '9F9': 505, '9FA': 506, '9FB': 507, '9FC': 508, '9FD': 509, '9FE': 510}
STROKE = {0: (3.05, 2.35), 1: (2.45, 1.9), 2: (1.6, 1.25)}  # an upright and a level stroke of each font, to start with


def shape(ch, W, H, s, b, X):
    """[(1 add / 0 take away, corners (x, y, how round))], X: height of the small letters without the parts above and below"""
    R, q, m, k = s * .95, s * .4, H * .5, s * 1.04
    box = lambda x0, y0, x1, y1, r=0: (1, [(x0, y0, r), (x1, y0, r), (x1, y1, r), (x0, y1, r)])
    cut = lambda x0, y0, x1, y1, r=0: (0, box(x0, y0, x1, y1, r)[1])
    P = lambda *p: (1, [(*a, 0) if len(a) == 2 else a for a in p])
    N = lambda *p: (0, P(*p)[1])
    flip = lambda g, h=H: [(v, [(W - x, y, r) for x, y, r in p]) for v, p in g]
    turn = lambda g: [(v, [(W - x, H - y, r) for x, y, r in p]) for v, p in g]
    e, ring, hole = H * .345, box(0, 0, W, H, R), cut(s, b, W - s, H - b, q)
    A, O = H - X, 0  # where a small letter begins below its upper part
    if ch in '0Oo': return [ring, hole]
    if ch in 'Cc': return [ring, hole, cut(W - s, e, W + 1, H - e)]
    if ch == 'G': return [ring, hole, cut(W - s, e, W + 1, H * .5), box(W * .54, H * .5, W, H * .5 + b), P((W - s, H * .5), (W, H * .5), (W, H * .85), (W - s, H * .85))]
    if ch == 'Q': return [ring, hole, P((W * .5, H * .7), (W * .72, H * .64), (W, H * .94), (W * .82, H * 1.02))]
    if ch == 'D': return [P((0, 0), (W, 0, R), (W, H, R), (0, H)), hole]
    if ch == 'U': return [P((0, 0), (s, 0), (s, H - b, q), (W - s, H - b, q), (W - s, 0), (W, 0), (W, H, R), (0, H, R))]
    if ch == 'J': return [P((W - s, 0), (W, 0), (W, H, R), (0, H, R), (0, H * .62), (s, H * .62), (s, H - b, q), (W - s, H - b, q))]
    if ch == 'H': return [box(0, 0, s, H), box(W - s, 0, W, H), box(0, m - b / 2, W, m + b / 2)]
    if ch in 'Il\'-_.|ı­': return [box(0, 0, W, H)]
    if ch == 'E': return [box(0, 0, s, H), box(0, 0, W, b), box(0, H - b, W, H), box(0, m - b / 2, W * .93, m + b / 2)]
    if ch == 'F': return [box(0, 0, s, H), box(0, 0, W, b), box(0, m - b / 2, W * .93, m + b / 2)]
    if ch == 'L': return [box(0, 0, s, H), box(0, H - b, W, H)]
    if ch == 'T': return [box(0, 0, W, b), box(W / 2 - s / 2, 0, W / 2 + s / 2, H)]
    if ch == 'P': return [P((0, 0), (W, 0, R), (W, H * .6, R), (0, H * .6)), box(0, 0, s, H), cut(s, b, W - s, H * .6 - b, q)]
    if ch == 'R': return [P((0, 0), (W - .2, 0, R), (W - .2, H * .58, R), (0, H * .58)), box(0, 0, s, H), P((W * .4, H * .5), (W, H * .5, R), (W, H), (W - s, H), (W - s, H * .62, q), (W * .4, H * .62)), cut(s, b, W - s, H * .47, q)]
    if ch == 'B': return [P((0, 0), (W - .2, 0, R), (W - .2, m + b * .48, R), (0, m + b * .48)), P((0, m - b * .48), (W, m - b * .48, R), (W, H, R), (0, H)), cut(s, b, W - s, m - b * .48, q), cut(s, m + b * .48, W - s, H - b, q)]
    if ch in '83':
        g = [box(.2, 0, W - .2, m + b * .48, R), box(0, m - b * .48, W, H, R), cut(s, b, W - s, m - b * .48, q), cut(s, m + b * .48, W - s, H - b, q)]
        return g if ch == '8' else g + [cut(-1, H * .33, W * .36, H * .67)]
    if ch in 'Ss': return [P((W - s, e), (W, e), (W, 0, R), (0, 0, R), (0, H * .53, R), (W - s, H * .635, q), (W - s, H - b, q), (s, H - b, q), (s, H - e), (0, H - e), (0, H, R), (W, H, R), (W, H * .465, R), (s, H * .36, q), (s, b, q), (W - s, b, q))]
    if ch == '5': return [P((0, 0), (W * .94, 0), (W * .94, b), (s, b), (s, m - b * .62), (W, m - b * .62, R), (W, H, R), (0, H, R), (0, H - e), (s, H - e), (s, H - b, q), (W - s, H - b, q), (W - s, m + b * .3, q), (0, m + b * .3))]
    if ch == '2': return [P((0, H * .33), (0, 0, R), (W, 0, R), (W, H * .46, R * .8), (s * 1.06, H * .76, .6), (s * 1.06, H - b), (W, H - b), (W, H), (0, H), (0, H * .72, R * .8), (W - s, H * .42, q), (W - s, b, q), (s, b, q), (s, H * .33))]
    if ch == '4': return [P((W * .42, 0), (W * .84, 0), (W * .84, H * .62), (W, H * .62), (W, H * .62 + b), (W * .84, H * .62 + b), (W * .84, H), (W * .84 - s, H), (W * .84 - s, H * .62 + b), (0, H * .62 + b), (0, H * .58)), N((s * .86, H * .62), (W * .84 - s, H * .24), (W * .84 - s, H * .62))]
    if ch in '69':
        g = [ring, cut(s, b, W - s, m - b * .35, q), cut(s, m + b * .5, W - s, H - b, q), cut(W - s, H * .29, W + 1, m - b * .5)]
        return g if ch == '6' else turn(g)
    if ch == '7': return [P((0, 0), (W, 0), (W, b * 1.1), (W * .34 + s, H), (W * .3, H), (W - s * 1.12, b), (0, b))]
    if ch == '1': return [P((W - s, 0), (W, 0), (W, H), (W - s, H), (W - s, H * .24), (0, H * .27), (0, H * .13), (W * .35, H * .1, .5))]
    if ch == 'A': return [P((W * .29, 0), (W * .71, 0), (W, H), (W - k, H), (W * .5, H * .13), (k, H), (0, H)), P((W * .2, H * .62), (W * .8, H * .62), (W * .85, H * .62 + b), (W * .15, H * .62 + b))]
    if ch in 'Vv': return [P((0, 0), (k, 0), (W * .5, H * .8), (W - k, 0), (W, 0), (W * .7, H), (W * .3, H))]
    if ch in 'Ww': return [P((0, 0), (k * .95, 0), (W * .27, H * .7), (W * .41, 0), (W * .59, 0), (W * .73, H * .7), (W - k * .95, 0), (W, 0), (W * .85, H), (W * .62, H), (W * .5, H * .4), (W * .38, H), (W * .15, H))]
    if ch == 'M': return [P((0, 0), (W * .34, 0), (W * .5, H * .52), (W * .66, 0), (W, 0), (W, H), (W - s, H), (W - s, H * .28), (W * .6, H), (W * .4, H), (s, H * .28), (s, H), (0, H))]
    if ch == 'N': return [P((0, 0), (s * 1.12, 0), (W - s, H * .55), (W - s, 0), (W, 0), (W, H), (W - s * 1.12, H), (s, H * .45), (s, H), (0, H))]
    if ch in 'Kk':
        a = 0 if ch == 'K' else A; h = H - a
        return [box(0, 0, s, H), P((s, a + h * .4), (W - k * 1.05, a), (W, a), (W * .66, a + h * .44), (W, H), (W - k * 1.05, H), (W * .46, a + h * .62), (s, a + h * .74))]
    if ch in 'Xx': return [P((0, 0), (k * 1.05, 0), (W * .5, H * .34), (W - k * 1.05, 0), (W, 0), (W * .69, H * .5), (W, H), (W - k * 1.05, H), (W * .5, H * .66), (k * 1.05, H), (0, H), (W * .31, H * .5))]
    if ch == 'Y': return [P((0, 0), (k * 1.03, 0), (W * .5, H * .42), (W - k * 1.03, 0), (W, 0), (W / 2 + s / 2, H * .62), (W / 2 + s / 2, H), (W / 2 - s / 2, H), (W / 2 - s / 2, H * .62))]
    if ch in 'Zz': return [P((0, 0), (W, 0), (W, b * 1.1), (s * 1.16, H - b), (W, H - b), (W, H), (0, H), (0, H - b * 1.1), (W - s * 1.16, b), (0, b))]
    if ch == 'a': return [P((0, H * .3), (0, 0, R), (W, 0, R), (W, H), (W - s, H), (W - s, b, q), (s, b, q), (s, H * .3)), P((0, H * .4, R), (W, H * .4), (W, H), (0, H, R)), cut(s, H * .4 + b, W - s, H - b, q)]
    if ch in 'bd':
        g = [box(0, 0, s, H), P((0, A), (W, A, R), (W, H, R), (0, H)), cut(s, A + b, W - s, H - b, q)]
        return g if ch == 'b' else flip(g)
    if ch in 'pq':
        g = [box(0, 0, s, H), P((0, 0), (W, 0, R), (W, X, R), (0, X)), cut(s, b, W - s, X - b, q)]
        return g if ch == 'p' else flip(g)
    if ch == 'e': return [ring, cut(s, b, W - s, m - b * .4, q), cut(s, m + b * .4, W - s, H - b, q), cut(W - s, m + b * .4, W + 1, H * .69)]
    if ch == 'f': return [P((W * .22, H), (W * .22, 0, R), (W, 0), (W, b), (W * .22 + s, b, q), (W * .22 + s, H)), box(0, A, W, A + b)]
    if ch == 'g': return [P((0, 0, R), (W, 0), (W, X), (0, X, R)), cut(s, b, W - s, X - b, q), P((W - s, 0), (W, 0), (W, H, R), (0, H, R), (0, H * .82), (s, H * .82), (s, H - b, q), (W - s, H - b, q))]
    if ch == 'h': return [P((0, 0), (s, 0), (s, A), (W, A, R), (W, H), (W - s, H), (W - s, A + b, q), (s, A + b, q), (s, H), (0, H))]
    if ch == 'i': return [box(0, 0, W, b), box(0, A, W, H)]
    if ch == 'j': return [box(W - s, 0, W, b), P((W - s, H * .25), (W, H * .25), (W, H, R), (0, H), (0, H - b), (W - s, H - b, q))]
    if ch == 'm': return [P((0, 0), (W, 0, R), (W, H), (W - s, H), (W - s, b, q), (W / 2 + s / 2, b, q), (W / 2 + s / 2, H), (W / 2 - s / 2, H), (W / 2 - s / 2, b, q), (s, b, q), (s, H), (0, H))]
    if ch == 'n': return [P((0, 0), (W, 0, R), (W, H), (W - s, H), (W - s, b, q), (s, b, q), (s, H), (0, H))]
    if ch == 'r': return [P((0, 0), (W, 0, q), (W, H * .34), (W * .72, H * .34), (W * .72, b, q), (s, b, q), (s, H), (0, H))]
    if ch == 't': return [P((W * .2, 0), (W * .2 + s, 0), (W * .2 + s, H - b, q), (W, H - b), (W, H), (W * .2, H, R)), box(0, A, W, A + b)]
    if ch in 'uµ': return [P((0, 0), (s, 0), (s, H - b, q), (W - s, H - b, q), (W - s, 0), (W, 0), (W, H), (0, H, R))] if ch == 'u' else None
    if ch == 'y': return [P((0, 0), (k, 0), (W * .62, H * .6), (W * .4, H * .78)), P((W - k, 0), (W, 0), (W * .64, H * .9, R * .5), (W * .5, H, R * .3), (W * .1, H), (W * .1, H - b), (W * .36, H - b))]
    comma = lambda y: P((0, y), (W, y), (W, y + (H - y) * .6), (W * .5, H), (0, H), (W * .4, y + (H - y) * .5), (0, y + (H - y) * .5))
    if ch in ',’‚': return [comma(0)]
    if ch == '‘': return turn([comma(0)])
    if ch == ':': return [box(0, 0, W, b), box(0, H - b, W, H)]
    if ch == ';': return [box(0, 0, W, b), comma(H * .6)]
    if ch in '!¡': g = [box(0, 0, W, H * .72), box(0, H - b, W, H)]; return g if ch == '!' else turn(g)
    if ch in '?¿':
        g = [P((0, H * .3), (0, 0, R), (W, 0, R), (W, H * .42, R), (W * .5 + s / 2, H * .6, q), (W * .5 + s / 2, H * .74), (W * .5 - s / 2, H * .74), (W * .5 - s / 2, H * .5, q), (W - s, H * .36, q), (W - s, b, q), (s, b, q), (s, H * .3)), box(W * .5 - s / 2, H - b, W * .5 + s / 2, H)]
        return g if ch == '?' else turn(g)
    if ch in '–—¯': return [box(0, 0, W, H)]
    if ch == '"': return [box(0, 0, W * .36, H), box(W * .64, 0, W, H)]
    if ch in '()':
        g = [P((W, 0), (0, 0, R * 1.3), (0, H, R * 1.3), (W, H), (W, H - b * .7), (s, H - b * .7, R), (s, b * .7, R), (W, b * .7))]; return g if ch == '(' else flip(g)
    if ch in '[]': g = [P((0, 0), (W, 0), (W, b * .7), (s, b * .7), (s, H - b * .7), (W, H - b * .7), (W, H), (0, H))]; return g if ch == '[' else flip(g)
    if ch in '/\\': t = s * .6; g = [P((W - t, 0), (W, 0), (t, H), (0, H))]; return g if ch == '/' else flip(g)
    if ch == '+': return [box(0, H * .5 - b * .3, W, H * .5 + b * .3), box(W * .5 - b * .35, 0, W * .5 + b * .35, H)]
    if ch == '=': return [box(0, 0, W, H * .3), box(0, H * .7, W, H)]
    if ch in '<>': g = [P((W, 0), (W, H * .2), (W * .25, H * .5), (W, H * .8), (W, H), (0, H * .6), (0, H * .4))]; return g if ch == '<' else flip(g)
    if ch in '«»':
        o = lambda a: P((a + W * .24, 0), (a + W * .44, 0), (a + W * .22, H * .5), (a + W * .44, H), (a + W * .24, H), (a, H * .5))
        g = [o(0), o(W * .54)]; return g if ch == '«' else flip(g)
    if ch in '‹›': g = [P((W * .55, 0), (W, 0), (W * .5, H * .5), (W, H), (W * .55, H), (0, H * .5))]; return g if ch == '‹' else flip(g)
    if ch == '%':
        c, u, v = W * .4, s * .55, b * .55
        return [box(0, 0, c, H * .56, R), cut(u, v, c - u, H * .56 - v, q), box(W - c, H * .44, W, H, R), cut(W - c + u, H * .44 + v, W - u, H - v, q), P((W * .66, 0), (W * .76, 0), (W * .36, H), (W * .26, H))]
    if ch == '$':
        y0, h = H * .1, H * .8; g = [(v, [(x, y0 + y * h / H, r) for x, y, r in p]) for v, p in shape('S', W, H, s, b, X)]
        return g + [box(W * .5 - s * .25, 0, W * .5 + s * .25, y0 + b), box(W * .5 - s * .25, H - y0 - b, W * .5 + s * .25, H)]
    if ch == '&': return [box(W * .06, 0, W * .8, H * .55, R), box(0, H * .42, W * .88, H, R), cut(W * .06 + s, b, W * .8 - s, H * .42, q), cut(s, H * .55, W * .88 - s, H - b, q), cut(W * .8 - s, H * .29, W + 1, H * .41), box(W * .5, H * .43, W, H * .43 + b), P((W * .6, H * .5), (W * .85, H * .5), (W, H), (W * .75, H))]
    if ch == '#':
        t = s * .4; o = lambda x: P((x, 0), (x + t, 0), (x + t - W * .16, H), (x - W * .16, H))
        return [o(W * .36), o(W * .74), box(W * .06, H * .3, W, H * .3 + b * .5), box(0, H * .62, W * .94, H * .62 + b * .5)]
    if ch == 'ß': return [P((0, 0, R), (W - .3, 0, R), (W - .3, H * .53, R), (0, H * .53)), box(0, H * .3, s, H), P((s, H * .4), (W, H * .4, R), (W, H, R), (s, H)), cut(s, b, W - s, H * .4, q), cut(s, H * .53, W - s, H - b, q), cut(s, H * .3, W * .5, H + 1)]
    if ch in 'Øø': return [ring, hole, P((W * .85, 0), (W, 0), (W * .15, H), (0, H))]
    if ch in 'ÆŒ':
        c = W * .5; right = [box(c, 0, c + s, H), box(c, 0, W, b), box(c, H - b, W, H), box(c, m - b / 2, W * .97, m + b / 2)]
        if ch == 'Œ': return right + [P((0, 0, R), (c + s, 0), (c + s, H), (0, H, R)), cut(s, b, c, H - b, q)]
        return right + [P((W * .3, 0), (c + s, 0), (c + s, b), (W * .36, b), (k, H), (0, H)), box(W * .15, H * .62, c + s, H * .62 + b)]
    if ch in 'æœ':
        c = W * .5; h = s * .5
        right = [P((c - h, 0), (W, 0, R), (W, H, R), (c - h, H)), cut(c + h, b, W - s, m - b * .4, q), cut(c + h, m + b * .4, W - s, H - b, q), cut(W - s, m + b * .4, W + 1, H * .69)]
        if ch == 'œ': return right + [P((0, 0, R), (c + h, 0), (c + h, H), (0, H, R)), cut(s, b, c - h, H - b, q)]
        return right + [P((0, H * .3), (0, 0, R), (c + h, 0), (c + h, H), (c - h, H), (c - h, b, q), (s, b, q), (s, H * .3)), P((0, H * .4, R), (c, H * .4), (c, H), (0, H, R)), cut(s, H * .4 + b, c - h, H - b, q)]
    if ch == 'Ð' or ch == 'Đ': d = W * .12; return [P((d, 0), (W, 0, R), (W, H, R), (d, H)), cut(d + s, b, W - s, H - b, q), box(0, m - b * .4, W * .55, m + b * .4)]
    if ch == 'Þ': return [box(0, 0, s, H), P((0, H * .18), (W, H * .18, R), (W, H * .78, R), (0, H * .78)), cut(s, H * .18 + b, W - s, H * .78 - b, q)]
    if ch == 'þ': a = H * .2; return [box(0, 0, s, H), P((0, a), (W, a, R), (W, a + X, R), (0, a + X)), cut(s, a + b, W - s, a + X - b, q)]
    if ch == 'Ł': d = W * .15; return [box(d, 0, d + s, H), box(d, H - b, W, H), P((0, H * .5), (W * .7, H * .3), (W * .7, H * .3 + b), (0, H * .5 + b))]
    if ch == 'ł': d = W * .5 - s / 2; return [box(d, 0, d + s, H), P((0, H * .5), (W, H * .35), (W, H * .35 + b), (0, H * .5 + b))]
    return None


ACCENT = {
    '\u0300': lambda w, h: [[(0, 0), (.62, 0), (1, 1), (.55, 1)]], '\u0301': lambda w, h: [[(.38, 0), (1, 0), (.45, 1), (0, 1)]],
    '\u0302': lambda w, h: [[(.32, 0), (.68, 0), (1, 1), (.68, 1), (.5, .5), (.32, 1), (0, 1)]],
    '\u030C': lambda w, h: [[(0, 0), (.32, 0), (.5, .5), (.68, 0), (1, 0), (.68, 1), (.32, 1)]],
    '\u0308': lambda w, h: [[(0, 0), (.36, 0), (.36, 1), (0, 1)], [(.64, 0), (1, 0), (1, 1), (.64, 1)]],
    '\u0303': lambda w, h: [[(0, .4), (.3, 0), (.7, .45), (1, 0), (1, .6), (.72, 1), (.3, .55), (0, 1)]],
    '\u030A': lambda w, h: [[(0, 0, .5), (1, 0, .5), (1, 1, .5), (0, 1, .5)], None, [(.3, .3, .2), (.7, .3, .2), (.7, .7, .2), (.3, .7, .2)]],
}


def ink(a):
    """the edges of what is drawn, to a part of a dot"""
    def ends(v):
        i = np.nonzero(v > .06)[0]; return (i[0] + 1 - min(1, v[i[0]]), i[-1] + min(1, v[i[-1]])) if len(i) else (0, len(v))
    x0, x1 = ends(a.max(0)); y0, y1 = ends(a.max(1)); return x0, y0, x1, y1


def corners(p, n=7):
    out = []
    for i, (x, y, r) in enumerate(p):
        c = np.array((x, y)); u = np.array(p[i - 1][:2]) - c; v = np.array(p[(i + 1) % len(p)][:2]) - c; lu, lv = np.hypot(*u), np.hypot(*v)
        r = min(max(r, 0), lu * .5, lv * .5)
        if r <= .02: out.append(c); continue
        a, d = c + u / lu * r, c + v / lv * r
        out += [(1 - t) ** 2 * a + 2 * (1 - t) * t * c + t * t * d for t in np.linspace(0, 1, n)]
    return np.array(out)


def paint(g, w, h, up, fine=4):
    k = up * fine; m = np.zeros((h * k, w * k), np.uint8)
    for v, p in g: cv2.fillPoly(m, [np.round((corners(p) * k - .5) * 16).astype(np.int32)], int(v), shift=4)
    return cv2.resize(m.astype(np.float32), (w * up, h * up), interpolation=cv2.INTER_AREA)


def crossed(p):
    """does the outline cross itself"""
    q = np.array([c[:2] for c in p]); n = len(q)
    side = lambda a, b, c: (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    for i in range(n):
        for j in range(i + 2, n if i else n - 1):
            a, b, c, d = q[i], q[(i + 1) % n], q[j], q[(j + 1) % n]
            if side(a, b, c) * side(a, b, d) < -1e-6 and side(c, d, a) * side(c, d, b) < -1e-6: return True
    return False


def fit(g, a, hold=1):
    """the corners of g moved so that it looks like a; lines that were in line stay in line"""
    h, w = a.shape; keys = {}
    def key(kind, v): return keys.setdefault((kind, round(v / .04)), (len(keys), v))[0]
    ref = [(v, [(key('x', x), key('y', y), key('r', r) if r > .02 else -1) for x, y, r in p]) for v, p in g]
    start = np.array([v for _, v in keys.values()]); firm = hold * np.array([.05 if k[0] == 'r' else .025 for k in keys])
    build = lambda z: [(v, [(z[i], z[j], z[r] if r >= 0 else 0) for i, j, r in p]) for v, p in ref]
    err = lambda z: np.concatenate([(paint(build(z), w, h, 1, FINE) - a).ravel(), (z - start) * firm])
    z = start
    for step in (.25, .1): z = least_squares(err, z, method='trf', diff_step=None, jac=lambda q, s=step: np.stack([(err(q + s * o) - err(q - s * o)) / (2 * s) for o in np.eye(len(q))], 1), max_nfev=14).x
    if hold < 60 and any(crossed(p) and not crossed(o) for (_, p), (_, o) in zip(build(z), g)): return fit(g, a, hold * 4)
    g = build(z); return g, float(np.sqrt(np.mean((paint(g, w, h, 1, FINE) - a) ** 2)))


def make(ch, f, a, X, cap):
    s, b = STROKE[f]; x0, y0, x1, y1 = ink(a); move = lambda g, x, y: [(v, [(px + x, py + y, r) for px, py, r in p]) for v, p in g]
    n = unicodedata.normalize('NFD', ch); base = n[0]
    if len(n) == 2 and n[1] in ACCENT or ch in 'Çç':
        if ch in 'Çç':
            H = cap if ch == 'Ç' else X; W = x1 - x0; g = shape(base, W, H, s, b, X); t = y0 + H; o = x0 + W * .3; h = y1 - t
            return move(g, x0, y0) + [(1, [(o + W * .1, t - .3, 0), (o + W * .3, t - .3, 0), (o + W * .36, t + h * .5, 0), (o + W * .3, y1, 0), (o, y1, 0), (o, y1 - h * .4, 0), (o + W * .16, y1 - h * .45, 0)])]
        base = 'ı' if base == 'i' else base; H = min(cap if base.isupper() else X, y1 - y0 - 1.5)
        low = y1 if base != 'y' else y1; H = H if base != 'y' else y1 - y0 - (cap - X) * .95
        rows = a[:max(1, int(low - H + .3))]; ax0, ay0, ax1, ay1 = ink(rows) if rows.max() > .1 else (x0, y0, x1, y0 + 2); bx0, _, bx1, _ = ink(a[int(low - H + 1):])
        g = shape(base, bx1 - bx0, H, s, b, X)
        if not g: return None
        ay1 = min(ay1, low - H - .3); out, v = move(g, bx0, low - H), 1
        for p in ACCENT[n[1]](ax1 - ax0, ay1 - ay0):
            if p is None: v = 0; continue
            out.append((v, [(ax0 + q[0] * (ax1 - ax0), ay0 + q[1] * (ay1 - ay0), (q[2] if len(q) > 2 else 0) * (ay1 - ay0)) for q in p]))
        return out
    g = shape(ch, x1 - x0, y1 - y0, s, b, X); return g and move(g, x0, y0)


CAPS, SMALL, UPPER, LOWER = 'ABCDEFGHIJKLMNOPRSTUVWXYZ0123456789ß', 'acemnorsuvwxzæœ', 'bdfhkl', 'gpqy'


def stand(g, ch, y0, lines):
    """g with its edges on the lines of its font: every letter was fitted alone, so they stood up to 3/8 of a dot higher or lower
    than their neighbours, and a line of text looked wavy when it was drawn large. lines: top of the capitals, of the small letters,
    of b d f h k l, and the foot of all; y0: where the letter's picture begins, counted as they are"""
    n = unicodedata.normalize('NFD', ch); base = n[0] if len(n) == 2 else ch
    cap, x, up, foot = lines; ys = [y for _, p in g for _, y, _ in p]
    if base in CAPS: to = [cap, foot]
    elif base in SMALL: to = [x, foot]
    elif base in UPPER: to = [up, foot]
    elif base == 'Q': to = [cap, None]
    elif base in LOWER: to = [x, None]
    elif base in 'it': to = [None, foot]
    else: return g
    if len(n) == 2: to[0] = None  # the accent stays where it is
    if ch in 'Çç': to[1] = None
    a, b = min(ys), max(ys); c, d = (a if to[0] is None else to[0] - y0), (b if to[1] is None else to[1] - y0)
    if abs(c - a) > .7 or abs(d - b) > .7: print('  far from its line:', ascii(ch), round(c - a, 2), round(d - b, 2)); return g
    return [(v, [(px, c + (y - a) * (d - c) / (b - a), r) for px, y, r in p]) for v, p in g]


START = {}  # where each letter's picture begins, from the line the letters stand on


def load(folder):
    sheets = {k: np.asarray(Image.open(f'{folder}/t{v}.png').convert('RGBA'))[..., 3].astype(np.float32) / 255 for k, v in SHEET.items()}
    glyphs = {}
    for l in open(folder + '/glyphs.txt'):
        p = l.split('glyph ')[1].split(); glyphs[int(p[0]), chr(int(p[1], 16))] = (p[2], *map(int, p[3:7])); START[int(p[0]), chr(int(p[1], 16))] = int(p[12])
    return sheets, glyphs


def font(args):
    f, folder = args; sheets, glyphs = load(folder); cut = lambda c: (lambda t, x0, y0, x1, y1: sheets[t][y0:y1, x0:x1])(*glyphs[f, c])
    tall = lambda c: (lambda q: q[3] - q[1])(ink(cut(c))); X, cap = tall('x'), tall('H'); out = []
    done = []
    for (k, c), where in glyphs.items():
        if k != f: continue
        a = cut(c); g = a.size and a.max() > .1 and make(c, f, a, X, cap)
        if not g: out.append((f, c, where, None, 1)); continue
        done.append((c, where, a, *fit(g, a)))
    def line(chars, edge):  # the middle one of theirs
        return float(np.median([START[f, c] + edge(y for _, p in g for _, y, _ in p) for c, _, _, g, _ in done if c in chars]))
    lines = line('BDEFHIKLMNPRTXZ', min), line('mnruvwxz', min), line('bdhkl', min), line('BDEFHIKLMNPRTXZ', max)
    print('font', f, 'lines', [round(v, 3) for v in lines])
    for c, where, a, g, e in done: out.append((f, c, where, paint(stand(g, c, START[f, c], lines), a.shape[1], a.shape[0], UP), e))
    return out


if __name__ == '__main__':
    from multiprocessing import Pool
    with Pool(3) as p: done = sum(p.map(font, [(f, sys.argv[1]) for f in (0, 1, 2)]), [])
    big = {k: np.zeros((128 * UP, 128 * UP), np.float32) for k in SHEET}; LIMIT = .13
    for f, c, (t, x0, y0, x1, y1), m, e in done:
        if m is not None and e < LIMIT: big[t][y0 * UP:y1 * UP, x0 * UP:x1 * UP] = m
    for k, m in big.items(): Image.fromarray((m * 255 + .5).astype(np.uint8)).save(f'{sys.argv[2]}/{SHEET[k]}.png', optimize=True)
    for f in (0, 1, 2):
        q = [x for x in done if x[0] == f]; ok = [x for x in q if x[3] is not None and x[4] < LIMIT]
        print('font', f, len(ok), 'of', len(q), 'drawn, mean fault %.3f' % np.mean([x[4] for x in ok]))
        print('  too far off:', ' '.join('%s %.2f' % (ascii(x[1]), x[4]) for x in q if x[3] is not None and x[4] >= LIMIT)); print('  not drawn:', ' '.join(ascii(x[1])[1:-1] for x in q if x[3] is None))
