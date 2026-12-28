"""The lettering of the loading screen (titles of the missions, names of the targets), drawn new.

The game has each line as a picture. As for the menus (letters.py) every letter is given as corners, which are moved until the letter
is as close to the original as possible; then it is set where the original's stands. Only the originals' measures are used, nothing of
their pictures is in what comes out.

title.py <test copy of the game>    writes art/hud/title.png (all letters, 4 dots for each of the game's) and src/loadtext.inc"""
import os, pickle, sys, zipfile
import cv2, numpy as np
from PIL import Image
from scipy import ndimage
import letters as L

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, HERE + '/tools')
UP, WIDE = 4, 1024
L.STROKE[9] = (11.2, 7.9)
TEXT = {
    'M00': ('DEATH OF A SHOWMAN', 'JOSEPH CLARENCE'), 'M01': ('A VINTAGE YEAR', 'MANUEL DELGADO', 'DON FERNANDO DELGADO'),
    'M02': ('YOU BETTER WATCH OUT...', 'CHAD BINGHAM', '?', 'LORNE DE HAVILLAND'), 'M03': ('CURTAINS DOWN', 'RICHARD DELAHUNT', 'ALVARO D’ALVADE'),
    'M04': ('FLATLINE', 'AGENT SMITH'), 'M05': ('A NEW LIFE', 'VINNIE ‘SLUGGER’ SINISTRA'),
    'M06': ('THE MURDER OF CROWS', 'MARK PURAYAH II', 'ANGELINA MASON', 'RAYMOND KULINSKY'), 'M08': ('DEATH ON THE MISSISSIPPI', 'SKIP MULDOON'),
    'M09': ('...TILL DEATH DO US PART', '‘PAPPY’ LEBLANC', 'BUDDY MULDOON'),
    'M10': ('A HOUSE OF CARDS', 'TARIQ ABDUL LATEEF', 'MOHAMMAD BIN FAISAL AL-KHALIFA', 'HENDRIK SCHMUTZ'),
    'M11': ('A DANCE WITH THE DEVIL', 'ANTHONY MARTINEZ', 'VAANA KETLYN'), 'M12': ('AMENDMENT XXV', 'DANIEL MORRIS', 'MARK PARCHEZZI III'),
    'M13': ('REQUIEM',), 'hideout': ('HIDEOUT',)
}
plain = L.shape


def shape(ch, W, H, s, b, X):  # where this lettering differs from that of the menus: holes with square corners on the left, K
    R, q, m, k = s * .95, s * .4, H * .5, s * 1.04
    P = lambda v, *p: (v, [(*a, 0) if len(a) == 2 else a for a in p])
    hole = lambda y0, y1, d=0: P(0, (s, y0), (W - s, y0, q + d), (W - s, y1, q + d), (s, y1))
    if ch == 'D': return [P(1, (0, 0), (W, 0, R), (W, H, R), (0, H)), hole(b, H - b)]
    if ch == 'P': return [P(1, (0, 0), (W, 0, R), (W, H * .7, R), (s, H * .7), (s, H), (0, H)), hole(b, H * .7 - b)]
    if ch == 'B':
        low = lambda y0, y1, r: P(0, (s, y0), (W - s, y0, r), (W - s, y1, r), (s, y1))
        return [P(1, (0, 0), (W - .3, 0, R), (W - .3, H * .475, R * .75), (0, H * .475)), P(1, (0, H * .47), (W, H * .47, R * .8), (W, H, R * 1.05), (0, H)), low(b, m - b * .55, s * .22), low(m + b * .45, H - b, s * .25)]
    if ch == 'R': return [P(1, (0, 0), (W, 0, R), (W, H * .57, R * .9), (0, H * .57)), P(1, (0, H * .5), (W - .3, H * .51, R * .9), (W - .3, H), (W - s, H), (W - s, H * .62, q), (s, H * .62), (s, H), (0, H)), hole(b, H * .5 - b * .2)]
    if ch == 'Q':  # the tail is a bar that begins in the hole
        w, h = W * .956, H * .975
        return [P(1, (0, 0, R), (w, 0, R), (w, h, R), (0, h, R)), P(0, (s, b, q), (w - s, b, q), (w - s, h - b, q), (s, h - b, q)), P(1, (W * .43, H * .63), (W * .51, H * .555), (W, H * .925), (W * .89, H))]
    if ch in '‘’':
        g = P(1, (0, 0), (W, 0), (W, H * .74, W * .45), (W * .6, H * .95, W * .3), (W * .08, H), (0, H * .82), (W * .36, H * .72, W * .22), (W * .44, H * .5), (0, H * .5))
        return [g if ch == '’' else (1, [(W - x, H - y, r) for x, y, r in g[1]])]
    if ch == 'K': return [P(1, (0, 0), (s, 0), (s, H), (0, H)), P(1, (s - 1, H * .44), (s, H * .42), (W - k * 1.1, 0), (W, 0), (W * .68, H * .46), (W, H), (W - k * 1.1, H), (s, H * .61), (s - 1, H * .6))]
    return plain(ch, W, H, s, b, X)


