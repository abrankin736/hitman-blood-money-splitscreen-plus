# Models packed in a mission that none of its objects uses, with their size and pictures. usage: models.py <game folder>
import zipfile,struct,zlib,re,collections,sys
from concurrent.futures import ProcessPoolExecutor
G=sys.argv[1]+'/Scenes/'
I=lambda d,o,n:struct.unpack_from(f'<{n}I',d,o)
def one(l):
    z=zipfile.ZipFile(f'{G}{l}/{l}_main.ZIP'); g=lambda e:z.read([n for n in z.namelist() if n.endswith('_main.'+e)][0])
    N,PRM,M,T=g('BUF'),g('PRM'),g('MAT'),g('TEX'); GEO=zlib.decompressobj(-15).decompress(g('GMS')[9:]); tab,cnt=I(PRM,0,2)
    rows=[I(PRM,tab+16*k,4) for k in range(cnt)]; ch=lambda k:PRM[rows[k][0]:rows[k][0]+rows[k][1]]
    tn={}
    o1=I(T,0,1)[0]
    for x in I(T,o1,2048):
        if x: tn[I(T,x+12,1)[0]]=T[x+36:T.index(b'\0',x+36)].decode('latin1')
    b,d=I(M,4,1)[0],I(M,12,1)[0]; mo=[x for x in I(M,b,(d-b)//4)]
    so=sorted(set(x for x in mo if x))
    def mat(k):
        if k>=len(mo) or not mo[k]: return '?'
        a=mo[k]; e=next((x for x in so if x>a),b); q=M[a:e]; ids=[tn[v] for v in I(q,0,len(q)//4) if v in tn and v>127]
        return ids
    used=set(); names={}
    for o in range(0,len(GEO)-64,4):
        w=I(GEO,o,6)
        if 0<w[0]<len(N) and N[w[0]-1]==0 and 32<N[w[0]]<127 and 0<w[3]<cnt: used.add(w[3])
    allu=set(I(GEO,0,len(GEO)//4))
    mods=[k for k in range(1,cnt) if rows[k][1]==64 and (I(PRM,rows[k][0],1)[0]&0xFFFF) in(0x0100,) ]
    kinds=collections.Counter(hex(I(PRM,rows[k][0],1)[0]) for k in range(1,cnt) if rows[k][1]>=64)
    out=[]
    for k in mods:
        if k in used or k in allu: continue
        c=ch(k); 
        try: ps=I(ch(I(c,0x18,1)[0]),0,I(c,0x14,1)[0])
        except Exception: continue
        tx=[]; pts=0
        for p in ps:
            if not p or p>=cnt: continue
            q=ch(p); 
            if len(q)<44: continue
            t=mat(struct.unpack_from('<H',q,0x12)[0]); tx+= [t[0] if t else '-'] if t!='?' else ['?']
            try: pts+=I(ch(I(ch(I(q,0x28,1)[0]),0,1)[0]),0,1)[0]
            except Exception: pass
        out.append((k,pts,struct.unpack_from('<6f',c,0x20),tuple(dict.fromkeys(tx))))
    return l,cnt,len(mods),len(used),kinds.most_common(5),out
if __name__=='__main__':
    L='M00 M01 M02 M03 M04 M05 M06 M08 M09 M10 M11 M12 M13'.split()
    with ProcessPoolExecutor(4) as ex: R=list(ex.map(one,L))
    for l,c,m,u,k,o in R:
        print(l,c,'pieces',m,'models',u,'numbers used; nobody uses',len(o),k[:3])
        for r in sorted(o,key=lambda r:-r[1])[:6]: print('   ',r[0],r[1],'pts',[round(r[2][3+j]-r[2][j]) for j in range(3)],[x[-40:] for x in r[3][:3]])
