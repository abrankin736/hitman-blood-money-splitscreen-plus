import sys; sys.path.insert(0,'.')
from hbm import *
import capstone
I=Img(sys.argv[1]); md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
for i in md.disasm(I.d[0x92950:0x92b00],0x492950): print('%x %s %s'%(i.address,i.mnemonic,i.op_str))
for vt,name in I.names.items():
    H=I.vt(vt,40)
    if 0x492950 in H or 0x473520 in H: print(name,hex(vt),[hex(i*4) for i,a in enumerate(H) if a in(0x492950,0x473520)])
print('callers 473520',[hex(x) if isinstance(x,int) else x for x in I.callers(0x473520)][:30])
print('refs 492950',[hex(x) if isinstance(x,int) else x for x in I.refs(0x492950)][:30])
