"""The metal parts of a column of upgrades on the loadout page, in the look of the original's page for upgrades: python column.py
Cut out of our own drawing of that page (load.py), one picture: art/signs/column.png. Places: src/loadout.h, LC_..."""
import os
import subprocess
import sys
import tempfile
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
S = 6  # dots for each unit of the original's 640x480; the page of ours counts 1.5 to a unit
page = os.path.join(tempfile.gettempdir(), 'column_page.png')
subprocess.run([sys.executable, os.path.join(HERE, 'load.py'), 'upgrade', str(640 * S), str(480 * S), page], check=True)
P = np.asarray(Image.open(page).convert('RGB')).astype(np.float32)
os.remove(page)
out = np.zeros((1024, 1024, 4), np.float32)


def rounded(w, h, r, soft=1.0):  # how much of each dot is inside
    y, x = np.mgrid[0:h, 0:w] + .5
    dx, dy = np.abs(x - w / 2) - w / 2 + r, np.abs(y - h / 2) - h / 2 + r
    d = np.minimum(np.maximum(dx, dy), 0) + np.hypot(np.maximum(dx, 0), np.maximum(dy, 0)) - r
    return np.clip(.5 - d / soft, 0, 1)


def frame(x0, y0, x1, y1, at):  # its four corners, 40 units each, pushed together
    c = 40 * S
    a, b, u, v = [int(round(k * S)) for k in (x0 - 1, x1 + 1, y0 - 1, y1 + 1)]
    q = np.concatenate([np.concatenate([P[u:u + c, a:a + c], P[u:u + c, b - c:b]], 1),
                        np.concatenate([P[v - c:v, a:a + c], P[v - c:v, b - c:b]], 1)], 0)
    out[0:2 * c, at:at + 2 * c, :3] = q
    out[0:2 * c, at:at + 2 * c, 3] = rounded(2 * c, 2 * c, 6 * S) * 255
    out[7 * S:2 * c - 7 * S, at + 7 * S:at + 2 * c - 7 * S, :3] = 0
    a, b = 33 * S, 2 * c - 33 * S  # between the thick corners it is one unit thinner
    for k in (slice(0, S), slice(2 * c - S, 2 * c)):
        out[k, at + a:at + b, 3] = 0
        out[a:b, at + k.start:at + k.stop, 3] = 0


frame(83, 106, 558, 240, 0)
frame(45, 253, 596, 398, 512)
bar = P[417 * S:441 * S, 250 * S:330 * S]
out[512:512 + bar.shape[0], :bar.shape[1], :3] = bar.mean(1, keepdims=True) * .6 + bar * .4
out[512:512 + bar.shape[0], :bar.shape[1], 3] = 255
# the row that is chosen: the original's white frame round a sign, made long
h, w = 120, 480
y, x = np.mgrid[0:h, 0:w] + .5
edge = np.minimum(np.minimum(x, w - x), np.minimum(y, h - y))
near = np.minimum(x, w - x) < 44
light = np.interp(y, [0, h], [58, 34]) + 26 * np.exp(-((y - h * .42) / 26) ** 2)
line = np.interp(edge, [0, 3, 6, 9, 12], [150, 245, 225, 120, 0])
thick = np.interp(edge, [0, 4, 10, 14, 16], [170, 255, 235, 120, 0])
k = np.where(near, thick, line)
c = np.maximum(light, k)
out[512:512 + h, 512:512 + w, :3] = np.stack([c * .985, c, c], 2)
out[512:512 + h, 512:512 + w, 3] = rounded(w, h, 9) * 255
# the black plate for a name
out[672:776, 0:160, 3] = rounded(160, 104, 24) * 255
# pyramids, six by six, going on over their edges
N, px = 6, 48
g = np.arange(N * px + 32) - 16 + .5
u, v = np.meshgrid((g / px) % 1 - .5, (g / px) % 1 - .5)
e = np.clip((np.abs(v) - np.abs(u)) * px + .5, 0, 1)
t = np.where(v < 0, 1.68, .36) * e + np.where(u < 0, 1.22, .74) * (1 - e)
t = t * (1 - .5 * np.clip((np.maximum(np.abs(u), np.abs(v)) - .47) / .03, 0, 1)) * 26
n = len(g)
out[672:672 + n, 512:512 + n] = np.stack([t * .94, t, t * 1.05, np.full_like(t, 255)], 2)
Image.fromarray(np.clip(out + .5, 0, 255).astype(np.uint8), 'RGBA').save(os.path.join(HERE, 'signs', 'column.png'), optimize=True)
