# Who may say a line: for every spoken line of a mission, the voices and sets that contain it (.SND). Run it in the folder that holds "game".
import zipfile,re,sys,numpy as np,bisect,collections
C='TVAR NR GBSS CATHM ESSAI ESTD LSTD BGXI PND SAAG TFON WRD BCBMIA MSCI MSCWHM KWA VWG WFD WGBRR GVHL GVIL GMSM HCG KAFTC PGAKHM CRC FLRD HMRD JI JFIC WGFIC SPBR HMCS WBHM'.split()
CTRL={'M10':'GMSK'}  # known to be played
for L in 'M00 M01 M02 M03 M04 M05 M06 M08 M09 M10 M11 M12 M13'.split():
    z=zipfile.ZipFile('game/Scenes/%s/%s_main.ZIP'%(L,L)); d=z.read([i for i in z.namelist() if i.upper().endswith('.SND')][0])
    u=np.frombuffer(d[:len(d)//4*4],'<u4'); end=np.frombuffer(d[:8],'<u4').min()
    names=[(m.start(),m[1].decode('latin1')) for m in re.finditer(rb'(audio:[ -~]+?#[a-z]+)\0',d)]; at=[o for o,_ in names]
    def parents(o):  # who has this record in its list; the tables at the end do not count
        out=set()
        for i in np.nonzero(u==o-0x30)[0]*4:
            if i>=end or i==o-0x30: continue
            k=bisect.bisect_right(at,int(i))-1
            if k>=0: out.add(names[k])
        return out
    def up(o,depth=0,seen=None):
        seen=seen if seen is not None else set()
        for p in parents(o):
            if p[0] in seen or p[0]==o: continue
            seen.add(p[0]); up(p[0],depth+1,seen)
        return seen
    byo=dict(names); r=collections.defaultdict(list)
    for o,n in names:
        m=re.search(r'/(m\d\d)_([a-z]+)_(?:r_)?(\d\d)([a-z]*)#sound$',n)
        if not m or m[1].upper()!=L or not (m[2].upper() in C or CTRL.get(L)==m[2].upper()): continue
        s=sorted({byo[q].split('audio:')[1] for q in up(o)}); s=[x for x in s if not x.endswith(('#wave','#sound'))]
        r[m[2].upper()].append((m[3]+m[4],s))
    for c in sorted(r):
        for ln,s in r[c]: print(L,c,ln,'|',len(s),'; '.join(x.replace('dialog/','').split('/',1)[-1] if len(x)>60 else x for x in s)[:150])
