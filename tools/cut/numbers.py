# Which lines are placed in a level by number (.LOC gives the number, .PRP and others carry it). Run it in the folder that holds "game".
import zipfile,re,struct,collections
from concurrent.futures import ThreadPoolExecutor
C=set('TVAR NR GBSS CATHM ESSAI ESTD LSTD BGXI PND SAAG TFON WRD BCBMIA MSCI MSCWHM KWA VWG WFD WGBRR GVHL GVIL GMSM HCG KAFTC PGAKHM CRC FLRD HMRD JI JFIC WGFIC SPBR HMCS'.split())
def one(L):
    z=zipfile.ZipFile('game/Scenes/%s/%s_main.ZIP'%(L,L)); g=lambda e:z.read([i for i in z.namelist() if i.upper().endswith(e)][0])
    loc=g('.LOC'); f={e:g('.'+e) for e in('PRP','BUF','SGP','GMS')}; out=[]; tot=[0,0]
    for m in re.finditer(rb'(M\d\d)_([A-Za-z]+)_((?:R_)?\d\d[A-Za-z]*)\0',loc):
        p=m.end()+1; fl=loc[p] if loc[p] in(0x29,0x2b,0x28,0x21) else (loc[m.end()] if loc[m.end()] in(0x29,0x2b,0x28,0x21) else 0)
        q=p+1 if loc[p]==fl else m.end()+1
        if not fl: continue
        if fl&1 or fl&8: e=loc.find(b'\0',q); q=e+1
        i=struct.unpack_from('<I',loc,q)[0]
        n={e:f[e].count(struct.pack('<I',i)) for e in f if i>0xff}
        used=sum(n.values()); c=m[2].decode().upper(); tot[0]+=1; tot[1]+=used>0
        if c in C and m[1].decode().upper()==L: out.append('%s %s_%s id %x %s'%(L,c,m[3].decode(),i,{k:v for k,v in n.items() if v}))
        elif used and len([o for o in out if 'other' in o])<3: out.append('%s other %s id %x %s'%(L,m[0][:-1].decode(),i,{k:v for k,v in n.items() if v}))
    return L,tot,out
with ThreadPoolExecutor(3) as p:
    for L,t,o in p.map(one,'M00 M01 M02 M03 M04 M05 M06 M08 M09 M10 M11 M12 M13'.split()):
        print('==',L,'lines with a number',t[0],'placed as an object',t[1])
        for x in o:
            if not x.endswith('{}') or x.split()[1].startswith('TVAR_01'): print('  ',x)
