import sys; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1])
for a,n in ((0x5f8190,0x60),(0x5eb840,0x40)): print('### %x'%a); print('\n'.join(I.dis(a,n)[:40]))
for f in (0x5f7fd0,): print('callers %x'%f,[hex(x) if isinstance(x,int) else x for x in I.callers(f)])
import re,struct
d=I.d
for disp in (0xb50,):
    pat=struct.pack('<I',disp); i=0x1000; out=[]
    while (i:=d.find(pat,i,0x350000))>=0:
        if d[i-2] in (0x89,0xc7) and 0x80<=d[i-1]<0xc0: out.append(hex(i-2+0x400000))
        i+=1
    print('writes +%x'%disp,out)
