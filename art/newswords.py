"""The words beside the newspaper after a mission (draft approved on 28 December): that page has no letters of the menus, so they come
as a picture, written with our own letters (art/letters).
python newswords.py <glyphs.txt, see letters.py>   writes hud/news-words.png and prints where each word is (news.h)"""
import os, sys
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__)) + '/'
SHEET = {'9F6': 502, '9F7': 503, '9F8': 504, '9F9': 505, '9FA': 506, '9FB': 507, '9FC': 508, '9FD': 509, '9FE': 510}
UP, DOT, ROW = 8, 6, 14  # dots of the letters' pictures and of this one for each of the font, and the height of a line
LINES = (('PRESS', 'TO CONTINUE'), ('MOVE', 'ZOOM', 'ENTER'), ('DRAG', 'WHEEL'))

cells, sheets = {}, {k: np.asarray(Image.open(f'{HERE}letters/{v}.png')) for k, v in SHEET.items()}
for l in open(sys.argv[1]):
    p = l.split('glyph ')[1].split()
    if p[0] == '1': cells[chr(int(p[1], 16))] = (p[2], *map(int, p[3:7]))

out = Image.new('L', (1024, 256))
for r, words in enumerate(LINES):
    at = 2.0
    for word in words:
        x = at
        for ch in word:
            if ch == ' ': x += 5; continue
            t, x0, y0, x1, y1 = cells[ch]
            q = sheets[t][y0 * UP:y1 * UP, x0 * UP:x1 * UP]
            c, l = np.flatnonzero((q > 127).any(0)), np.flatnonzero((q > 127).any(1))
            q = Image.fromarray(q[l[0]:l[-1] + 1, c[0]:c[-1] + 1])
            w, h = q.width / UP, q.height / UP
            q = q.resize((round(w * DOT), round(h * DOT)), Image.LANCZOS)
            out.paste(q, (round(x * DOT), round((r * ROW + ROW - 1 - h) * DOT)))  # they all stand on the same line
            x += w + 1.1
        print('%-12s row %d x %.1f width %.1f, letters %.1f high' % (word, r, at, x - 1.1 - at, h))
        at = np.ceil(x + 4)
white = Image.new('L', out.size, 255)
Image.merge('RGBA', (white, white, white, out)).save(HERE + 'hud/news-words.png', optimize=True)
