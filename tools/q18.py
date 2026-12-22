import sys,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); d=I.d
for disp in (0x180,):
    pat=struct.pack('<I',disp); i=0x68000; out=[]
    while (i:=d.find(pat,i,0xd0000))>=0:
        if d[i-2] in (0x89,0xc7) and 0x80<=d[i-1]<0xc0: out.append(hex(i-2+0x400000))
        i+=1
    print('writes +%x'%disp,out)
import re
# jump tables pointing at 4929a3/492995
for t in (0x492995,0x4929a3,0x492950): print(hex(t),[hex(x) if isinstance(x,int) else x for x in I.refs(t)])
