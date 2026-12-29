# one level's names (materials, textures, objects, items) into r_<level>.json in the current folder. usage: scan2.py <level zip>
import sys,json,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from scan import *
z=sys.argv[1]; L=Level(z); m=L.R['MAT']; h=struct.unpack_from('<8I',m); I=struct.unpack_from('<2048I',m,h[1]); use=struct.unpack_from('<2048I',m,h[3])
st=lambda o:m[o:m.find(b'\0',o)].decode('latin1')
def walk(o,out,d=0):
    c,v,n,t=struct.unpack_from('<4I',m,o); code=struct.pack('>I',c).decode('latin1')
    if t==3 and d<8:
        for i in range(n): walk(v+16*i,out,d+1)
    elif t==1: out.append((code,st(v)))
    elif t==2: out.append((code,v))
    return out
T=L.textures(); mats={}
for i,o in enumerate(I):
    if o:
        root=struct.unpack_from('<I',m,o+28)[0]; w=walk(root,[]); mats[i]=(st(struct.unpack_from('<I',m,o)[0]),w)
used=set(); byname={}
for k,hh in L.models():
    for q,d in L.parts(hh): used.add(struct.unpack_from('<H',d,18)[0])
txd=set(); 
for i,(c,w) in mats.items():
    for a,v in w:
        if isinstance(v,int) and v in T and a not in('SHID',): txd.add(v)
nm=lambda i:next((v for a,v in mats[i][1] if a=='NAME'),'?')
out={'level':os.path.basename(z)[:-9] if '_main' in z else os.path.basename(z),'models':len(list(L.models())),
 'mat_all':sorted({nm(i) for i in mats}),'mat_used':sorted({nm(i) for i in mats if i in used}),'mat_count0':sorted({nm(i) for i in mats if use[i]==0}),
 'tex_all':sorted({v[0] for v in T.values()}),'tex_nomat':sorted({v[0] for i,v in T.items() if i not in txd}),
 'geoms':sorted({n for n,_ in L.geoms}),'items':sorted({(n,f[5]) for n,f in L.geoms if f[5]>>12==0x100})}
json.dump(out,open('r_'+out['level'].replace('.','_')+'.json','w'))
print(out['level'],'materials',len(mats),'on a model',len(set(mats)&used),'count 0:',len(out['mat_count0']),'| textures',len(T),'no material',len(out['tex_nomat']), mats[min(mats)] if 'M13' in z else '')
