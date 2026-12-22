import sys; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1])
for a,n in ((0x4c4790,0x90),(0x4c4820,0x50),(0x4c4740,0x50),(0x4e5010,0x60),(0x4613b0,0x30)): print('### %x'%a); print('\n'.join(I.dis(a,n)[:50]))
names=[(k,v) for k,v in I.names.items() if 'ilter' in str(v) or 'ilter' in str(k)] if isinstance(I.names,dict) else ''
print(names[:20])
