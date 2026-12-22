import sys,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1])
for k,v in I.names.items():
    if 'PhysicsLink' in v: print(v,hex(k),[(hex(i*4),hex(a)) for i,a in enumerate(I.vt(k,48))])
