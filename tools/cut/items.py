# draws the things that lie only in the hideout's file; needs the r_*.json of scan2.py in the current folder. The picture shows
# models of the game: never into the repository. usage: items.py <picture>
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from scan import *
import numpy as np, glob, json, collections
from PIL import Image,ImageDraw
SC='C:/Program Files (x86)/Steam/steamapps/common/Hitman Blood Money/Scenes/'
L=Level(SC+'hideout/hideout_main.ZIP'); T=L.textures(); t=L.R['TEX']; m=L.R['MAT']; I=struct.unpack_from('<2048I',m,struct.unpack_from('<2I',m)[1])
have=set()
for f in glob.glob('r_*.json'):
    j=json.load(open(f))
    if j['level'] not in('hideout','HitmanBloodMoney.ZIP'): have|={i[0] for i in j['items']}|set(j['geoms'])
def tags(o,d=0):
    c,v,n,ty=struct.unpack_from('<4I',m,o)
    if ty==3 and d<8:
        for i in range(n): yield from tags(v+16*i,d+1)
    elif ty==2: yield struct.pack('>I',c).decode('latin1'),v
memo={}
def tex(i):
    if i in memo: return memo[i]
    o=T[i][1]; size,k,_,_,h,w,mips=struct.unpack_from('<I4s4sIHHI',t,o); s=t.find(b'\0',o+36); ms,=struct.unpack_from('<I',t,s+1); d=t[s+5:s+5+ms]
    try:
        if k==b'1TXD': im=Image.frombytes('RGBA',(w,h),d,'bcn',1)
        elif k==b'3TXD': im=Image.frombytes('RGBA',(w,h),d,'bcn',2)
        elif k==b'ABGR': a=np.frombuffer(d,np.uint8)[:w*h*4].reshape(h,w,4); im=Image.fromarray(a.copy(),'RGBA')
        elif k==b'NLAP':
            q=s+5+ms
            for _ in range(mips-1): q+=4+struct.unpack_from('<I',t,q)[0]
            n,=struct.unpack_from('<I',t,q); pal=np.frombuffer(t,np.uint8,n*4,q+4).reshape(-1,4); im=Image.fromarray(pal[np.frombuffer(d,np.uint8)%n].reshape(h,w,4),'RGBA')
        else: im=None
    except Exception: im=None
    memo[i]=np.asarray(im.convert('RGB'),float) if im else None; return memo[i]
def mat(i):
    for c,v in tags(struct.unpack_from('<I',m,I[i]+28)[0]):
        if v in T and c not in('ENAB',) and tex(v) is not None: return tex(v)
def model(k):
    out=[]
    for q,d in L.parts(struct.unpack('<8I6f',L.c(k)[:56])):
        if len(d)>14 and d[14] and not d[14]&1: continue
        w=struct.unpack_from('<16I',d); lst=L.U(w[10],'I')[0]; nv,vk,_,ik=L.U(lst,'4I'); vb=L.c(vk); st=next((s for s in(40,52,36,16) if 0<=len(vb)-nv*s<16),0)
        if st not in(40,52): continue
        uvo=20 if st==40 else 40
        P=np.array([struct.unpack_from('<3f',vb,st*j) for j in range(nv)]); UV=np.array([struct.unpack_from('<2f',vb,st*j+uvo) for j in range(nv)]); n=L.U(ik,'2H')[1]; F=np.array(L.U(ik,'%dH'%n,4)).reshape(-1,3); out.append((P,UV,F,mat(struct.unpack_from('<H',d,18)[0])))
    seen=[x for x in out if x[3] is not None]; return seen or out
