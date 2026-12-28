"""The name of the game in the main menu, drawn new, four dots for each of the original's (512x256): art/hud/gamelogo.png.
python gamelogo.py                         draws it from gamelogo.json
python gamelogo.py trace <reference> <original> <line art>   writes gamelogo.json: outlines after a clean copy of the name, places and shades
                                           after the game's own picture. None of the three is part of the repository."""
import json, math, os, re, sys
import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.interpolate import splev, splprep
from scipy.optimize import minimize

HERE = os.path.dirname(os.path.abspath(__file__)); W, H, N, SS = 512, 256, 4, 4  # SS: finer still while drawing
K = N * SS
FONT = 'C:/Windows/Fonts/times.ttf'  # the small words


def straight(c, eps):  # an outline as few straight lines; upright and level ones exactly so
    p = cv2.approxPolyDP(c, eps, True)[:, 0].astype(float); n = len(p)
    for ax in (0, 1):
        for i in range(n):
            j = (i + 1) % n; d = abs(p[i] - p[j])
            if d[1 - ax] > 9 and d[ax] < 3.2 and d[ax] < d[1 - ax] * .06: p[i][ax] = p[j][ax] = (p[i][ax] + p[j][ax]) / 2
    return p


def curves(d):  # the outlines of an SVG path as points
    t = re.findall(r'[A-Za-z]|-?(?:\d+\.\d*|\.\d+|\d+)', d); i = 0; at = np.zeros(2); out, cur, cmd, c2 = [], [], '', None
    def num(n):
        nonlocal i; v = np.array([float(q) for q in t[i:i + n]]); i += n; return v
    while i < len(t):
        if t[i].isalpha(): cmd = t[i]; i += 1
        C, o = cmd.upper(), at if cmd.islower() else np.zeros(2)
        if C == 'Z': at = cur[0]; out.append(np.array(cur)); cur = []; c2 = None; continue
        if C == 'M': at = num(2) + o; cur = [at]; cmd = 'l' if cmd.islower() else 'L'; continue
        if not cur: cur = [at]
        if C in 'CS':
            p1 = num(2) + o if C == 'C' else at if c2 is None else 2 * at - c2; p2, p3 = num(2) + o, num(2) + o
            cur += [(1 - u) ** 3 * at + 3 * u * (1 - u) ** 2 * p1 + 3 * u * u * (1 - u) * p2 + u ** 3 * p3 for u in np.arange(1, 13) / 12]; at, c2 = p3, p2; continue
        q = num(2) + o if C == 'L' else np.array([num(1)[0] + o[0], at[1]] if C == 'H' else [at[0], num(1)[0] + o[1]]); at, c2 = q, None; cur.append(q)
    return out


def clean(p, step=2., look=8, sharp=50, trim=7, slack=.9):  # one smooth curve from corner to corner, the corners where two of them meet
    p = np.vstack([p, p[:1]]); p = p[np.r_[True, np.hypot(*np.diff(p, axis=0).T) > 1e-6]]; l = np.r_[0, np.cumsum(np.hypot(*np.diff(p, axis=0).T))]; n = int(l[-1] / step)
    u = np.linspace(0, l[-1], n, endpoint=False); q = np.stack([np.interp(u, l, p[:, 0]), np.interp(u, l, p[:, 1])], 1); a, b = q - np.roll(q, look, 0), np.roll(q, -look, 0) - q
    t = abs(np.degrees((np.arctan2(b[:, 1], b[:, 0]) - np.arctan2(a[:, 1], a[:, 0]) + math.pi) % (2 * math.pi) - math.pi))
    c = [i for i in range(n) if t[i] > sharp and t[i] == max(t[(i + d) % n] for d in range(-look * 2, look * 2 + 1))]; ways, out = [], []
    for i, k in zip(c, c[1:] + [c[0] + n]):
        g = q[np.arange(i, k + 1) % n][trim:-trim]; w, _ = splprep(g.T, s=len(g) * slack ** 2); f = lambda v, d=0: np.stack(splev(v, w, der=d), -1)
        ways.append((f(np.linspace(0, 1, max(24, len(g)))), f(0, 1) / np.hypot(*f(0, 1)), f(1, 1) / np.hypot(*f(1, 1))))
    for k, (e, _, d1) in enumerate(ways):
        f, d0, _ = ways[(k + 1) % len(ways)]; tip = q[c[(k + 1) % len(c)]]; r = np.linalg.solve(np.array([d1, d0]).T, f[0] - e[-1]); x = e[-1] + d1 * r[0]
        out += list(e) + [x if min(r) > 0 and np.hypot(*(x - tip)) < 16 else tip]
    return np.array(out)


