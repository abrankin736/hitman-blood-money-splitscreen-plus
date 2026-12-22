import sys,struct; sys.path.insert(0,'.')
from hbm import *
from collections import Counter
I=Img(sys.argv[1]); d=I.d
V=[k for k,v in I.names.items() if v=='ZHM3CameraClass'][0]; H=I.vt(V,153); C0=I.vt([k for k,v in I.names.items() if v=='ZCAMERA'][0],152)
print('camera class own functions',[(hex(i*4),hex(a)) for i,a in enumerate(H) if i>=len(C0) or C0[i]!=a])
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
for off in (0xa40,0xa20):
    pat=struct.pack('<I',off); c=Counter(); i=0x1000
    while (i:=d.find(pat,i,0x350000))>=0:
        if 0x80<=d[i-1]<0xc0 and (d[i-1]&7)!=4: c[start(i+B)]+=1
        i+=1
    print('uses of +%x: %d places in %d functions'%(off,sum(c.values()),len(c)),'| camera code:',[(hex(k),n) for k,n in sorted(c.items()) if 0x5d0000<=k<0x5e1000 or 0x590000<=k<0x593000])
print('\n'.join(I.dis(0x44b020,0xb0)[:50]))
