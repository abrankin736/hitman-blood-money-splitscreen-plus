"""The head of the briefing (letters, emblem, stars), drawn new with PhotoCraft. Places are in the units of the
original's 640x480 page. Usage: python logo.py <folder for the pictures>. One instance, two cores, lowest priority, no graphics card."""
import ctypes, json, math, os, subprocess, sys

EXE = os.environ.get('PHOTOCRAFT', 'E:/Programs/ArtCraft/PhotoCraft/photocraft-cli.exe')
K = 9                      # pixels per unit; the page itself uses 4.5 at 3840x2160
X0, Y0, W, H = 110, 6, 402, 72
OUT = os.path.abspath(sys.argv[1]).replace('\\', '/')


class Session:
    def __init__(s):
        s.p = subprocess.Popen([EXE, 'serve', '--no-gpu', '--automation-read-root', OUT, '--automation-write-root', OUT],
                               stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
                               encoding='utf-8', creationflags=0x40)
        ctypes.windll.kernel32.SetProcessAffinityMask(ctypes.c_void_p(int(s.p._handle)), ctypes.c_size_t(3))
        s.n = 0

    def ask(s, method, params):
        s.n += 1
        s.p.stdin.write(json.dumps({'id': s.n, 'method': method, 'params': params}) + '\n')
        s.p.stdin.flush()
        while True:
            line = s.p.stdout.readline()
            if not line:
                raise RuntimeError('ended')
            r = json.loads(line)
            if r.get('id') == s.n:
                if not r.get('ok', True) or r.get('error'):
                    raise RuntimeError(method + ' ' + json.dumps(params)[:200] + ' -> ' + json.dumps(r)[:500])
                return r.get('result')

    def do(s, command, **p):
        return s.ask('engine.execute', {'command': command, 'params': p})

    def style(s, kind, **p):
        for k in ('size', 'distance', 'soften'):
            if k in p:
                p[k] = p[k] * K
        s.do('layer.layerStyle.' + kind, **p)

    def shape(s, subs, fill, name, stroke=None):
        out = []
        for sub in subs:
            op = 'combine'
            if isinstance(sub, tuple) and isinstance(sub[0], str):
                op, sub = sub
            if area(sub) < 0:
                sub = sub[::-1]
            out.append({'closed': True, 'op': op, 'knots': [[(x - X0) * K, (y - Y0) * K] for x, y in sub]})
        s.do('shape.create', kind='path', path={'subpaths': out, 'fillRule': 'nonzero'}, fill=fill, name=name,
             stroke={'width': stroke[1] * K, 'color': stroke[0], 'align': 'center', 'cap': 'round', 'join': 'round'} if stroke else None)


def area(p):
    return sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(p, p[1:] + p[:1]))


def arc(p, q, r, rad, n=9):
    """the corner at q between p and r, rounded"""
    def unit(a, b):
        d = math.dist(a, b)
        return ((b[0] - a[0]) / d, (b[1] - a[1]) / d)
    u, v = unit(q, p), unit(q, r)
    ang = math.acos(max(-1, min(1, u[0] * v[0] + u[1] * v[1])))
    if rad <= 0 or ang > 3.13:
        return [q]
    t = min(rad / math.tan(ang / 2), math.dist(p, q) * .5, math.dist(q, r) * .5)
    a, b = (q[0] + u[0] * t, q[1] + u[1] * t), (q[0] + v[0] * t, q[1] + v[1] * t)
    k = 4 / 3 * math.tan((math.pi - ang) / 4) / math.tan((math.pi - ang) / 2)
    c, d = (a[0] + (q[0] - a[0]) * k, a[1] + (q[1] - a[1]) * k), (b[0] + (q[0] - b[0]) * k, b[1] + (q[1] - b[1]) * k)
    return [tuple((1 - w) ** 3 * a[i] + 3 * (1 - w) ** 2 * w * c[i] + 3 * (1 - w) * w * w * d[i] + w ** 3 * b[i] for i in (0, 1))
            for w in (j / n for j in range(n + 1))]


