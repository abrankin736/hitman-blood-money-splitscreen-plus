"""usage: python -I scopes.py [<file>.bin] <ZIPs of levels>: writes src/scopes.inc, by which src/scopes.h knows the shapes of the game's scopes again,
and src/scopefit.inc: how large the opening of each is, how far its black reaches and where both lie (MaskFit in src/camera.h).
A shape is known by the number of its corners and triangles and the distances between three of its corners, because the game turns and
moves most of them when it loads a level. Where the three were in the file says how to undo that. The shape itself is not written,
only into <file>.bin if one is named: what tools/dry.sh tries them with (out/dry/scopes.bin, never into the repository)."""
import math, os, struct, sys, zipfile, zlib

ints = lambda d, o, n: struct.unpack_from(f'<{n}I', d, o)
rows = {}
raw = {}  # by sum: the corners and triangles themselves, for the .bin
open_, black = {}, {}  # by scope: half as wide, half as high, how far along the way one looks


def chunk(k):
    at, size = ints(PRM, table + 16 * k, 2)
    return PRM[at:at + size]


def name(o): return NAMES[o:NAMES.find(b'\0', o)].decode('latin-1')


def mark(v):  # three corners far apart, their distances, how far all are from the first; then the first one's place and the directions
    sub = lambda a, b: [x - y for x, y in zip(a, b)]; size = lambda a: math.sqrt(sum(x * x for x in a)); unit = lambda a: [x / size(a) for x in a]
    cross = lambda a, b: [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]; ids = range(len(v))
    i = max(ids, key=lambda k: size(sub(v[k], v[0]))); j = max(ids, key=lambda k: size(sub(v[k], v[i]))); d = sub(v[j], v[i]); k = max(ids, key=lambda k: size(cross(d, sub(v[k], v[i]))))
    e = sub(v[k], v[i]); x = unit(d); z = unit(cross(d, e)); y = cross(z, x)
    return (i, j, k), (size(d), size(e), size(sub(v[k], v[j])), sum(size(sub(q, v[i])) for q in v) / len(v)), v[i], x + y + z


