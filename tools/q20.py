import sys; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); d=I.d
def start(a):      # back to the padding before the function
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
for a in (0x4929a3,0x484980,0x4a5245,0x4a6a18,0x4b0849,0x4b0c58,0x496160): print(hex(a),'in',hex(start(a)),'callers',[hex(x) if isinstance(x,int) else x for x in I.callers(start(a))][:6],'refs',[hex(x) if isinstance(x,int) else x for x in I.refs(start(a))][:6])
H=I.vt([k for k,v in I.names.items() if v=='ZTie'][0],140); P=I.vt([k for k,v in I.names.items() if v=='ZSTDOBJ'][0],140)
print('ZTie own functions',[(hex(i*4),hex(a)) for i,a in enumerate(H) if i>=len(P) or P[i]!=a])
