import sys; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); H=I.vt(0x78FE8C,413)
print('slot100 %x slot70 %x slotfc %x slot104 %x'%tuple(H[o//4] for o in (0x100,0x70,0xfc,0x104)))
for a,n in ((0x5eb090,0x70),(0x537c80,0x40),(0x5355a0,0x40)): print('### %x'%a); print('\n'.join(I.dis(a,n)[:40]))
print('PostFilterAnim refs',[hex(x) if isinstance(x,int) else x for x in I.refs(0x778938)])
