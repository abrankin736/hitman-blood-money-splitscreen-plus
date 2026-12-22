import sys; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1])
vt=[k for k,v in I.names.items() if v=='ZBoxPrimitive']; print('vt',[hex(x) for x in vt])
for v in vt:
    H=I.vt(v,140); G=I.vt(0x7760E4,140); print('len',len(H),[(hex(i*4),hex(a)) for i,a in enumerate(H) if 0x57e000<=a<0x581000])
print('\n'.join(I.dis(0x57fdf0,0x40)))