def solid(pts, rad=.8):
    """a polygon with rounded corners; a point may bring its own radius"""
    n, out = len(pts), []
    for i, q in enumerate(pts):
        out += arc(pts[i - 1][:2], q[:2], pts[(i + 1) % n][:2], q[2] if len(q) > 2 else rad)
    return out


def line(pts, w, closed=False):
    """a line of width w as outlines: [outline] or, closed, [outline, hole]"""
    n, mid = len(pts), []
    for i, q in enumerate(pts):
        mid += [q[:2]] if not closed and i in (0, n - 1) else arc(pts[i - 1][:2], q[:2], pts[(i + 1) % n][:2], q[2] if len(q) > 2 else 0)
    m, a, b = len(mid), [], []
    for i, q in enumerate(mid):
        p = mid[i - 1] if closed or i else None
        r = mid[(i + 1) % m] if closed or i < m - 1 else None
        ns = []
        for s, e in ((p, q), (q, r)):
            if s and e and math.dist(s, e) > 1e-9:
                d = math.dist(s, e)
                ns.append(((s[1] - e[1]) / d, (e[0] - s[0]) / d))
        if len(ns) == 2:
            sx, sy = ns[0][0] + ns[1][0], ns[0][1] + ns[1][1]
            f = 2 / max(sx * sx + sy * sy, .5)
            v = (sx * f, sy * f)
        else:
            v = ns[0]
        a.append((q[0] + v[0] * w / 2, q[1] + v[1] * w / 2))
        b.append((q[0] - v[0] * w / 2, q[1] - v[1] * w / 2))
    if closed:
        big, small = (a, b) if abs(area(a)) > abs(area(b)) else (b, a)
        return [big, ('subtract', small)]
    return [a + b[::-1]]


def disc(x, y, r, ry=None, n=40):
    return [(x + r * math.cos(i * math.tau / n), y + (ry or r) * math.sin(i * math.tau / n)) for i in range(n)]


def star(x, y, r):
    return [(x + (r if i % 2 == 0 else r * .4) * math.sin(i * math.pi / 5), y - (r if i % 2 == 0 else r * .4) * math.cos(i * math.pi / 5)) for i in range(10)]


def longer(p, w, H):
    """slanted ends on the top or bottom line go on a little, to be cut off flat"""
    def end(a, b):
        d = math.dist(a, b)
        return (a[0] + (a[0] - b[0]) / d * w, a[1] + (a[1] - b[1]) / d * w) if a[1] in (0, H) and abs(a[0] - b[0]) > .01 else a
    return p if len(p) > 2 else [end(p[0], p[1]), end(p[1], p[0])]


def cut(p, W, H):
    """what of an outline lies in the letter's box"""
    for i, v, sign in ((1, 0, 1), (1, H, -1), (0, 0, 1), (0, W, -1)):
        out = []
        for a, b in zip(p, p[1:] + p[:1]):
            u, w = (a[i] - v) * sign, (b[i] - v) * sign
            if u >= 0:
                out.append(a)
            if (u < 0) != (w < 0):
                t = u / (u - w)
                out.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
        p = out
    return p


