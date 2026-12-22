import sys; sys.path.insert(0,'.')
from hbm import *
import re,struct
I=Img(sys.argv[1]); H=I.vt(0x78FE8C,413); PL=I.vt(0x7760E4,413)
print('slots of 527520:',[hex(i*4) for i,a in enumerate(H) if a==0x527520],[hex(i*4) for i,a in enumerate(PL) if a==0x527520])
for o in (0x148,0x14c,0x150,0x154): print('stage slot %x hitman %x player %x'%(o,H[o//4],PL[o//4]))
d=open(sys.argv[1],'rb').read()
# mov [reg+disp32],reg / imm with disp 0x5d0/4/8
for disp in (0x5d0,0x5d4,0x5d8):
    pat=struct.pack('<I',disp); i=0x1000; out=[]
    while True:
        i=d.find(pat,i,0x350000)
        if i<0: break
        if d[i-2] in (0x89,0xc7) and 0x80<=d[i-1]<0xc0: out.append(hex(i-2+0x400000))
        i+=1
    print('writes +%x'%disp,out)
