import sys; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1])
for a,n in ((0x492940,0x80),(0x473510,0x40),(0x490b70,0x40),(0x496130,0x50)): print('### %x'%a); print('\n'.join(I.dis(a,n)[:45]))
