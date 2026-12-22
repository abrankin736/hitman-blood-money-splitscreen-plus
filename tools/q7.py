import sys,re,struct; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); d=I.d
def vcalls(off):   # call [reg+off]
    out=[]
    for r in range(8):
        if r==4: continue
        for pat in (bytes([0xFF,0x90+r])+struct.pack('<I',off),)+((bytes([0xFF,0x50+r,off]),) if off<0x80 else ()):
            i=0x1000
            while (i:=d.find(pat,i,0x350000))>=0: out.append(i+B); i+=1
    return sorted(out)
for o in [int(x,16) for x in sys.argv[2:]]: print("call slot %x:"%o,[hex(a) for a in vcalls(o)][:40])
H=I.vt(0x78FE8C,413); print("slots",[(hex(o),hex(H[o//4])) for o in range(0,0x40,4)])