L.shape = shape
L.corners.__defaults__ = (16,)  # smooth curves at this size


def pictures(game, scene):  # name -> [(texture, x, y)], the textures as pictures, order of drawing
    from loading import tile
    import struct
    z = zipfile.ZipFile(f'{game}/Scenes/{scene}/Loader_Sequence.ZIP'); g = lambda e: z.read([n for n in z.namelist() if n.upper().endswith(e)][0])
    p, t = g('.PRM'), g('.TEX'); i = p.find(b'\0', p.find(b'<Loader')); i = (i + 4) & ~3; n = struct.unpack_from('<I', p, i)[0]; i += 4
    for _ in range(n):
        e = p.find(b'\0', i); name = p[i:e].decode('latin1'); i += (e - i + 4) & ~3; at, cnt = struct.unpack_from('<II', p, i)
        mats = struct.unpack_from(f'<{cnt}I', p, i + 8); i += 8 + 4 * cnt; o = np.zeros((768, 1024, 4), np.float32)
        for k, m in enumerate(mats):
            f = struct.unpack_from('<2f', p, at + 4 + 40 * k); im = np.asarray(tile(t, struct.unpack_from('<I', p, m + 4)[0]), np.float32); h, w = im.shape[:2]
            x, y = round(f[0] - w / 2), round(-f[1] - h / 2); o[y:y + h, x:x + w] = im
        yield name, o


def parts(a):  # the letters of a line, from left to right; what stands above each other is one
    lab, _ = ndimage.label(a > .45, np.ones((3, 3))); o = []
    for q in sorted((s[1].start, s[0].start, s[1].stop, s[0].stop) for s in ndimage.find_objects(lab)):
        if o and q[0] < o[-1][2] - 1: p = o.pop(); q = (p[0], min(p[1], q[1]), max(p[2], q[2]), max(p[3], q[3]))
        o.append(q)
    return o


def one(t):
    c, a, k = t
    if k > 1: a = cv2.resize(a, None, fx=k, fy=k, interpolation=cv2.INTER_CUBIC).clip(0, 1).astype(np.float32)
    g, e = L.fit(L.make(c, 9, a, 30, 44.), a); return c, g, e, a.shape


def lines(game):
    for scene, says in TEXT.items():
        found = []
        for name, o in pictures(game, scene):
            op = o[..., 3] > 127
            if not 0 < op.sum() < 24000 or o[op][:, :3].std(0).max() > 30: continue
            r, c = np.nonzero(op.any(1))[0], np.nonzero(op.any(0))[0]
            if r[-1] - r[0] > 90: continue
            found.append((name, np.clip((o[..., 3] / 255 - .08) / .84, 0, 1), (int(c[0]), int(r[0]), int(c[-1]) + 1, int(r[-1]) + 1, int(op.sum()))))
        for t in says:  # by the number of letters and, for the title, by its height
            n = len(t.replace(' ', '')); is_title = t == says[0]
            fit = [f for f in found if len(parts(f[1])) == n and (f[2][3] - f[2][1] > 40) == is_title]
            assert len(fit) == 1 or fit[0][0] < fit[1][0], (scene, t, [f[0] for f in fit])
            yield scene, t, *fit[0]; found.remove(next(f for f in found if f is fit[0]))


