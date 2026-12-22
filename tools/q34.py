import sys,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); d=I.d
print('47 slot 5a4',[hex(I.vt(0x78FE8C,0x5a4//4+1)[-1])]); print('\n'.join(I.dis(I.vt(0x78FE8C,0x5a4//4+1)[-1],0x30)[:10]))
i=0x1000; n=0
print('alloc size of ZHM3Camera: callers of ctor 5df940-ish')
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
c=start(0x5df947); print(hex(c)); 
for x in I.callers(c):
    x=int(str(x),16) if not isinstance(x,int) else x
    print(hex(x)); print('\n'.join(I.dis(x-0x30,0x38)[-16:]))
print('camera geom slot 9c'); s=I.vt(0x78CF5C,0x9c//4+1)[-1]; print(hex(s)); print('\n'.join(I.dis(s,0x60)[:25]))
