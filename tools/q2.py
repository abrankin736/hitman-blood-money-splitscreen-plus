import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hbm import *
I = Img(sys.argv[1]); vts = sorted(I.names)
fn = lambda a: I.starts[bisect.bisect_right(I.starts, a)-1]
def sites(off):
    r = []
    for m in re.finditer(rb'\xff[\x90-\x97]' + struct.pack('<I', off), I.d[:CODE_END-B]): r.append(m.start()+B)
    return r
for nm, off in (('SetViewport', 0x104), ('Clear', 0x108)): print(nm, ' '.join('%x(%x)' % (a, fn(a)) for a in sites(off)))
# every vtable slot function: map to class, to name the containing functions
own = {}
for v in vts:
    for i, f in enumerate(I.vt(v, 260)): own.setdefault(f, []).append('%s[%d]' % (I.names[v], i))
al = sorted(set(own) | set(I.starts))
seen = set()
for a in sites(0x104):
    f = al[bisect.bisect_right(al, a)-1]
    if f in seen: continue
    seen.add(f); print('site %x in %x' % (a, f), own.get(f, [])[:3], 'callers', ['%x' % al[bisect.bisect_right(al, c)-1] for c in I.callers(f)][:8])
