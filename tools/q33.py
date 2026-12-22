import sys,struct,re; sys.path.insert(0,'.')
from hbm import *
I=Img(sys.argv[1]); d=I.d
def start(a):
    o=a-B
    while not (d[o-1]==0xCC and d[o-2]==0xCC): o-=1
    return o+B
for m in re.finditer(rb'(HMControl|DebugKeys|FreeCam\w*|\w+)=\{[ -~]{40,}',d[0x350000:0x480000]):
    print(hex(m.start()+0x350000+B),m.group().decode()[:4200]); print()
print('camera modes')
for n in ('ZHM3CameraBase','ZHM3CameraConsole','ZHM3CameraObservation','ZHM3CameraPositional','ZHM3CameraDialog','ZHM3CameraBullet','ZHM3CameraScope','ZHM3Camera1stPerson'):
    for v,k in I.names.items():
        if k==n: print(n,hex(v),[hex(x) for x in I.vt(v,12)])
for f in (0x44b0d0,0x44b020):
    r={}
    for c in I.callers(f):
        c=int(str(c),16) if not isinstance(c,int) else c
        # nearest preceding  mov ecx, imm32 = the handle
        o=c-B; h=None
        for k in range(1,24):
            if d[o-k]==0xB9 and 0x800000<=struct.unpack_from('<I',d,o-k+1)[0]<0xA00000: h=struct.unpack_from('<I',d,o-k+1)[0]; break
        nm='?'
        if h:
            p=struct.unpack_from('<I',d,h-B)[0]
            if B<=p<B+len(d): nm=d[p-B:p-B+40].split(b'\0')[0].decode('latin1')
        r.setdefault(hex(start(c)),[]).append(nm)
    print(hex(f)); [print('  ',k,v) for k,v in r.items()]
