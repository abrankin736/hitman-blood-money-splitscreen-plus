# writes the sounds nobody uses out of the big sound file, as ordinary .wav/.ogg, for listening on the owner's own PC (never into the repository).
# usage: extract.py <game folder> <unpacked exe> <folder with unused.pkl> <folder to write>
import struct,sys,os,re,pickle,glob,zipfile,subprocess
from concurrent.futures import ThreadPoolExecutor
G,EXE,W,OUT=sys.argv[1:5]; FF=r'D:\Programs\ffmpeg\bin\ffmpeg.exe'
f=open(G+'/pc_eng.str','rb'); tab,cnt=struct.unpack_from('<2I',f.read(64),16); f.seek(tab); t=f.read(); R={}
for k in range(cnt):
    i,o,z,ho,hz,_,nl,no,lip,run,_=struct.unpack_from('<QQQQI4sQQIIQ',t,72*k)
    f.seek(no); n=f.read(nl).split(b'\0')[0].decode('latin1').replace('\\','/'); f.seek(ho); R[n]=(o,z,struct.unpack('<%dI'%(hz//4),f.read(hz)),lip and run*1024)
def sound(n):  # (kind of file, its bytes, what is wrong with it)
    o,z,h,run=R[n]; f.seek(o); bad=''
    if run:  # 4 KB with movements of the mouth in front of every stretch of sound
        d=b''
        while len(d)<z: f.seek(4096,1); d+=f.read(min(run,z-len(d)))
    else: d=f.read(z); bad='mouth data' if d[:4]==b'LIP ' else ''
    if h[0]==4: return 'ogg',d,bad or ('' if d[:4]==b'OggS' else 'no Ogg')
    ch,rate=h[2],h[3]
    if h[0]==3:
        ba,per=h[5],h[6]; wrong=sum(1 for p in range(0,len(d)-3,ba) for c in range(ch) if d[p+4*c+2]>88 or d[p+4*c+3]); bad=bad or ('%d wrong blocks'%wrong if wrong else '')
        fmt=struct.pack('<HHIIHHHH',17,ch,rate,rate*ba//per,ba,4,2,per); fact=b'fact'+struct.pack('<II',4,h[1])
    else: fmt=struct.pack('<HHIIHH',1,ch,rate,rate*ch*2,ch*2,16); fact=b''
    b=b'WAVEfmt '+struct.pack('<I',len(fmt))+fmt+fact+b'data'+struct.pack('<I',len(d))+d; return 'wav',b'RIFF'+struct.pack('<I',len(b))+b,bad
def write(n,to):
    k,b,bad=sound(n); p=os.path.join(OUT,to); os.makedirs(os.path.dirname(p),exist_ok=True); p=p.rsplit('.',1)[0]+'.'+k
    if k=='ogg': open(p,'wb').write(b); tell(n,bad)
    else: jobs.append(POOL.submit(convert,n,b,p,bad))  # plain wave, so that every player opens it
POOL=ThreadPoolExecutor(4); jobs=[]
def tell(n,bad):
    if bad: print('CHECK',n,bad)
def convert(n,b,p,bad):
        r=subprocess.run([FF,'-v','error','-y','-i','-','-c:a','pcm_s16le',p],input=b,capture_output=True); tell(n,bad or r.stderr.decode()[:80])
def groups():  # as lines.py: subtitles whose group neither scripts, objects, film scenes nor the program name
    exe=open(EXE,'rb').read().lower(); S=G+'/Scenes/'; short={n.split('/')[-1].rsplit('.',1)[0].lower():n for n in R}
    for l in 'M00 M01 M02 M03 M04 M05 M06 M08 M09 M10 M11 M12 M13'.split():
        hay=exe+open(G+'/Scriptcs/_gamerelease/'+l+'.dll','rb').read().lower(); loc=b''
        for z in glob.glob(S+l+'/*.ZIP'):
            Z=zipfile.ZipFile(z)
            for n in Z.namelist():
                e=n.upper()[-3:]
                if e in('PRP','BUF'): hay+=Z.read(n).lower()
                if e=='LOC' and z.lower().endswith('_main.zip'): loc=Z.read(n)
        done=set()
        for m in re.finditer((r'([A-Za-z0-9_]{4,60})\0[^A-Za-z]{0,40}'+l+r'_([A-Za-z0-9]{2,9})_(\d\d)([A-Za-z]*)\0').encode(),loc,re.S):
            g,c=m[1].decode(),m[2].decode()
            if g.startswith(l) or c in done or g.lower().encode() in hay or (l+'_'+c+'_').lower().encode() in hay: continue
            done.add(c)
            for x in re.finditer((l+'_'+c+r'_(\d\d[A-Za-z]*)\0.{1,14}?([ -~\x80-\xff]{6,400})\0').encode(),loc[m.start():m.start()+6000],re.S):
                n=short.get((l+'_'+c+'_'+x[1].decode()).lower()); yield l,g,l+'_'+c+'_'+x[1].decode(),re.sub(r'<.*?>','',x[2].decode('utf-8','replace')).strip(' )@`'),n
if __name__=='__main__':
    un=[n for n,_ in pickle.load(open(W+'/unused.pkl','rb'))]; done=0
    for n in un: write(n.replace('\\','/'),'1 In no mission/'+n.replace('\\','/')); done+=1
    print('in no mission',done); txt=[]; m=0; last=None
    for l,g,c,s,n in groups():
        if (l,g)!=last: txt.append('\n%s  %s'%(l,g)); last=(l,g)
        txt.append('  %s: %s%s'%(c,s,'' if n else '   (no recording)'))
        if n: write(n,'2 In a mission but never started/%s/%s/%s.wav'%(l,g,c)); m+=1
    open(OUT+'/2 In a mission but never started - words.txt','w',encoding='utf-8').write('\n'.join(txt).strip()+'\n'); [j.result() for j in jobs]; print('never started',m)
