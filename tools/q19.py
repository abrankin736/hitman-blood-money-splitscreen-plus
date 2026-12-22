import sys; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1])
for k,v in I.names.items():
    if v in('ZHM3CameraClass','ZHitman3ControlConsole','ZHitman3ControlMouse','ZCAMERA') or ('Control' in v and 'itman' in v) or 'CameraClass' in v:
        H=I.vt(k,160); print(v,hex(k),len(H),[hex(i*4)+'='+hex(a) for i,a in enumerate(H) if 0x590000<=a<0x596000 or 0x5dc000<=a<0x5e1000 or 0x62a000<=a<0x62f000][:60])
print('0x62ce40 callers',[hex(x) if isinstance(x,int) else x for x in I.callers(0x62ce40)])