def draw(M,S=230):
    A=np.vstack([p for p,*_ in M]); mid=(A.min(0)+A.max(0))/2; ext=A.max(0)-A.min(0); o=np.argsort(-ext)  # broad side to the eye, a little from above
    B=np.eye(3)[o]; B[2]*=np.sign(np.linalg.det(B)); a,b=.45,.35; Ry=np.array([[np.cos(a),0,np.sin(a)],[0,1,0],[-np.sin(a),0,np.cos(a)]]); Rx=np.array([[1,0,0],[0,np.cos(b),-np.sin(b)],[0,np.sin(b),np.cos(b)]]); R=Rx@Ry@B
    Q=(A-mid)@R.T; sc=(S-20)/max(np.ptp(Q[:,0]),np.ptp(Q[:,1]),1e-6); im=np.full((S,S,3),58.); z=np.full((S,S),-1e9)
    for P,UV,F,tx in M:
        q=(P-mid)@R.T*sc; X,Y,Z=q[:,0]+S/2,S/2-q[:,1],q[:,2]
        for f in F:
            x,y=X[f],Y[f]; D=(y[1]-y[2])*(x[0]-x[2])+(x[2]-x[1])*(y[0]-y[2])
            if abs(D)<1e-6: continue
            x0,x1,y0,y1=max(0,int(x.min())),min(S-1,int(x.max())+1),max(0,int(y.min())),min(S-1,int(y.max())+1)
            if x1<x0 or y1<y0: continue
            gx,gy=np.meshgrid(np.arange(x0,x1+1),np.arange(y0,y1+1)); u=((y[1]-y[2])*(gx-x[2])+(x[2]-x[1])*(gy-y[2]))/D; v=((y[2]-y[0])*(gx-x[2])+(x[0]-x[2])*(gy-y[2]))/D; w=1-u-v; zz=u*Z[f[0]]+v*Z[f[1]]+w*Z[f[2]]
            sub=z[y0:y1+1,x0:x1+1]; ok=(u>=-.001)&(v>=-.001)&(w>=-.001)&(zz>sub)
            if not ok.any(): continue
            nrm=np.cross(q[f[1]]-q[f[0]],q[f[2]]-q[f[0]]); sh=.55+.6*abs(nrm[2])/(np.linalg.norm(nrm)+1e-9)
            if tx is None: c=np.full(ok.shape+(3,),150.)
            else:
                uv=u[...,None]*UV[f[0]]+v[...,None]*UV[f[1]]+w[...,None]*UV[f[2]]; h_,w_=tx.shape[:2]; c=tx[(uv[...,1]*h_).astype(int)%h_,(uv[...,0]*w_).astype(int)%w_]
            sub[ok]=zz[ok]; im[y0:y1+1,x0:x1+1][ok]=np.clip(c[ok]*sh*1.25+12,0,255)
    return Image.fromarray(im[:,::-1].astype(np.uint8))
if __name__=='__main__':
    todo=[]; g=L.geoms
    for i,(n,f) in enumerate(g):
        if '!' in n or not re.match(r'(Item|CC|Equip|Gun|Rifle|SMG)_',n) or f[5]>>12!=0x100 or n in have: continue
        ks=[]
        for n2,f2 in g[i+1:i+12]:
            if f2[5]>>12==0x100: break
            if f2[3]: ks.append((n2,f2[3]))
        todo.append((n,ks))
    todo=sorted({n:k for n,k in todo}.items()); print(len(todo),[n for n,_ in todo]); W=8; H=-(-len(todo)//W); o=Image.new('RGB',(W*240,H*265),(30,30,30)); d=ImageDraw.Draw(o)
    for c,(n,ks) in enumerate(todo):
        x,y=c%W*240+5,c//W*265+5
        try:
            ks=sorted(ks,key=lambda k:'round' not in k[0]); M=next((M for M in (model(k) for _,k in ks) if M),None)
            if M: o.paste(draw(M),(x,y))
            else: d.text((x+60,y+100),'no model',fill=(200,90,90))
        except Exception as e: d.text((x+10,y+100),repr(e)[:34],fill=(255,80,80))
        d.text((x+4,y+236),n.replace('Item_',''),fill=(255,255,255))
    o.save(sys.argv[1])