def small(ch, x, y, W, H, w):
    """a letter of the narrow small print, drawn as lines of width w; a round corner has radius c"""
    l, r, t, b, m, c, e = w / 2, W - w / 2, w / 2, H - w / 2, H / 2, w * .62, H * .31
    L = {'I': [[(W / 2, 0), (W / 2, H)]], 'N': [[(l, 0), (l, H)], [(r, 0), (r, H)], [(l * 1.05, 0), (W - l * 1.05, H)]],
         'T': [[(0, t), (W, t)], [(W / 2, 0), (W / 2, H)]], 'E': [[(W, t), (l, t), (l, b), (W, b)], [(l, m), (W * .9, m)]],
         'F': [[(W, t), (l, t), (l, H)], [(l, m), (W * .9, m)]], 'L': [[(l, 0), (l, b), (W, b)]], 'H': [[(l, 0), (l, H)], [(r, 0), (r, H)], [(l, m), (r, m)]],
         'R': [[(l, H), (l, t), (r, t, c), (r, m, c), (l, m)], [(W * .45, m), (r, m, c), (r, H)]],
         'A': [[(l * .95, H), (W / 2 - w * .22, 0)], [(W - l * .95, H), (W / 2 + w * .22, 0)], [(W * .2, H * .72), (W * .8, H * .72)]],
         'C': [[(r, e), (r, t, c), (l, t, c), (l, b, c), (r, b, c), (r, H - e)]], 'G': [[(r, e), (r, t, c), (l, t, c), (l, b, c), (r, b, c), (r, m), (W * .52, m)]],
         'Y': [[(l * .95, 0), (W / 2, H * .56)], [(W - l * .95, 0), (W / 2, H * .56)], [(W / 2, H * .5), (W / 2, H)]], 'U': [[(l, 0), (l, b, c), (r, b, c), (r, 0)]],
         'S': [[(r, e), (r, t, c), (l, t, c), (l, m, c), (r, m, c), (r, b, c), (l, b, c), (l, H - e)]], 'V': [[(l * .95, 0), (W / 2, H)], [(W - l * .95, 0), (W / 2, H)]],
         'M': [[(l, 0), (l, H)], [(r, 0), (r, H)], [(l, 0), (W / 2, H * .8)], [(r, 0), (W / 2, H * .8)]], 'K': [[(l, 0), (l, H)], [(r, 0), (l, H * .56)], [(W * .38, H * .42), (r, H)]]}
    ring = {'O': [(l, t, c), (r, t, c), (r, b, c), (l, b, c)], 'D': [(l, t), (r, t, c * 1.4), (r, b, c * 1.4), (l, b)]}
    ring['Q'] = ring['O']
    out = [cut(o, W, H) for p in L.get(ch, []) for o in line(longer(p, w, H), w)]
    if ch in ring:
        out += line(ring[ch], w, True)
    if ch == 'Q':
        out += line([(W * .55, H * .68), (W * 1.02, H * 1.06)], w * .8)
    move = lambda p: [(x + a, y + d) for a, d in p]
    return [(o[0], move(o[1])) if isinstance(o, tuple) else move(o) for o in out]


def print_(text, x0, x1, y, H, w, wide=.58):
    """the text between x0 and x1; returns one list of outlines per letter, for a hole may only cut its own letter"""
    ws = [w if c == 'I' else H * .32 if c == ' ' else H * wide * (1.32 if c == 'M' else .9 if c in 'ELFT' else 1) for c in text]
    gap = (x1 - x0 - sum(ws)) / (len(text) - 1)
    out, x = [], x0
    for c, a in zip(text, ws):
        if c != ' ':
            out.append(small(c, x, y, a, H, w))
        x += a + gap
    return out


def flat(letters):
    """rings first, everything else after them, so that no hole cuts a neighbour"""
    return [o for l in letters for o in l]


