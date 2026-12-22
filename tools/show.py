"""usage: dis.py <image> <addr|c:addr> ...   (c: = list callers and vtable slots, plain = disassemble the containing function)"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hbm import *
I = Img(sys.argv[1]); vts = sorted(I.names)
def slot(f):
    r = []
    for x in I.refs(f):
        i = bisect.bisect_right(vts, x)-1
        r.append('%x' % x + ('=%s[%d]' % (I.names[vts[i]], (x-vts[i])//4) if i >= 0 and x-vts[i] < 0x400 and x > 0x750000 else ''))
    return r
for q in sys.argv[2:]:
    if q.startswith('c:'):
        f = int(q[2:], 16); c = I.callers(f)
        print('#### callers of', q[2:], ['%x in %x' % (a, I.starts[bisect.bisect_right(I.starts, a)-1]) for a in c][:20], 'refs', slot(f)[:8]); continue
    n = 0x700
    if ':' in q: q, n = q.split(':'); n = int(n, 16)
    a = int(q, 16); print('#### ', q); L = I.dis(a, n)
    if os.environ.get('CALLS'): L = [x for x in L if ' call ' in x or 'vt ' in x or '"' in x or ' ret' in x or ' push ' in x[:14] and '0x' in x]
    print('\n'.join(L))
