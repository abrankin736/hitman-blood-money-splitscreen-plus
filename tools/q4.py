import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hbm import *
I = Img(sys.argv[1]); al = sorted(I.starts); fn = lambda a: al[bisect.bisect_right(al, a)-1]
for n in ('ZGeomSpawn', 'ZGEOM', 'ZLINKOBJ', 'ZHitman3', 'ZActor', 'ZHM3Actor', 'ZGROUP', 'ZSTDOBJ'):
    print(n, ['%x refs %s' % (a, ['%x(%x)' % (x, fn(x)) for x in I.refs(a)][:4]) for a, m in sorted(I.names.items()) if m == n])
print('strings near the debug spawner'); i = 0x772F40
for m in re.finditer(rb'[\x20-\x7e]{4,}', I.d[0x372F40:0x373C00]):
    a = m.start()+0x372F40+B
    if re.search(rb'(?i)spawn|variant|debug|geom|prefab|clone|copy', m.group()): print(hex(a), m.group().decode()[:110])
b = I.vt(0x768A44 if False else [a for a, m in I.names.items() if m == 'ZGEOM'][0], 160) if any(m == 'ZGEOM' for m in I.names.values()) else []
for a, m in I.names.items():
    if m == 'ZGeomSpawn':
        v = I.vt(a, 200); print('ZGeomSpawn overrides', ['%d:%x' % (i, f) for i, f in enumerate(v) if i >= len(b) or f != b[i]][:60])
print('callers: 5dcac0', ['%x(%x)' % (c, fn(c)) for c in I.callers(0x5dcac0)][:8], '64f0d0', ['%x(%x)' % (c, fn(c)) for c in I.callers(0x64f0d0)][:8])
