import sys,struct,re; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); d=I.d
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
for name in (b'ZGEOM_ClothTracker\0',b'ZGEOM_PhysicsLinkage\0',b'PhysicsLinkage\0'):
    for m in re.finditer(re.escape(name),d):
        a=m.start()+B; r=[x if isinstance(x,int) else int(str(x),16) for x in I.refs(a)]
        print(name,hex(a),'refs',[hex(x) for x in r][:8])
        if name.startswith(b'ZGEOM_Cloth'):
            for x in r[:2]:
                if 0x401000<=x<0x750000: print('\n'.join(I.dis(x-0x28,0x50)[:26])); print()
H=I.vt(0x78FE8C,0x140//4); print([(hex(i*4),hex(a)) for i,a in enumerate(H) if 0xf0<=i*4<0x130])
for i in (0xf4,0xf8,0xfc,0x100,0x104,0x108): print(hex(i)); print('\n'.join(I.dis(H[i//4],0x50)[:22]))
