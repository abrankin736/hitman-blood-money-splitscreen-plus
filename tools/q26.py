import sys; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1])
def cs(f): return [int(str(c),16) if not isinstance(c,int) else c for c in I.callers(f)]
for a,n in ((0x44b0d0,0x60),(0x62d3a0,0x40),(0x62d030,0x40)): print('### %x'%a); print('\n'.join(I.dis(a,n)[:34]))
c=cs(0x44b0d0); print(len(c),'callers of 44b0d0',[hex(x) for x in c][:60])
for f in (0x44b000,0x44b040,0x44b080,0x44b0a0,0x44b100,0x44b130,0x44b160,0x44b190): print(hex(f),len(cs(f)),[hex(x) for x in cs(f)][:8])
H=I.vt(0x78FE8C,413); print('hitman update slots',[(hex(o),hex(H[o//4])) for o in (0x158,0x15c,0x160,0x164)])
