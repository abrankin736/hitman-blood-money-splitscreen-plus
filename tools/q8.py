import sys,re; sys.path.insert(0,'.')
from hbm import *
import capstone
I=Img(sys.argv[1]); print('### 5268d0'); print('\n'.join(I.dis(0x5268d0,0x40)))
# functions that call slot 0xC with no stack args and soon after slot 0x10 (loader order)
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32); d=I.d
hits=[]
for m in re.finditer(rb'\xff[\x50\x52\x51\x53\x55\x56\x57]\x0c',d[0x1000:0x350000]):
    a=m.start()+0x1000; w=d[a+3:a+0x90]
    if re.search(rb'\xff[\x50\x52\x51\x53\x55\x56\x57]\x10',w): hits.append(a+B)
print(len(hits),[hex(h) for h in hits][:80])
G=I.vt(0x7760E4,8); print([hex(x) for x in G])
