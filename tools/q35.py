import sys,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1])
H=I.vt(0x7818CC,170); base=I.vt([k for k,v in I.names.items() if v=='ZSTDOBJ'][0],150)
print('tie own slots',[(hex(i*4),hex(a)) for i,a in enumerate(H) if i>=len(base) or base[i]!=a])
print('refs to tie vt',[hex(x) if isinstance(x,int) else x for x in I.refs(0x7818CC)])