def shapes(model):  # corners, triangles, sum, marks
    ids = chunk(ints(chunk(model), 0x18, 1)[0])
    for m in ints(ids, 0, len(ids) // 4):
        q = chunk(m) if m else b''
        if len(q) != 64: continue
        nv, vi, _, ii = ints(chunk(ints(chunk(ints(q, 0x28, 1)[0]), 0, 1)[0]), 0, 4); v = chunk(vi)
        if len(v) // nv != 40: continue  # filled up to 16
        s = 2166136261
        for i in range(nv):
            for b in v[i * 40:i * 40 + 12]: s = (s ^ b) * 16777619 & 0xFFFFFFFF
        t = chunk(ii); nt = struct.unpack_from('<2H', t)[1] // 3
        raw.setdefault(s, v[:nv * 40] + struct.pack(f'<{nt * 3}I', *struct.unpack_from(f'<{nt * 3}H', t, 4)))
        yield nv, struct.unpack_from('<2H', chunk(ii))[1] // 3, s, mark([struct.unpack_from('<3f', v, i * 40) for i in range(nv)])


# these are round or soft already, or no part of what one looks through
THIN = ('CrossHair', 'Reticle', 'Red', 'Mesh02')  # lines and dots; the others are rims and tints
PARTS = ('Frame_', 'CrossHair', 'Cylinder', 'RedDotSight', 'RedDot', 'RedPoint')
ARCH = {'Custom_Pistol_02, RedDotSight_01': '102.7f'}  # its opening is an arch: how high the middle of the bow lies
OWN = {'Scope_Binoculars, Frame_01': 1, 'Scope_Binoculars, Mesh02': 2}  # made anew by src/scopes.h: their rim and the line under the distance
LEAVE = ('Hilight', 'Counter', 'TextDist', 'Shutter', 'Seperator', 'LaserAim', 'Omni')
AIM = ('CrossHair', 'Reticle', 'RedDot', 'RedPoint')  # what one aims with: left out where src/reticle.h draws its own; not the red dot sights


def corners(model):
    for m in ints(chunk(ints(chunk(model), 0x18, 1)[0]), 0, 1):
        nv, vi = ints(chunk(ints(chunk(ints(chunk(m), 0x28, 1)[0]), 0, 1)[0]), 0, 2); v = chunk(vi)
        return [struct.unpack_from('<3f', v, i * (len(v) // nv)) for i in range(nv)]


def reach(group, n, w):  # the opening is the inner edge of the ring at the lens; the binoculars have none, there it is that of their rim
    two = group == 'Scope_Binoculars'
    into = black if n == 'Frame_OverLay_Black' else open_ if n == 'Frame_01' and two or n.startswith('Frame_Lens_Edge') and not two else None
    if into is None or group in into: return
    v, at = corners(w[3]), struct.unpack_from('<3f', GEO, w[2])
    thin = min(range(3), key=lambda a: max(q[a] for q in v) - min(q[a] for q in v)); a, b = [k for k in range(3) if k != thin]
    z = at[2] + (sum(q[thin] for q in v) / len(v) if n == 'Frame_OverLay_Black' else 0)
    if into is black: into[group] = min(max(q[a] for q in v), -min(q[a] for q in v)), min(max(q[b] for q in v), -min(q[b] for q in v)), z
    elif two:  # turned round: its corners at 60 lie at 0, its middle at 125
        ring = [(q[0] - 125, q[1]) for q in v if abs(q[2] - 60) < .1]
        into[group] = min(abs(x) for x, y in ring if abs(y) < 1 and abs(x) > 200), min(y for x, y in ring if abs(abs(x) - 125) < 30 and y > 100), at[2] - 60
    else:
        r = min(math.hypot(q[a], q[b]) for q in v if math.hypot(q[a], q[b]) > 90 or max(q[a] for q in v) < 90); into[group] = r, r, z


def level(path):
    global NAMES, PRM, GEO, table, count
    z = zipfile.ZipFile(path); base = next(n[:-4] for n in z.namelist() if n.endswith('_main.PRM')); part = lambda e: z.read(f'{base}.{e}')
    NAMES, PRM, g = part('BUF'), part('PRM'), part('GMS'); GEO = zlib.decompressobj(-15).decompress(g[9:]); table, count = ints(PRM, 0, 2); group, start = None, 0
    for o in range(0, len(GEO) - 64, 4):
        w = ints(GEO, o, 14)
        if not (0 < w[0] < len(NAMES) and NAMES[w[0] - 1] == 0 and 32 < NAMES[w[0]] < 127): continue
        if w[5] & 0x100000 and w[3] == 0 and w[2] != o - 16 and name(w[0]).startswith('Scope_'):
            group, start = name(w[0]), o; continue
        if not (group and group != 'Scope_10_Map' and o - start < 0xA00 and 0 < w[3] < count and w[5] >> 16 == 0x20 and w[2] < len(GEO) - 12): continue
        n = name(w[0]); reach(group, n, w)
        own = 3 if n.startswith('RedDot_') else OWN.get(f'{group}, {n}', 0)  # 3: round already, only known
        if group == 'Scope_Binoculars' and not own: continue
        if not own and (any(s in n for s in LEAVE) or not n.startswith(PARTS)): continue
        far = 470 if struct.unpack_from('<3f', GEO, w[2])[2] > -150 else -203  # where the eye is, by the kind of scope (measured on pictures)
        try:
            for nv, nt, s, m in shapes(w[3]): rows.setdefault(s, (nv, nt, 182 if own in (1, 2) else far - struct.unpack_from('<3f', GEO, w[2])[2], f'{group[6:]}, {n}', m))  # 182: measured on a picture
        except (struct.error): pass


shapes_to = sys.argv.pop(1) if len(sys.argv) > 1 and sys.argv[1].endswith('.bin') else None
for path in sys.argv[1:]:
    before = len(rows); level(path); print(os.path.basename(path), len(rows) - before, 'new')
out = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'src', 'scopes.inc')
num = lambda l, n: ', '.join(f'{x + 0:.{n}f}f' for x in l)
line = lambda s, nv, nt, d, n, m: (f'{{ {nv}, {nt}, {max(d, 20):.0f}, {ARCH.get(n, 0)}, {'true' if any(t in n for t in THIN) else 'false'}, {3 if ', RedDot_' in n else OWN.get('Scope_' + n, 0)}, {'true' if any(t in n.split(', ')[1] for t in AIM) and 'Sight' not in n and 'SpecialDraw' not in n else 'false'}, {{ {m[0][0]}, {m[0][1]}, {m[0][2]} }}, '
                                   f'{{ {num(m[1], 3)} }}, {{ {num(m[2], 4)} }}, {{ {num(m[3], 6)} }} }},  // {s:08X} {n}\n')
open(out, 'w', newline='\n').write('// written by tools/scopes.py\n' + ''.join(line(s, *q) for s, q in rows.items()))
print(len(rows), 'shapes')
row = lambda g: f'{{ "{g}", {num(open_[g], 1)}, {num(black.get(g, (0, 0, 0)), 1)} }},\n'
open(os.path.join(os.path.dirname(out), 'scopefit.inc'), 'w', newline='\n').write('// written by tools/scopes.py\n' + ''.join(map(row, open_)))
if shapes_to: open(shapes_to, 'wb').write(b''.join(struct.pack('<I', k) + raw[q] for k, q in enumerate(rows)))
