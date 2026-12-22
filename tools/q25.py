import sys,re,struct; sys.path.insert(0,'.')
from hbm import *
import capstone
I=Img(sys.argv[1]); d=I.d; md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
for f in (0x473310,): print(hex(f),[(hex(int(str(c),16) if not isinstance(c,int) else c)) for c in I.callers(f)],'refs',I.refs(f)[:4])
def raw(a,e):
    print('### %x'%a)
    for i in md.disasm(d[a-B:e-B],a): print('%x %s %s'%(i.address,i.mnemonic,i.op_str))
c=[int(str(c),16) if not isinstance(c,int) else c for c in I.callers(0x473310)]
for x in c: raw(x-0x60,x+0x90)
