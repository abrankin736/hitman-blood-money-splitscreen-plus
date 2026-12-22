import sys,struct,re; sys.path.insert(0,'.')
from hbm import *
from collections import defaultdict
I=Img(sys.argv[1]); d=I.d
# handles: "push name; mov ecx, handle; ... call/jmp 44b000"
H={}
for m in re.finditer(rb'\x68(....)\xb9(....)[\xe8\xe9](....)',d[0x1000:0x350000],re.S):
    a=m.start()+0x1000+B; n,h=struct.unpack('<I',m.group(1))[0],struct.unpack('<I',m.group(2))[0]; t=(a+15+struct.unpack('<i',m.group(3))[0])&0xffffffff
    if t==0x44b000: H[h]=I.cstr(n)
print(len(H),'handles')
use=defaultdict(lambda: defaultdict(list))
for m in re.finditer(rb'\xb9(....)\xe8(....)',d[0x1000:0x350000],re.S):
    a=m.start()+0x1000+B; h=struct.unpack('<I',m.group(1))[0]
    if h in H: t=(a+10+struct.unpack('<i',m.group(2))[0])&0xffffffff; use[t][h].append(a+5)
for t,g in sorted(use.items(),key=lambda x:-len(x[1])):
    print('== reader %x: %d actions'%(t,len(g)))
    if t!=0x44b000: print('  ',', '.join('%s(%s)'%(H[h],' '.join('%x'%x for x in l[:3])) for h,l in sorted(g.items()) if any(0x5e0000<=x<0x640000 for x in l)))
