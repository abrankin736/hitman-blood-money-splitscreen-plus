"""Name the virtual functions of ZHitman3 (PC slot -> name) from the Open Blood Money headers: walk the base classes, number new virtuals in order.
MSVC puts overloads of one name together, last declared first. Checked against slots already known from the PC game."""
import re,sys,glob,os
G=r'C:\Users\Aidan\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\out\guide\open-blood-money\src'
H={}
for f in glob.glob(G+r'\**\*.h',recursive=True):
    if 'STLport' in f: continue
    t=open(f,encoding='utf-8',errors='replace').read(); t=re.sub(r'//[^\n]*','',t); t=re.sub(r'/\*.*?\*/','',t,flags=re.S)
    for m in re.finditer(r'\b(?:class|struct)\s+(?:[A-Z_]+\s+)?(\w+)\s*(?::(?!:)\s*([^{;]+))?\{',t):
        d=1; i=m.end()
        while d and i<len(t): d+= (t[i]=='{')-(t[i]=='}'); i+=1
        v=([re.sub(r'<.*','',re.sub(r'^(public|protected|private|virtual|\s)+','',x.strip())).split('::')[-1].strip() for x in re.split(r',(?![^<]*>)',m.group(2) or '') if x.strip()],t[m.end():i-1])
        if m.group(1) not in H or len(v[1])>len(H[m.group(1)][1]): H[m.group(1)]=v
def own(c):
    b=H[c][1]; b=re.sub(r'\{[^{}]*\}',';',b); r=[]
    for m in re.finditer(r'virtual\s+([^;]*?)(~?\w+|operator[^(]*)\s*\(([^;]*)\)\s*(const)?\s*(=\s*0)?\s*;',b): r.append((m.group(2),re.sub(r'\s+',' ',re.sub(r'\b\w+(?=\s*(,|$))','',m.group(3)))+(m.group(4) or '')))
    return r
def table(c):
    bases=[b for b in H[c][0] if b in H]; T=table(bases[0]) if bases else []; names={}
    new=[]
    for n,a in own(c):
        key='~' if n.startswith('~') else n
        hit=[i for i,(k,x,_) in enumerate(T) if k==key and (x==a or key=='~')]
        if hit: T[hit[0]]=(key,a,c); continue
        g=[i for i,(k,x,_) in enumerate(new) if k==key]
        new.insert(g[0],(key,a,c)) if g else new.append((key,a,c))
    return T+new
if __name__=='__main__':
    c='ZHitman3'; chain=[c]
    while [b for b in H[chain[-1]][0] if b in H]: chain.append([b for b in H[chain[-1]][0] if b in H][0])
    print(' <- '.join(chain)); T=table(c); print(len(T),'virtuals'); want=[int(x,16) for x in sys.argv[1:]]
    for n in ('FindEvent','AddEvent','AttachEvent','FrameUpdate','ClassInit','ClassCommand','GetActiveMovementType','SetMatPos','ParentGroup','GetObjectId'):
        print(n,[hex(i*4) for i,(k,_,_) in enumerate(T) if k==n])
    for w in want: print(hex(w),*(T[w//4] if w//4<len(T) else ('?',)))
