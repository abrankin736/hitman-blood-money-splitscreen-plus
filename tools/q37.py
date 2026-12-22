import sys,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); d=I.d
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
for f in (0x4702b0,0x470730,0x4707e0,0x474390,0x478e60,0x46fa00):
    print(hex(f),'called from',[hex(start(int(str(c),16) if not isinstance(c,int) else c)) for c in I.callers(f)][:12],'in tables',[hex(x) if isinstance(x,int) else x for x in I.refs(f)][:6])