def laid(parts, org):  # moved, stretched and leant until they cover the emblem of the original
    Z = 8; X, Y = 195, 118; al = np.vstack(parts); o = np.vstack(org); lo, a0 = al.min(0), o.min(0); k = (o.max(0) - a0) / (al.max(0) - lo)
    def ras(ps):
        im = np.zeros((90 * Z, 125 * Z), np.uint8)
        for p in ps: cv2.fillPoly(im, [np.round((p - [X, Y]) * Z * 16).astype(np.int32)], 255, cv2.LINE_AA, 4)
        return im.astype(np.float32) / 255
    put = lambda v, p: (p - lo) @ np.array([[k[0] * (1 + v[0] / 100), v[1] / 2000], [v[2] / 2000, k[1] * (1 + v[3] / 100)]]).T + a0 + v[4:6] / 10
    want = ras(org); soft = lambda m: cv2.GaussianBlur(m, (0, 0), 3)
    r = minimize(lambda v: float(np.mean((soft(ras([put(v, p) for p in parts])) - soft(want)) ** 2) * 1e4), np.zeros(6), method='Powell', options=dict(maxiter=8, xtol=.02, ftol=1e-4))
    out = [put(r.x, p) for p in parts]; b = ras(out); print('emblem: covers %.3f of the original' % (np.minimum(b, want).sum() / np.maximum(b, want).sum())); return out


def trace(ref, org, art):
    r = np.asarray(Image.open(ref).convert('RGBA')).astype(np.float32); o = np.asarray(Image.open(org).convert('RGBA')).astype(np.float32)
    a = r[..., 3] / 255; red = (r[..., 0] > 120) & (r[..., 1] < 90) & (a > .5); out = {'letters': [], 'words': [], 'emblem': []}
    # where the clean copy lies in the original: the tall letters fill the same box
    def box(m): y, x = np.nonzero(m); return x.min(), y.min(), x.max() + 1, y.max() + 1
    big = a.copy(); big[int(r.shape[0] * .45):] = 0; ob = (o[..., :3].min(2) > 128) & (o[..., 3] > 128); ob[int(H * .47):] = 0; ob[:, 476:] = False
    b, g = box(big > .5), box(ob); sx, sy = (g[2] - g[0]) / (b[2] - b[0]), (g[3] - g[1]) / (b[3] - b[1]); at = lambda p: [[round((x - b[0]) * sx + g[0], 3), round((y - b[1]) * sy + g[1], 3)] for x, y in p]
    print('letters at', g, 'scale', round(sx, 4), round(sy, 4))
    up = 4
    def lines(m, smooth):
        q = cv2.GaussianBlur(cv2.resize(m, None, fx=up, fy=up, interpolation=cv2.INTER_CUBIC), (0, 0), smooth * up)
        c, h = cv2.findContours((q > .5).astype(np.uint8), cv2.RETR_CCOMP, cv2.CHAIN_APPROX_NONE); return [(k, h[0][i][3] >= 0) for i, k in enumerate(c) if cv2.contourArea(k) > 150 * up]
    for c, hole in lines(big, .7): out['letters'].append([hole, at(straight(c, 1.5 * up) / up)])
    low = a.copy(); low[:int(r.shape[0] * .24)] = 0; low[red] = 0; mid = r.shape[1] // 2; low[:, :mid - 260] = 0; low[:, mid + 260:] = 0
    n_, lab, st, _ = cv2.connectedComponentsWithStats((low > .5).astype(np.uint8))
    for i in range(1, n_):  # what hangs down from the tall letters is not the emblem
        if st[i][1] <= int(r.shape[0] * .24) + 1 or st[i][4] < 60: low[lab == i] = 0
    for c, hole in lines(low, .8): out['emblem'].append(np.array(at(c[:, 0].astype(float) / up)))
    parts = [clean(p) for d in re.findall(r'<path[^>]* d="([^"]+)"', open(art).read()) for p in curves(d)]  # the emblem after clean line art
    out['emblem'] = [[False, [[round(float(x), 3), round(float(y), 3)] for x, y in p]] for p in laid(parts, out['emblem'])]
    n_, lab, st, _ = cv2.connectedComponentsWithStats(cv2.dilate(red.astype(np.uint8), np.ones((3, 3)))); q = sorted([s for s in st[1:] if s[4] > 200], key=lambda s: s[0]); print(len(q), 'small letters')
    for t, s in zip('BLOODMONEY', q): p = at([(s[0] + 1, s[1] + 1), (s[0] + s[2] - 1, s[1] + s[3] - 1)]); out['words'].append([t, *p[0], *p[1]])
    # the metal: coarse shades of the original, without its grain
    m = (o[..., 3] > 200) & (o[..., 0] > o[..., 2] + 18) & (o[..., 1] > 60); x0, y0, x1, y1 = box(m); gx, gy = 25, 17; grid = []
    yy, xx = np.nonzero(m); v = o[..., :3][m]
    for j in range(gy):
        for i in range(gx):
            w = np.exp(-(((xx - x0 - (x1 - x0) * i / (gx - 1)) / 2.6) ** 2 + ((yy - y0 - (y1 - y0) * j / (gy - 1)) / 2.6) ** 2) / 2) + 1e-9; grid.append([round(float(z)) for z in (v * w[:, None]).sum(0) / w.sum()])
    out['metal'] = {'box': [int(q) for q in (x0, y0, x1, y1)], 'size': [gx, gy], 'shades': grid}
    json.dump(out, open(HERE + '/gamelogo.json', 'w', newline='\n'), separators=(',', ':'), default=lambda q: q.item())


