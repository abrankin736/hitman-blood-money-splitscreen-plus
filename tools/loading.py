"""The loading screen beside the game's own 4:3 picture: art/hud/dial.png (ticks and both rows of numbers of the right half; the left
one is the same, turned by half a circle) and src/loading.inc (colours of the ground there, by mission and height).
Reads Scenes/*/Loader_Sequence.ZIP of the test copy.   python tools/loading.py <test copy>"""
import io, math, os, re, struct, sys, zipfile
import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = sys.argv[1] if len(sys.argv) > 1 else ''
R0, CX, CY = 910, 79, 384  # the dial on the right: radius and middle, in the picture's 1024x768 dots


def tile(b, i):
    base = struct.unpack_from('<I', b, 0)[0]
    o = struct.unpack_from('<I', b, base + 4 * i)[0]
    if not o: return None
    _, _, kind, _, h, w, mips = struct.unpack_from('<I4s4sIHHI', b, o)
    e = b.find(b'\0', o + 36)
    n = struct.unpack_from('<I', b, e + 1)[0]
    d = b[e + 5:e + 5 + n]
    if kind[1:] == b'TXD':
        head = b'DDS ' + struct.pack('<7I44x2I4s5I5I', 124, 0x81007, h, w, n, 0, 0, 32, 4, b'DXT' + kind[:1], 0, 0, 0, 0, 0, 0x1000, 0, 0, 0, 0)
        return Image.open(io.BytesIO(head + d)).convert('RGBA')
    if kind == b'ABGR': return Image.frombytes('RGBA', (w, h), d[:w * h * 4])
    if kind == b'NLAP':
        q = e + 1
        for _ in range(mips): q += 4 + struct.unpack_from('<I', b, q)[0]
        cnt = struct.unpack_from('<I', b, q)[0]
        pal = np.zeros((256, 4), np.uint8)
        pal[:cnt] = np.frombuffer(b, np.uint8, cnt * 4, q + 4).reshape(-1, 4)
        return Image.fromarray(pal[np.frombuffer(d, np.uint8)[:w * h]].reshape(h, w, 4))


def background(scene):  # the one that covers everything but the bar
    z = zipfile.ZipFile(f'{GAME}/Scenes/{scene}/Loader_Sequence.ZIP')
    b = z.read([n for n in z.namelist() if n.upper().endswith('.TEX')][0])
    t, o = {}, Image.new('RGBA', (1024, 768))
    for i in range(128, 200):
        try: t[i] = tile(b, i)
        except Exception: break
    for i in t:
        four = [t.get(i + k) for k in range(4)]
        if None in four or [q.size for q in four] != [(512, 512)] * 2 + [(512, 256)] * 2: continue
        for q, at in zip(four, ((0, 0), (512, 0), (0, 512), (512, 512))): o.paste(q, at)
        a = np.asarray(o, np.float32)
        full = (a[..., 3] > 127).mean()
        if .98 < full < .9995: return full, a[..., :3], i


def ground(b):  # the picture's own colour outside the dial, by height
    y, x = np.mgrid[0:768, 0:1024].astype(np.float32) + .5
    w = np.hypot(np.where(x < 512, 1024 - CX - x, x - CX), y - CY)
    c = []
    for h in range(24, 768, 48):
        q = b[(w > R0 + 4) & (abs(y - h) < 40)]
        s = q.sum(1)
        c.append(np.median(q[s <= np.percentile(s, 45)], 0))
    return cv2.GaussianBlur(np.array(c, np.float32), (1, 5), 1.2)


def dial():
    k = 6  # drawn three times as large as kept
    m = Image.new('L', (256 * k, 768 * k))
    d = ImageDraw.Draw(m)
    f = ImageFont.truetype('C:/Windows/Fonts/framd.ttf', 40 * k)  # a 1 with a foot and a wide 0, as in the original
    at = lambda r, a: ((CX + r * math.cos(a) - 880) * k, (CY + r * math.sin(a)) * k)
    for n in range(-45, 46):
        a, big = math.radians(n * .735), n % 5 == 0
        ends, t = [at(R0 + 3, a), at(R0 + (36 if big else 22), a)], (4.2 if big else 3) * k
        d.line(ends, fill=230 if big else 185, width=int(t))
        for e in ends: d.ellipse((e[0] - t / 2, e[1] - t / 2, e[0] + t / 2, e[1] + t / 2), fill=230 if big else 185)
        if n % 10: continue
        for v, out in ((90 + n, 65), ((90 + n) // 5, 101)):  # degrees, and a fifth of them; those above 90 read the other way
            q = Image.new('L', (100 * k, 100 * k))
            ImageDraw.Draw(q).text((50 * k, 50 * k), str(v), font=f, fill=235, anchor='mm')
            q = q.rotate((-90 if 90 + n <= 90 else 90) - math.degrees(a), Image.BICUBIC)
            x, y = at(R0 + out, a)
            m.paste(235, (int(x - 50 * k), int(y - 50 * k)), q)
    d.line([at(R0, math.radians(j * .2)) for j in range(-180, 181)], fill=170, width=2 * k)
    m = np.asarray(m.resize((512, 1536), Image.LANCZOS))
    o = np.full((1536, 512, 4), 255, np.uint8)
    o[..., 3] = m
    Image.fromarray(o).save(f'{HERE}/art/hud/dial.png', optimize=True)


if __name__ == '__main__':
    dial()
    rgb = lambda c: '0x%02X%02X%02X' % tuple(int(max(0, min(255, round(float(v))))) for v in c)
    out = ['// written by tools/loading.py: colours beside the picture of the loading screen', 'static const struct {', '    int level;  // -1: the hideout', '    u32 at[16];  // by height', '} LOADGROUND[] = {']
    for s in sorted(os.listdir(f'{GAME}/Scenes')):
        if not re.fullmatch(r'M\d\d|hideout', s) or not os.path.exists(f'{GAME}/Scenes/{s}/Loader_Sequence.ZIP'): continue
        full, b, i = background(s)
        print(s, i, round(full, 4))
        out.append('    { %d, { %s } },' % (int(s[1:]) if s[0] == 'M' else -1, ', '.join(rgb(c) for c in ground(b))))
    out += ['};', '']
    open(f'{HERE}/src/loading.inc', 'w', encoding='utf-8', newline='').write('\n'.join(out))
