import sys,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); d=I.d
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
for off in (0x314,0x318):
    pat=struct.pack('<I',off); i=0x1000; s={}
    while (i:=d.find(pat,i,0x350000))>=0:
        if 0x80<=d[i-1]<0xc0: s.setdefault(hex(start(i+B)),0); s[hex(start(i+B))]+=1
        i+=1
    print(hex(off),s)
print('\n'.join(I.dis(0x446620,0x30)[:14]))
print('callers of 0x57efa0 (gravity) =>', [hex(start(int(str(c),16) if not isinstance(c,int) else c)) for c in I.callers(0x57efa0)])
