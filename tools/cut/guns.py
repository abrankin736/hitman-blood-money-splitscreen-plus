# which mission really uses which gun: how often the objects' properties (.PRP) point to it. usage: guns.py <game folder> [mission for details]
import sys,struct,collections,re,os,glob; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from scan import Level
from concurrent.futures import ProcessPoolExecutor
SIZE={1:4,2:0,3:4,4:4,5:1,6:1,7:1,8:2,9:4,10:4,11:8,12:4,14:4,16:4,0x7c:0,0x7d:0,0x7e:0,0x7f:0}
GUN=re.compile(r'(?:^|[\\/])((?:Gun|Rifle|SMG|SniperRifle|Custom|Item_GunMauser|Item_Rifle)_(?!.*Clip)[A-Za-z0-9_]+)$')
def tokens(p):  # the stream as (kind, value)
    n,z=struct.unpack_from('<2I',p,23); st=[x.decode('latin1') for x in p[31:31+z].split(b'\0')]; q=31+z+4; out=[]
    while q<len(p):
        k=p[q]&0x7f; q+=1
        if k==13: out.append((k,None)); q+=4+struct.unpack_from('<I',p,q)[0]; continue
        if k==15:  # a list of names
            l,=struct.unpack_from('<I',p,q); out+=[(12,st[i]) for i in struct.unpack_from('<%dI'%l,p,q+4)]; q+=4+4*l; continue
        if k not in SIZE: raise SystemExit('unknown kind %#x at %#x, before %s'%(k,q-1,out[-6:]))
        s=SIZE[k]; v=int.from_bytes(p[q:q+s],'little'); q+=s; out.append((k,st[v] if k in(12,14) else v))
        if k==0x7f: break
    return out
def level(z):
    c=collections.Counter(); T=tokens(Level(z).R['PRP'])
    for k,v in T:
        if k in(12,14):
            m=GUN.search(v)
            if m: c[m[1]]+=1
    return os.path.basename(z)[:3],c,len(T)
if __name__=='__main__':
    Z=sorted(glob.glob(sys.argv[1]+'/Scenes/M??/M??_main.ZIP')); 
    if len(sys.argv)>2:
        T=tokens(Level([z for z in Z if sys.argv[2] in z][0]).R['PRP'])
        for i,(k,v) in enumerate(T):
            if k in(12,14) and GUN.search(v): print(v[-34:],'|',[x for y,x in T[max(0,i-60):i] if y in(12,14) and x][-5:],'|',T[i-3:i])
        raise SystemExit
    with ProcessPoolExecutor(4) as X: R=list(X.map(level,Z))
    names=sorted({n for _,c,_ in R for n in c}); print('%-32s'%'',*[l for l,_,_ in R])
    for n in names: print('%-32s'%n,*['%3d'%c[n] if c[n] else '  .' for _,c,_ in R])
