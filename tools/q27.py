import sys,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1])
def cs(f): return [int(str(c),16) if not isinstance(c,int) else c for c in I.callers(f)]
print('\n'.join(I.dis(0x44b000,0xc0)[:60]))
import capstone
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def handle(c):      # last "mov ecx, imm" before the call
    h=None
    for back in range(5,40):
        b=I.d[c-B-back:c-B]
        if b[0]==0xB9:
            v=struct.unpack_from('<I',b,1)[0]
            if 0x7f0000<=v<0xa00000: return v
    return None
from collections import defaultdict
for f,n in ((0x44b0d0,'axis'),(0x44b000,'button')):
    g=defaultdict(list)
    for c in cs(f): g[handle(c)].append(c)
    print('==',n)
    for h,l in sorted(g.items(),key=lambda x:x[0] or 0):
        p=I.u(h) if h else 0; s=I.cstr(p) if p else None
        if any(0x5e0000<=x<0x640000 or 0x590000<=x<0x593000 or 0x515000<=x<0x52a000 for x in l) or n=='axis': print(hex(h) if h else None,repr(s),[hex(x) for x in l][:8])
