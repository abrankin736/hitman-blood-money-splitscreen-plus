import sys,re,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); print('\n'.join(I.dis(0x473030,0xc0)[:70]))
print('callers 473030',[hex(x) if isinstance(x,int) else x for x in I.callers(0x473030)])
print('### tail 472ff0..'); 
for c in [x for x in I.callers(0x473030)]:
    a=c if isinstance(c,int) else int(str(c),16); print('--- before call %x'%a); print('\n'.join(I.dis(a-0x20,0x30,False)[:16]))
