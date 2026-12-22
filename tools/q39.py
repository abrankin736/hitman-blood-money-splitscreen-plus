import sys,struct; sys.path.insert(0,'.')
from hbm import *
import pefile
I=Img(sys.argv[1]); d=I.d
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
print('\n'.join(I.dis(0x451160,0x90)[:45]))
# window procedure: look for cmp with WM_ACTIVATE(6)/WM_ACTIVATEAPP(1C) near DefWindowProc style code
for a in (0x45481b,0x451520): print(hex(start(a))); print('\n'.join(I.dis(start(a),0xa0)[:40]))