def fill(parts):
    im = np.zeros((H * K, W * K), np.uint8)
    for hole, p in sorted(parts, key=lambda q: q[0]): cv2.fillPoly(im, [np.round(np.array(p) * K * 16).astype(np.int32)], 0 if hole else 255, cv2.LINE_AA, 4)
    return cv2.resize(im, (W * N, H * N), interpolation=cv2.INTER_AREA).astype(np.float32) / 255


def words(ws):
    im = Image.new('L', (W * N * 2, H * N * 2)); f = ImageFont.truetype(FONT, 400)
    for t, x0, y0, x1, y1 in ws:
        b = f.getbbox(t); q = Image.new('L', (b[2] - b[0], b[3] - b[1])); ImageDraw.Draw(q).text((-b[0], -b[1]), t, font=f, fill=255); z = 2 * N
        q = q.resize((round((x1 - x0) * z), round((y1 - y0) * z)), Image.LANCZOS); im.paste(q, (round(x0 * z), round(y0 * z)), q)
    return np.asarray(im.resize((W * N, H * N), Image.LANCZOS)).astype(np.float32) / 255


def grain(h, w):  # gold as it comes out of the mould: cloudy, finely brushed and a little pitted; as strong as in the original
    q = np.random.RandomState(47); even = lambda m: (m - m.mean()) / m.std(); f = lambda sx, sy: cv2.GaussianBlur(q.randn(h * 2, w * 2).astype(np.float32), (0, 0), sigmaX=sx, sigmaY=sy)
    turn = cv2.getRotationMatrix2D((w, h), 24, 1); brush = lambda sx, sy: cv2.warpAffine(f(sx, sy), turn, (w * 2, h * 2))
    m = [even(z[h // 2:h // 2 + h, w // 2:w // 2 + w]) for z in (f(5, 4), brush(7, .8), brush(2.5, .7), f(.8, .8))]; pits = np.minimum(even(f(1.3, 1.3))[:h, :w] + 1.5, 0)
    return (m[0] * 7 + m[1] * 1.8 + m[2] * 3 + m[3] * 5.5 + pits * 7).astype(np.float32)


def draw():
    d = json.load(open(HERE + '/gamelogo.json')); big, em, small = fill(d['letters']), fill(d['emblem']), words(d['words']); m = d['metal']; x0, y0, x1, y1 = m['box']; gx, gy = m['size']
    g = np.array(m['shades'], np.float32).reshape(gy, gx, 3); yy, xx = np.mgrid[0:H * N, 0:W * N].astype(np.float32); fx, fy = ((xx / N - x0) / (x1 - x0) * (gx - 1)).clip(0, gx - 1), ((yy / N - y0) / (y1 - y0) * (gy - 1)).clip(0, gy - 1)
    gold = cv2.GaussianBlur(cv2.remap(g, fx, fy, cv2.INTER_CUBIC, borderMode=cv2.BORDER_REPLICATE), (0, 0), 5); grey = gold.mean(2, keepdims=True); gold = 152 + (grey + (gold - grey) * .98 - 152) * 1.18 + (12, 11, 6)
    # a bevelled edge, light from the upper left; worked out four times finer, so that it runs evenly along the outline
    bx, by, bw, bh = 205, 114, 104, 80; Z = N * 4; q = np.zeros((bh * Z, bw * Z), np.uint8)
    for _, p in d['emblem']: cv2.fillPoly(q, [np.round((np.array(p) - [bx, by]) * Z * 16).astype(np.int32)], 255, cv2.LINE_AA, 4)
    deep = cv2.distanceTransform((q > 127).astype(np.uint8), cv2.DIST_L2, cv2.DIST_MASK_PRECISE); h = cv2.GaussianBlur(np.minimum(deep, EDGE * Z) / (EDGE * Z), (0, 0), EDGE * Z * .28)
    light = cv2.resize((cv2.Sobel(h, cv2.CV_32F, 1, 0, ksize=3) * .55 + cv2.Sobel(h, cv2.CV_32F, 0, 1, ksize=3) * .83) / 8 * EDGE * Z, (bw * N, bh * N), interpolation=cv2.INTER_AREA)[..., None]
    r = gold[by * N:(by + bh) * N, bx * N:(bx + bw) * N]; r[:] = np.where(light > 0, r + (np.array((255, 246, 214), np.float32) - r) * np.minimum(light, 1) * .62, r * (1 + np.maximum(light, -1) * .55))
    rim = cv2.resize(np.exp(-((deep / Z - .45) / .38) ** 2) * (q > 0), (bw * N, bh * N), interpolation=cv2.INTER_AREA)[..., None]; r += (np.array((246, 205, 118), np.float32) - r) * rim * .5
    r += grain(*r.shape[:2])[..., None] * (1, .92, .7)
    for x, y, a, b, w in ((224.1, 169.4, 3.2, 1.2, 27), (266.4, 156.2, 5.8, 1.4, -52), (295.2, 163, 2.9, 1.2, -48)):  # where the original's metal shines: along the edge
        c, t = math.cos(math.radians(w)), math.sin(math.radians(w)); u, v = xx / N - x, yy / N - y
        gold += (255 - gold) * np.exp(-(((u * c + v * t) / a) ** 2 + ((v * c - u * t) / b) ** 2))[..., None]
    rgb = np.zeros((H * N, W * N, 3), np.float32); al = np.zeros((H * N, W * N), np.float32)
    def lay(a, c): nonlocal rgb, al; n = a + al * (1 - a); rgb = np.where(n[..., None] > 1e-4, (np.asarray(c, np.float32) * a[..., None] + rgb * (al * (1 - a))[..., None]) / np.maximum(n, 1e-4)[..., None], 0); al = n
    dark = np.maximum(np.maximum(big, em), small); s = cv2.GaussianBlur(dark, (0, 0), SHADE[0] * N); lay(np.clip(s * SHADE[1], 0, SHADE[2]), (0, 0, 0)); lay(small, (222, 28, 46)); lay(em, gold); lay(big, (255, 255, 255))
    lay(words([['T', 481, 69.2, 486.4, 75.4], ['M', 487, 69.2, 494.4, 75.4]]) * .8, (225, 225, 225))
    q = Image.fromarray(np.dstack([rgb, al * 255]).clip(0, 255).astype(np.uint8), 'RGBA'); q.save(HERE + '/hud/gamelogo.png', optimize=True); return q


EDGE = .85  # breadth of the emblem's bevel
SHADE = (14, 4, 1)  # breadth and depth of the shadow, measured on the original
if __name__ == '__main__':
    if sys.argv[1:2] == ['trace']: trace(*sys.argv[2:5])
    draw()
