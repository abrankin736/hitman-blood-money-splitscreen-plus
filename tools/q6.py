import sys,re; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); H=I.vt(0x78FE8C,413)
for o in range(0x610,0x640,4): print('slot %x = %x'%(o,H[o//4]))
# any instruction with displacement 0x5d0..0x5d8 inside hitman/player code
for a in sorted(set(H)):
    try: L=I.dis(a,0x1800)
    except Exception: continue
    for l in L:
        if re.search(r'\+ 0x5d[048]\]',l) or re.search(r'\*4 \+ 0x5d',l): print('in %x (slots %s): %s'%(a,[hex(i*4) for i,x in enumerate(H) if x==a][:2],l))