if __name__ == '__main__':
    from multiprocessing import Pool
    best, table = {}, []
    for scene, t, name, a, key in lines(sys.argv[1]):
        row = []
        for c, (x0, y0, x1, y1) in zip(t.replace(' ', ''), parts(a)):
            q = a[y0 - 3:y1 + 3, x0 - 3:x1 + 3].copy(); i = L.ink(q); row.append((c, x0 - 3 + i[0], y0 - 3 + i[1], i[2] - i[0], i[3] - i[1])); tall = key[3] - key[1] > 40
            if c not in best or tall > best[c][1]: best[c] = q, tall
        table.append((scene, t, key, row)); print(scene, name, t)
    with Pool(3) as p: done = sorted(p.map(one, [(c, q, 1 if tall else 2) for c, (q, tall) in best.items()], 1))
    print(' '.join('%s %.3f' % (ascii(c), e) for c, _, e, _ in sorted(done, key=lambda d: -d[2])))
    sheet, place, x, y, high = np.zeros((WIDE, WIDE), np.float32), {}, 8, 8, 0
    for c, g, _, (h, w) in sorted(done, key=lambda d: -d[3][0]):
        pts = np.concatenate([L.corners(p) for v, p in g if v]); x0, y0 = pts.min(0); x1, y1 = pts.max(0); cw, ch = int(np.ceil((x1 - x0) * UP)), int(np.ceil((y1 - y0) * UP))
        if x + cw + 8 > WIDE: x, y, high = 8, y + high + 16, 0
        m = L.paint([(v, [(a - x0, b - y0, r) for a, b, r in p]) for v, p in g], cw // UP + 1, ch // UP + 1, UP, 8)
        sheet[y:y + ch, x:x + cw] = m[:ch, :cw]; place[c] = (x, y, (x1 - x0) * UP, (y1 - y0) * UP); x += cw + 16; high = max(high, ch)
    out = np.full((WIDE, WIDE, 4), 255, np.uint8); out[..., 3] = sheet * 255 + .5; Image.fromarray(out[:y + high + 8 + (-(y + high + 8)) % 4]).save(HERE + '/art/hud/title.png', optimize=True)
    order = list(place); s = ['// written by art/title.py: the lettering of the loading screen', 'static const float LOADSHEET[][4] = {  // where each letter is in art/hud/title.png: x, y, width, height']
    s += ['    { %d, %d, %.2ff, %.2ff },  // %s' % (*place[c], c if c.isascii() else 'U+%04X' % ord(c)) for c in order]
    s += ['};', '', 'struct LoadLetter {', '    unsigned char is;', '    float x, y, w, h;  // in the dots of the picture', '};', '', 'static const LoadLetter LOADLETTERS[] = {']
    first = []
    for scene, t, key, row in table:
        first.append(sum(len(r[3]) for r in table[:len(first)])); s.append('    // ' + t.encode('ascii', 'replace').decode())
        for k in range(0, len(row), 4): s.append('    ' + ' '.join('{ %d, %.2ff, %.2ff, %.2ff, %.2ff },' % (order.index(c), *v) for c, *v in row[k:k + 4]))
    s += ['};', '', 'static const struct {', '    int x0, y0, x1, y1, dots;  // what the picture of the game holds: by this it is known', '    int first, n;', '} LOADLINES[] = {']
    s += ['    { %d, %d, %d, %d, %d, %d, %d },' % (*key, f, len(row)) for f, (_, _, key, row) in zip(first, table)] + ['};', '']
    open(HERE + '/src/loadtext.inc', 'w', encoding='utf-8', newline='').write('\n'.join(s))
