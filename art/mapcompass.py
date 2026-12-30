"""The compass of the map, drawn new after the original's: python mapcompass.py  writes art/hud/mapcompass.png
Numbers are dots of a picture of the original's map at 1280x720, from the middle of the compass; the letters are words (ownmap.h).
The emblem in the middle is the line art of the main menu (gamelogo.json, see docs/CREDITS.md); its place and size
are fitted to the original's by calculation (four maps, smallest difference)."""
import json, os
import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
N, SS, HALF = 512, 4, 32  # dots of the picture, drawn that much larger, it reaches so far from the middle
Z = N * SS / (2 * HALF)
TIP, NOTCH, OUT, IN = 30.2, 6.3, 23.6, 20.7
LIGHT, DARK, RING, SOLID = 192, 160, 166, .44  # how light each side of a point is, and how much of the map they cover


def mask(polys):
    im = Image.new('L', (N * SS, N * SS))
    d = ImageDraw.Draw(im)
    for hole, p in polys: d.polygon([((x + HALF) * Z, (y + HALF) * Z) for x, y in p], fill=0 if hole else 255)
    return np.asarray(im) > 0


y, x = (np.mgrid[0:N * SS, 0:N * SS].astype(np.float32) + .5) / Z - HALF
r = np.hypot(x, y)
ring = (r < OUT) & (r > IN)
a, b = np.abs(x), np.abs(y)
up = a * (TIP - NOTCH) + b * NOTCH < TIP * NOTCH  # the points up and down, then the ones to the sides
side = b * (TIP - NOTCH) + a * NOTCH < TIP * NOTCH
tall = b >= a
star = (tall & up) | (~tall & side)
lit = np.where(tall, x < 0, y < 0)  # the light comes from the upper left
soft = np.clip(1 - np.where(tall, a, b) / NOTCH, 0, 1)  # strongest at the ridge
tone = np.where(star, np.where(lit, RING + (LIGHT - RING) * soft, RING - (RING - DARK) * soft), RING)
emblem = json.load(open(HERE + '/gamelogo.json'))['emblem']
pts = np.array([q for _, p in emblem for q in p])
lo, hi = pts.min(0), pts.max(0)
k = 20.25 / (hi - lo)[0]
mid = (lo + hi) / 2
cut = mask([(h, [((u - mid[0]) * k + 1, (v - mid[1]) * k * 1.025 - 2) for u, v in p]) for h, p in emblem])
cover = np.where(star | ring, 1., 0.) * SOLID
tone = np.where(cut & star, 30, tone)
cover = np.where(cut & star, .18, cover)
q = np.stack([tone * f * cover for f in (.985, 1.01, .985)] + [cover * 255], 2)  # with the alpha, for the smaller size
q = q.reshape(N, SS, N, SS, 4).mean((1, 3))
al = q[..., 3:] / 255
q[..., :3] = np.where(al > 0, q[..., :3] / np.maximum(al, 1e-6), RING)
Image.fromarray(np.clip(q, 0, 255).round().astype(np.uint8)).save(HERE + '/hud/mapcompass.png', optimize=True)
