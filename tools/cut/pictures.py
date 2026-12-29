# Pictures packed in the levels that no material and no other file names. usage: pictures.py <game folder>
import zipfile,struct,glob,os,sys,collections
from concurrent.futures import ProcessPoolExecutor
G=sys.argv[1]+'/Scenes/'
def one(f):
    z=zipfile.ZipFile(f); N=[n for n in z.namelist()]
    g=lambda k:next((z.read(n) for n in N if n.upper().endswith(k)),b'')
    t=g('.TEX')
    if len(t)<32: return f,[]
    m=g('.MAT'); o1=struct.unpack('<I',t[:4])[0]
    off=[x for x in struct.unpack('<2048I',t[o1:o1+8192]) if x]
    ids=set()
    for s in range(0,len(m)-3,4): ids.add(struct.unpack_from('<I',m,s)[0])
    other=b''.join(z.read(n) for n in N if n.upper()[-4:] in('.PRP','.BUF','.XML','.GMS','.SGP')).lower()
    r=[]
    for o in off:
        size,a,b,i,h,w=struct.unpack_from('<I4s4sI2H',t,o); e=t.index(b'\0',o+36); nm=t[o+36:e].decode('latin1')
        used=i in ids; named=nm.lower().split('/')[-1].encode() in other
        r.append((nm,i,w,h,used,named))
    return os.path.relpath(f,G),r
if __name__=='__main__':
    fs=sorted(glob.glob(G+'**/*.ZIP',recursive=True))
    with ProcessPoolExecutor(4) as ex: R=dict(ex.map(one,fs))
    A=collections.defaultdict(lambda:[set(),0,0,(0,0)])
    for f,r in R.items():
        for nm,i,w,h,u,n in r: x=A[nm]; x[0].add(os.path.basename(f)[:8]); x[1]|=u; x[2]|=n; x[3]=(w,h)
    print(len(R),'files',len(A),'names; not in any material',sum(not v[1] for v in A.values()),'nor named',sum(not v[1] and not v[2] for v in A.values()))
    un=sorted((k,v) for k,v in A.items() if not v[1] and not v[2])
    for k,v in un: print(k,v[3],' '.join(sorted(v[0]))[:60])
    g=collections.Counter(k.rsplit('/',1)[0] for k,v in un); print(g.most_common(45))