def title(s):
    big = [
        solid([(174.2, 18.4), (184.8, 18.4), (184.8, 50), (174.2, 50)], 1),
        solid([(192.4, 18.4, 8.5), (231.8, 18.4, 7), (231.8, 31.8, .9), (220.6, 31.8, .9), (220.6, 27.2, 1.6), (203.6, 27.2, 3.2),
               (203.6, 41.2, 3.2), (220.6, 41.2, 1.6), (220.6, 35.6, .9), (231.8, 35.6, .9), (231.8, 50, 7), (192.4, 50, 8.5)]),
        solid([(249.6, 18.4, 1.2), (266.8, 18.4, 1.2), (281.6, 50, 1), (266.9, 50, 1), (264, 44.4, .5), (252.6, 44.4, .5), (250, 50, 1), (235.6, 50, 1)]),
        ('subtract', solid([(258.3, 25.6, .4), (264, 38, .5), (252.6, 38, .5)])),
        solid([(358.4, 18.4), (371, 18.4), (371, 30, .5), (386, 30, .5), (386, 18.4), (398.6, 18.4), (398.6, 50), (386, 50), (386, 37.6, .5), (371, 37.6, .5), (371, 50), (358.4, 50)], 1),
        solid([(406, 18.4, 8.5), (447.4, 18.4, 8.5), (447.4, 50, 8.5), (406, 50, 8.5)]),
        ('subtract', solid([(417.2, 27.2, 3.4), (436.2, 27.2, 3.4), (436.2, 41.2, 3.4), (417.2, 41.2, 3.4)])),
        solid([(427.4, 30.2, .8), (452, 42.6, .8), (448.8, 49.8, .8), (424.6, 37, .8)])]
    s.shape(big, '#6f7371', 'rim', ('#6f7371', 3))
    s.style('bevelEmboss', style='inner', technique='smooth', size=1.1, soften=0, depth=120, angle=115, altitude=34, useGlobalLight=False,
            highlightColor='#ffffff', highlightOpacity=80, shadowColor='#0c1011', shadowOpacity=80)
    s.style('dropShadow', color='#000000', opacity=85, blend='normal', angle=125, distance=1.6, size=3, useGlobalLight=False)
    s.shape(big, '#15191a', 'groove', ('#15191a', 1))
    s.shape(big, '#c6c5b2', 'face')
    s.style('bevelEmboss', style='inner', technique='smooth', size=1.5, soften=0, depth=110, angle=110, altitude=38, useGlobalLight=False,
            highlightColor='#ffffff', highlightOpacity=75, shadowColor='#4a4a3c', shadowOpacity=70)
    s.style('gradientOverlay', stops=[[0, '#a9a893'], [.45, '#c6c5b2'], [1, '#d6d5c5']], angle=90)


def words(s):
    cream, y, h = '#e4e8dc', 60.3, 9.8
    for name, t, a, b in (('left words', 'INTERNATIONAL CONTRACT', 114.7, 276.4), ('right words', 'AGENCY HEADQUARTERS', 364.3, 508)):
        s.shape(flat(print_(t, a, b, y, h, 1.9, .6)), cream, name)
        s.style('dropShadow', color='#000000', opacity=90, blend='normal', angle=125, distance=.9, size=1, useGlobalLight=False)
    s.shape([star(x, 37.2, 7.4) for x in (120, 136.6, 153.2, 470, 486.4, 502.8)], cream, 'stars')
    s.style('dropShadow', color='#000000', opacity=90, blend='normal', angle=125, distance=.9, size=1.2, useGlobalLight=False)


