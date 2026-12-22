import sys,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1])
for a,n in ((0x4311a0,0x40),(0x5ead70,0x90),(0x438fc0,0x40),(0x4326b0,0x40),(0x431af0,0x20)): print('### %x'%a); print('\n'.join(I.dis(a,n)[:45]))
print('callers 4311a0',[hex(x) if isinstance(x,int) else x for x in I.callers(0x4311a0)][:40])
H=I.vt(0x78FE8C,413); print('slot18c %x 190 %x 3bc %x 21c %x 110 %x'%tuple(H[o//4] for o in (0x18c,0x190,0x3bc,0x21c,0x110)))
