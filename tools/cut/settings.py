# Every setting the PC program asks its ini file for (calls of 0x443040 in the unpacked program), and the parts of the menus that belong
# to a certain "BuildTag". usage: settings.py <game folder> <unpacked program>
import os,re,struct,collections,sys,zipfile,glob
b=open(sys.argv[2],'rb').read()
pe=struct.unpack_from('<I',b,0x3c)[0]; ns=struct.unpack_from('<H',b,pe+6)[0]; so=pe+24+struct.unpack_from('<H',b,pe+20)[0]; base=struct.unpack_from('<I',b,pe+52)[0]
S=[struct.unpack_from('<8s4I',b,so+40*i) for i in range(ns)]
def off(a):
    for n,vs,v,rs,r in S:
        if base+v<=a<base+v+max(vs,rs): return a-base-v+r
def va(o):
    for n,vs,v,rs,r in S:
        if r<=o<r+rs: return o-r+v+base
got=collections.defaultdict(list)
for m in re.finditer(b'\xe8',b):
    o=m.start(); a=va(o)
    if not a or a>0x751000: continue
    if a+5+struct.unpack_from('<i',b,o+1)[0]!=0x443040: continue
    w=b[max(0,o-40):o]; best=None
    for k in range(len(w)-5,-1,-1):
        if w[k]==0x68:
            q=off(struct.unpack_from('<I',w,k+1)[0])
            if q:
                e=b.find(b'\0',q); s=b[q:e]
                if 2<len(s)<50 and all(32<c<127 for c in s): best=s.decode(); break
    got[best or '?'].append(hex(a))
print(len(got)); print(', '.join(f'{k}({len(v)})' for k,v in sorted(got.items())))
G=sys.argv[1]+'/'
c=collections.defaultdict(lambda:collections.defaultdict(set))
tags=collections.Counter()
for f in glob.glob(G+'Scenes/**/*.ZIP',recursive=True)+glob.glob(G+'*.zip'):
    z=zipfile.ZipFile(f)
    for n in z.namelist():
        if n.lower().endswith('.xml'):
            x=z.read(n).decode('latin1')
            for m in re.finditer(r'<[^<>]*BuildTag[^<>]*>',x,re.I):
                c[n.split('/')[-1]][re.sub(r'\s+',' ',m.group())[:230]].add(os.path.basename(f)[:9])
for n in c:
    print('==',n)
    for k,v in list(c[n].items())[:30]: print('  ',k,len(v))
