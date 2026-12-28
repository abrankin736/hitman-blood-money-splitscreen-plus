"""The lettering in scopes and binoculars, drawn new (draft approved on 28 December): python scopeletters.py
  scope-word.png, scope-digits.png: "Dist.", "Zoom" and the digits in scopes and binoculars, white on black as the game adds them to
      the picture; the outlines were traced from its own, dot by dot."""
import math, os, sys
import cv2, numpy as np
from PIL import Image, ImageDraw, ImageFilter

cv2.setNumThreads(1)
OUT = os.path.dirname(os.path.abspath(__file__)) + '/hud/'


def word(z):  # "Dist. Zoom"
    q = Image.new('L', (256 * z, 64 * z))
    d = ImageDraw.Draw(q)
    poly = lambda pts, c=255: d.polygon([(x * z, y * z) for x, y in pts], fill=c)
    oval = lambda x, y, a, b, c=255: d.ellipse(((x - a) * z, (y - b) * z, (x + a) * z, (y + b) * z), fill=c)

    def bow(*p, n=24):
        t, p = np.linspace(0, 1, n)[:, None], np.array(p, float)
        return list(map(tuple, (1 - t) ** 3 * p[0] + 3 * (1 - t) ** 2 * t * p[1] + 3 * (1 - t) * t * t * p[2] + t ** 3 * p[3]))

    def stem(x0, x1, y0, y1, s=1.3, h=2.6):
        right = [(s, 0), (s, .8), (.3, h), (0, h + 2)]
        side = [(x1 + a, y0 + b) for a, b in right] + [(x1 + a, y1 - b) for a, b in right[::-1]]
        poly(side + [(x0 + x1 - x, y) for x, y in side[::-1]])

    poly([(3, 12)] + bow((15, 12), (22.5, 12), (25, 20.5), (25, 32)) + bow((25, 32), (25, 43.5), (22.5, 51.8), (15, 51.8)) +
         [(3, 51.8), (3, 51), (4.1, 48.6), (4.1, 15.2), (3, 12.8)])
    poly([(8.1, 18.4)] + bow((15, 18.4), (19.3, 18.4), (20.6, 24), (20.6, 32)) + bow((20.6, 32), (20.6, 40), (19.3, 45.3), (15, 45.3)) + [(8.1, 45.3)], 0)
    stem(28.7, 32.5, 18, 51.8)
    # S: a broad line along its middle, with upright ends
    c = (bow((45.6, 20.9), (41.6, 20.4), (38.2, 22.4), (38.2, 27)) + bow((38.2, 27), (38.2, 34.4), (50.2, 33.2), (50.2, 41.4)) +
         bow((50.2, 41.4), (50.2, 47.6), (46.6, 49.9), (42.2, 49.3)))
    c = [((x0 + (x1 - x0) * k / 6), y0 + (y1 - y0) * k / 6) for (x0, y0), (x1, y1) in zip(c, c[1:]) for k in range(6)]
    for i, (x, y) in enumerate(c):
        r = 2.75 + .35 * math.sin(math.pi * i / len(c))
        oval(x, y, r * .88, r)
    poly(bow((45.6, 18.1), (47.4, 18.4), (48.8, 19.4), (50, 20.6)) + [(51.1, 19.8), (51.9, 21), (50.7, 29.3)] + bow((49.8, 29.3), (49, 26.4), (47.4, 24.2), (45, 23.6)))
    poly(bow((42.6, 52.1), (40.6, 51.9), (39.2, 51), (38.2, 49.8)) + [(36.9, 50.6), (36, 49.5), (37.1, 41.3)] + bow((38, 41.3), (38.6, 44.4), (40.2, 46.3), (42.6, 46.6)))
    poly([(53.2, 16.4), (54.4, 18.1), (69, 18.1), (70, 16.4), (70, 27), (69, 25.6), (64.2, 24.6), (59.4, 24.6), (54.4, 25.6), (53.2, 27)])
    stem(59.4, 64, 19, 51.8, 1.2)
    poly([(57, 18.4), (66.4, 18.4), (66.4, 24.6), (64.6, 25.4), (64, 27), (64, 30), (59.4, 30), (59.4, 27), (58.8, 25.4), (57, 24.6)])
    oval(75.2, 47.3, 2.5, 4.5)
    poly([(88.2, 10.2), (89.6, 12), (107, 12), (107, 14), (95.2, 45.4), (105.6, 45.4), (107.2, 44), (107.2, 53.6), (105.8, 51.8), (88.2, 51.8),
          (88.2, 49.8), (100, 18.4), (89.6, 18.4), (88.2, 20.6)])
    for x in (119.3, 140.7): oval(x, 35.1, 9.9, 17.6), oval(x, 35.1, 5.9, 11.3, 0)
    poly([(153, 18), (160, 18), (163.9, 37.6), (168.2, 18), (175, 18), (175, 19), (174.1, 21), (174.1, 48.8), (175, 51), (175, 51.8), (168.9, 51.8),
          (168.9, 51), (169.8, 48.8), (169.8, 32), (164.6, 51.8), (163, 51.8), (157.6, 32), (157.6, 48.8), (158.5, 51), (158.5, 51.8), (153, 51.8),
          (153, 51), (153.9, 48.8), (153.9, 21), (153, 19)])
    return q