def emblem(s):
    c, m = '#dfe0cf', 320.6
    mir = lambda p: [(2 * m - q[0], *q[1:]) for q in p]
    both = lambda p: [p, mir(p)]
    s.shape(line([(m, 13.6), (352.2, 70), (289, 70)], 1.7, True), c, 'triangle')
    s.style('dropShadow', color='#000000', opacity=70, blend='normal', angle=125, distance=.6, size=1.2, useGlobalLight=False)
    s.shape([o for p in both([(295.9, 59), (304.2, 70)]) for o in line(p, 1.4)] + line([(312.8, 27.9), (328.4, 27.9)], 1.4), c, 'corners')
    # top corner: a lily; under the bar the shaft of the crown
    leaf = lambda x, y, h, w: [(x, y - h), (x + w * .75, y - h * .55), (x + w, y - h * .25), (x + w * .45, y), (x - w * .45, y), (x - w, y - h * .25), (x - w * .75, y - h * .55)]
    lily = [solid(leaf(m, 26, 5.6, 1), .6)]
    for p in both([(m - .5, 25.6), (m - 1.6, 23.4, 1), (m - 3.1, 23.2, .8), (m - 3.3, 25)]):
        lily += line(p, .7)
    lily += [solid([(m - 1.7, 25.4), (m + 1.7, 25.4), (m + 1.7, 26.1), (m - 1.7, 26.1)], .2)]
    s.shape(lily, c, 'lily')
    s.shape([solid([(m - .55, 28), (m + .55, 28), (m + .8, 31.2), (m + 1.5, 33.4), (m - 1.5, 33.4), (m - .8, 31.2)], .2)], c, 'shaft')
    crown = []
    for p in both([(m - .2, 35.4), (m - 2.2, 33.4, 2), (m - 5, 32.9, 2.2), (m - 8.4, 34.6, 2.4), (m - 8, 38, 2.4), (m - 5.3, 43.4)]):
        crown += line(p, 1.15)
    for p in both([(m - 1.1, 36.2), (m - 3.6, 36.6, 1.6), (m - 4.8, 39.4, 1.4), (m - 3.7, 42.8)]):
        crown += line(p, .7)
    crown += [disc(m, 38.4, 1), disc(m - 2.7, 38.9, .7), disc(m + 2.7, 38.9, .7), disc(m, 34, 1.25)]
    crown += line([(m - 5.9, 44.2), (m - 3, 43.1, 6), (m, 42.8, 9), (m + 3, 43.1, 6), (m + 5.9, 44.2)], 1.5)
    crown += [disc(m - 5.9, 44.2, 1.15), disc(m + 5.9, 44.2, 1.15)]
    s.shape(crown, c, 'crown')
    skull = [(m, 44.6, 4), (m + 4.4, 45.4, 3), (m + 5.7, 48.6, 3), (m + 5, 52.2, 2), (m + 3, 53.6, 1), (m + 2.5, 56.2, .8), (m, 56.9, 1.5)]
    s.shape([solid(skull + [(2 * m - q[0], *q[1:]) for q in skull[-2:0:-1]], 1)] + [('subtract', disc(m + d, 51, 1.35, 1.5)) for d in (-2.5, 2.5)] +
            [('subtract', solid([(m, 52.5), (m + .85, 54.1), (m - .85, 54.1)], .2))] + [('subtract', solid([(m + d - .14, 55.1), (m + d + .14, 55.1), (m + d + .14, 56.5), (m + d - .14, 56.5)], 0)) for d in (-1.3, 0, 1.3)], c, 'skull')
    bones = []
    for p in both([(m - 6.4, 56.6), (m + 6.4, 63)]):
        (x, y), (u, v) = p
        bones += line(p, 1.5)
        for a, b, g in ((x, y, 1), (u, v, -1)):
            k = 1 if (u - x) * (v - y) > 0 else -1
            bones += [disc(a - .1 * k, b - 1, 1.15), disc(a - .9 * (1 if x < u else -1) * g, b + .7, 1.15)]
    s.shape(bones, c, 'bones')
    s.shape(small('D', 301.4, 54.9, 3.7, 5.2, .75) + [disc(306.6, 59.7, .5)] + small('K', 335.4, 54.9, 3.7, 5.2, .75), '#b9d3c9', 'letters')
    s.shape(flat(print_('MERCES LETIFER', 305.6, 335.6, 65.2, 3, .55, .56)), '#cfd6c8', 'motto')
    s.shape([solid([(x - .45, 62.9), (x + .45, 62.9), (x + .45, 67.6), (x - .45, 67.6)], .2) for x in (295.2, 346)], c, 'marks')


if __name__ == '__main__':
    s = Session()
    try:
        for name, draw in (('title', title), ('words', words), ('emblem', emblem)):
            s.do('file.new', width=W * K, height=H * K, background='transparent', name=name)
            draw(s)
            s.ask('doc.save', {'path': f'{OUT}/{name}.png'})
            s.do('file.close')
            print(name, 'drawn')
    finally:
        s.p.stdin.close()
        try:
            s.p.wait(10)
        except subprocess.TimeoutExpired:
            s.p.kill()          # our own instance only
