# What lies in Blood Money's level files with nothing pointing to it: models without an object, materials without a model, textures
# without a material. Reads only. usage: scan.py <level zip>
import zipfile,struct,zlib,re,sys,json,os
def load(z):
    Z=zipfile.ZipFile(z); R={}
    for n in Z.namelist():
        e=n.upper().rsplit('.',1)[-1]
        if e in('PRM','GMS','BUF','TEX','MAT','PRP'): R[e]=Z.read(n)
    R['G']=zlib.decompressobj(-15).decompress(R['GMS'][9:]); return R
class Level:
    def __init__(s,z):
        s.R=load(z); s.p=s.R['PRM']; s.g=s.R['G']; s.b=s.R['BUF']; o,n=struct.unpack_from('<2I',s.p); s.n=n
        s.D=[struct.unpack_from('<4I',s.p,o+16*i) for i in range(n)]
        gt=struct.unpack_from('<I',s.g)[0]; s.geoms=[]
        for i in range(struct.unpack_from('<I',s.g,gt)[0]):
            f=struct.unpack_from('<16I',s.g,(struct.unpack_from('<I',s.g,gt+4+8*i)[0]&0xffffff)*4); s.geoms.append((s.name(f[0]),f))
    def name(s,o): return s.b[o:s.b.find(b'\0',o)].decode('latin1') if o<len(s.b) else '?'
    def c(s,k): o,l,_,_=s.D[k]; return s.p[o:o+l]
    def U(s,k,f,o=0): return struct.unpack_from('<'+f,s.c(k),o)
    def models(s):
        for k in range(1,s.n):
            q=s.c(k)
            if len(q)==64 and q[1]==1 and struct.unpack_from('<H',q,2)[0]==7:
                h=struct.unpack_from('<8I6f',q)
                if h[6]<s.n and 0<h[5]<4096 and len(s.c(h[6]))>=4*h[5]: yield k,h
    def parts(s,h):
        for q in s.U(h[6],'%dI'%h[5]):
            if 0<q<s.n and len(s.c(q))>=64 and struct.unpack_from('<H',s.c(q),2)[0]==8: yield q,s.c(q)
    def textures(s):
        t=s.R['TEX']; a,=struct.unpack_from('<I',t); T={}
        for i,o in enumerate(struct.unpack_from('<2048I',t,a)):
            if o: T[i]=(t[o+36:t.find(b'\0',o+36)].decode('latin1'),o)+struct.unpack_from('<4sIHH',t,o+4+4-4+0)[:0]+struct.unpack_from('<2H',t,o+16)
        return T
if __name__=='__main__':
    L=Level(sys.argv[1]); used={f[3] for _,f in L.geoms}; M=list(L.models()); lost=[(k,h) for k,h in M if k not in used]
    mats=set(); tri={}
    for k,h in M:
        for q,d in L.parts(h): mats.add(struct.unpack_from('<H',d,18)[0])
    m=L.R['MAT']; h=struct.unpack_from('<8I',m)
    print(os.path.basename(sys.argv[1]),'objects',len(L.geoms),'models',len(M),'without object',len(lost),'materials used',len(mats),'textures',len(L.textures()),'mat head',[hex(x) for x in h[:4]])
