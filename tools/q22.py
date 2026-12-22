import sys,re,struct; sys.path.insert(0,'.')
from hbm import *
import capstone
I=Img(sys.argv[1]); d=I.d; md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
hits=[m.start()+0x68000+B for m in re.finditer(rb'\x83[\x78-\x7f]\x14\x04',d[0x68000:0xd0000])]
S=sorted({start(h) for h in hits}); print('cmp [r+14],4:',[(hex(h),hex(start(h))) for h in hits])
for s in S: print('%x callers'%s,[hex(x) if isinstance(x,int) else x for x in I.callers(s)][:8],'refs',[hex(x) if isinstance(x,int) else x for x in I.refs(s)][:6])
print('names shadow',[(hex(k),v) for k,v in I.names.items() if 'hadow' in v or 'Projector' in v])
print('entry classes',[(hex(k),v) for k,v in I.names.items() if v.startswith('ZRenderEntry') and 'D3D' in v])
print('strings',[(hex(m.start()+B),m.group().decode()) for m in re.finditer(rb'[ -~]*[Ss]hadow[ -~]*',d[0x350000:0x410000])][:0])
seen=set()
for m in re.finditer(rb'[ -~]{0,40}[Ss]hadow[ -~]{0,30}',d[0x350000:0x410000]):
    t=m.group().decode()
    if t not in seen and len(seen)<60: seen.add(t); print(hex(m.start()+0x350000+B),t)
