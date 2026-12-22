import sys,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); d=I.d
def cs(f): return [int(str(c),16) if not isinstance(c,int) else c for c in I.callers(f)]
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
# which classes own the camera functions
want=[0x5d5e10,0x5de8f0,0x5deb70,0x5deb90,0x5debc0,0x5deea0,0x5df110,0x5df1e0,0x5dfa50,0x5dfb00,0x5e0b30,0x5e0b60,0x5e0c90,0x5d9ed0]
for v,n in I.names.items():
    if 'amera' not in n: continue
    H=I.vt(v,160); g=[(hex(i*4),hex(a)) for i,a in enumerate(H) if a in want]
    if g: print(n,hex(v),g)
for w in want: print(hex(w),'called from',[hex(start(c)) for c in cs(w)][:6])
b=cs(0x44b020); hit=sorted({start(x) for x in b}); print(len(b),'button reads; in 47 code:',[hex(x) for x in hit if 0x5e0000<=x<0x640000 or 0x515000<=x<0x52a000])
