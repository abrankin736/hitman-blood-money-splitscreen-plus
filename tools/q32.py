import sys,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); d=I.d
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
def cs(f): return [int(str(c),16) if not isinstance(c,int) else c for c in I.callers(f)]
for f in (0x44b0d0,0x44b020): print(hex(f),'read from',sorted({hex(start(c)) for c in cs(f)}))
print('constructor area'); print('\n'.join(I.dis(0x5df900,0xa0)[:50]))
import re
for pat in (rb'[ -~]*Pause[ -~]*',rb'[ -~]*InGameMenu[ -~]*',rb'[ -~]*IngameMenu[ -~]*'):
    print(pat,sorted({m.group().decode()[:60] for m in re.finditer(pat,d[0x350000:0x480000])})[:40])
print('classes',[ (n,hex(v)) for v,n in I.names.items() if any(k in n for k in ('Menu','Pause'))][:40])
