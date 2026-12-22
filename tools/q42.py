import re,sys,struct
from hbm import Img,B,CODE_END
I=Img(sys.argv[1]); fl=lambda x: struct.pack('<f',x)
import bisect
def fn(a): return I.starts[bisect.bisect_right(I.starts,a)-1]
print('ZOSD vt first/last', [hex(x) for x in I.vt(0x79efe4,120)][:6], [hex(x) for x in I.vt(0x79efe4,120)][-14:])
# InitElementPositions: uses 101.0 and 76.0 and 124.0 constants
def constaddrs(v): return [a for a in I.refs(struct.unpack('<I',fl(v))[0]) if a>0x750000]
C={v:constaddrs(v) for v in (101.0,48.0,76.0,124.0,61.0,38.0)}
from collections import defaultdict
hit=defaultdict(set)
for v,l in C.items():
    for a in l:
        for r in I.refs(a):
            if r<CODE_END: hit[fn(r)].add(v)
    for r in I.refs(struct.unpack('<I',fl(v))[0]):
        if r<CODE_END: hit[fn(r)].add(v)
for f,s in sorted(hit.items(),key=lambda x:-len(x[1]))[:6]: print('layout?',hex(f),sorted(s))
# engine data: functions touching the unload: search the ZHM3LevelControl for UnloadScene callers via common callee
vt=I.vt(0x75fd34,81); print('ZEngineDataBase vt',[hex(x) for x in vt])