def digit(c, z):  # 12 x 24 dots: thin above, thicker sides below
    q = Image.new('L', (13 * z, 26 * z))
    d = ImageDraw.Draw(q)
    t, b, m = 2.3, 21.6, 11.6
    tl, tr, bl, br = (1, t, 2.9, m + 1), (9.4, t, 11.3, m + 1), (1, m - .9, 4.1, b), (8.2, m - .9, 11.3, b)
    top, mid, low = (1.6, 1.4, 10.7, 3.3), (2, m - .9, 10.3, m + 1), (1.6, 20.7, 10.7, 22.7)
    left = (1, 19, 2.6, b)
    parts = [(tl, tr, bl, br, top, low), ((4.2, 1.4, 6.9, 3.3), (5.2, 2, 6.9, 11), (4, 10.6, 7.4, 22.7)), (top, tr, mid, bl, low, (9.2, 19, 11.3, b)),
             (top, tr, (4.4, m - .9, 10.3, m + 1), br, low, (1, t, 2.6, 5.2), left), ((2, 1.4, 4, 15), (2.6, 14, 9, 16), (7.4, 10, 10.8, 22.7)),
             (top, tl, mid, br, low, left), (top, tl, mid, bl, br, low, (9.4, t, 11.3, 5)), ((1, 1.4, 9, 3.3), (7.6, 2, 9.4, 9), (5.8, 10, 9.2, 22.7)),
             (tl, tr, top, mid, bl, br, low), (tl, tr, top, mid, (7.9, m - .9, 11.3, 22.7))]
    for r in parts[c]: d.rectangle([v * z for v in r], fill=255)
    if c == 0: d.line([(9.8 * z, 4.4 * z), (2.6 * z, 11.4 * z)], fill=255, width=round(1.7 * z))
    if c == 7: d.polygon([(x * z, y * z) for x, y in ((7.6, 8), (9.4, 8), (9.2, 10.4), (5.8, 10.4))], fill=255)
    q = np.asarray(q.filter(ImageFilter.GaussianBlur(.42 * z)), np.float32)  # corners a little rounded
    return Image.fromarray(np.clip((q - 127) * 3 + 127, 0, 255).astype(np.uint8))


def letters():
    solid = lambda q: Image.merge('RGB', (q, q, q))
    solid(word(16).resize((1024, 256), Image.LANCZOS)).save(OUT + 'scope-word.png', optimize=True)
    row = Image.new('L', (256 * 16, 32 * 16))
    # where the middle of each stands on the original's sheet, and how wide it is there
    for k, (x0, x1) in enumerate(((6, 16), (34, 37), (55, 65), (82, 91), (108, 116), (133, 142), (159, 169), (186, 193), (210, 220), (237, 246))):
        q = digit(k, 16)
        box = q.getbbox()
        row.paste(q, (round((x0 + x1 + 1) / 2 * 16 - (box[0] + box[2]) / 2), round(16.4 * 16 - (box[1] + box[3]) / 2)))
    solid(row.resize((1024, 128), Image.LANCZOS)).save(OUT + 'scope-digits.png', optimize=True)


if __name__ == '__main__': letters()
