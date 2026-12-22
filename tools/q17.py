import sys; sys.path.insert(0,'.')
from hbm import *
import capstone
I=Img(sys.argv[1]); md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
H=I.vt(0x76517c,24); print('deformer',[(hex(i*4),hex(a)) for i,a in enumerate(H)])
def raw(a,n):
    print('### %x'%a)
    for i in md.disasm(I.d[a-0x400000:a-0x400000+n],a):
        print('%x %s %s'%(i.address,i.mnemonic,i.op_str))
        if i.mnemonic=='ret': break
raw(H[5],0x80); raw(H[6],0x80); raw(0x4b2820,0x60)
