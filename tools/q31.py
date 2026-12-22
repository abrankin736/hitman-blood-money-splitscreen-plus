import sys,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); d=I.d
H=I.vt(0x78c99c,60); print('ZHM3Camera',[(hex(i*4),hex(a)) for i,a in enumerate(H)])
print('\n'.join(I.dis(0x5dfa50,0xa0)[:60]))
pat=struct.pack('<I',0xb50); i=0x1000; out=[]
while (i:=d.find(pat,i,0x350000))>=0: out.append(hex(i+B)); i+=1
print('uses of +b50',len(out),out[:60])
print('refs 9c98-ish ZHM3Camera vt',[hex(x) if isinstance(x,int) else x for x in I.refs(0x78c99c)])
