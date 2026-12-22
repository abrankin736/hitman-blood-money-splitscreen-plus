import sys; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); H=I.vt(0x76517c,40); print('deformer vt',[hex(x) for x in H][:24])
print('refs 76517c',[hex(x) if isinstance(x,int) else x for x in I.refs(0x76517c)])
print('names',[(hex(k),v) for k,v in I.names.items() if 'eform' in v or 'Skin' in v][:20])
import capstone
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
for i in md.disasm(I.d[0x73480:0x735f0],0x473480): print('%x %s %s'%(i.address,i.mnemonic,i.op_str))
for f in H[:14]: print('%x callers'%f,[hex(x) if isinstance(x,int) else x for x in I.callers(f)][:8])
