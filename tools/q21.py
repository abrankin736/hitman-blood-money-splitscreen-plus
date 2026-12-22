import sys,re,struct; sys.path.insert(0,'.')
from hbm import *
import capstone
I=Img(sys.argv[1]); d=I.d; md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def raw(a,n):
    print('### %x'%a)
    for i in md.disasm(d[a-B:a-B+n],a): print('%x %s %s'%(i.address,i.mnemonic,i.op_str))
raw(0x492dd0,0x90)       # end of the evaluator and its jump table
o=0x492e30-B; print('table around 492e30:',[hex(struct.unpack_from('<I',d,o+4*k)[0]) for k in range(-30,20)])
raw(0x4b0820,0x60)
