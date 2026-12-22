import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hbm import *
I = Img(sys.argv[1]); what = sys.argv[2]
al = sorted(I.starts); fn = lambda a: al[bisect.bisect_right(al, a)-1]
if what == 'strings':
    k = re.compile(rb'(?i)[\x20-\x7e]*(clone|duplicat|copygeom|copygroup|creategeom|spawn|instantiat|createobject|newgeom|copyobject|insertgeom)[\x20-\x7e]*')
    for m in k.finditer(I.d, 0x350000):
        a = m.start()+B; s = m.group().decode()
        if len(s) < 90: print(hex(a), s, ['%x(%x)' % (x, fn(x)) for x in I.refs(a)][:4])
elif what == 'hitman':
    # stores into [reg+0xA20] / [reg+0xA40]
    for off in (0xA20, 0xA40):
        p = struct.pack('<I', off); r = []
        for m in re.finditer(re.escape(p), I.d[:CODE_END-B]):
            o = m.start(); op = I.d[o-2]; mod = I.d[o-1]
            if mod & 0xC0 == 0x80 and op in (0x89, 0xC7): r.append('%x(%x)' % (o-2+B, fn(o-2+B)))
        print('stores to', hex(off), r)
    # functions that load GameData global 0x81F83C then use +A40
    n = 0; fs = {}
    for g in (0x81F83C,):
        for x in I.refs(g):
            if x < CODE_END: fs.setdefault(fn(x), 0); fs[fn(x)] += 1
    print('GameData global refs', sum(fs.values()), 'in', len(fs), 'functions')
    v = I.vt(0x78FE8C, 400); base = I.vt(0x7760E4, 400); print('ZHitman3 vt', len(v), 'ZPlayer vt', len(base), 'overridden', sum(a != b for a, b in zip(v, base)))
    for a in (0x600546, 0x602CAA): print(hex(a), 'in', hex(fn(a)), 'callers', ['%x(%x)' % (c, fn(c)) for c in I.callers(fn(a))][:6], 'refs', [hex(x) for x in I.refs(fn(a))][:6])
elif what == 'names':
    for m in re.finditer(rb'ZHitman3\0', I.d): a = m.start()+B; print(hex(a), I.cstr(a), ['%x(%x)' % (x, fn(x)) if x < CODE_END else '%x' % x for x in I.refs(a)][:8])
    for x in I.refs(0x790000 + 0): pass
