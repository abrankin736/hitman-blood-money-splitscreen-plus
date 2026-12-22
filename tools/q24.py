import sys,re,struct; sys.path.insert(0,'.')
from hbm import *
import capstone
I=Img(sys.argv[1]); d=I.d; md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
def cs(f): return [x if isinstance(x,int) else int(str(x),16) for x in I.callers(f)]
for f in (0x473117,0x474390,0x473a40):
    s=start(f); print(hex(f),'start',hex(s),[(hex(c),'in '+hex(start(c))) for c in cs(s)],'refs',[hex(x) if isinstance(x,int) else x for x in I.refs(s)][:5])
def raw(a,n):
    print('### %x'%a)
    for i in md.disasm(d[a-B:a-B+n],a): print('%x %s %s'%(i.address,i.mnemonic,i.op_str))
raw(0x474b60,0xb8)
