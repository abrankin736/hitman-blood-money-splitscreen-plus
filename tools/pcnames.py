"""PC address -> name, collected from the Open Blood Money notes (names written next to an address) and its reviewed table."""
import re,glob,collections
G=r'C:\Users\Aidan\Documents\Productivity\Games Etc\Mods\Hitman Blood Money Splitscreen\out\guide\open-blood-money'
def load():
    N=collections.defaultdict(collections.Counter)
    for l in open(G+r'\tools\pccompare\overrides.tsv',encoding='utf-8'):
        c=l.split('\t')
        if c[0]=='force' and len(c)>3: N[int(c[1],16)][c[3]]+=50
    P=r'`?([A-Z]\w+::~?\w+)(?:\([^)`]*\))?`?'; A=r'`?0x(00[4-7][0-9a-f]{5}|[4-7][0-9a-f]{5})\b`?'
    for f in glob.glob(G+r'\docs\**\*.md',recursive=True)+glob.glob(G+r'\port\**\*.cpp',recursive=True)+glob.glob(G+r'\port\**\*.h',recursive=True):
        t=open(f,encoding='utf-8',errors='replace').read()
        for m in re.finditer(P+r'\s*[\(\[,|:]*\s*(?:PC|on PC|the PC\'s|at|PC at)?\s*'+A,t): N[int(m.group(2),16)][m.group(1)]+=2
        for m in re.finditer(A+r'\s*[\)\],|:=]*\s*(?:is|,|\()?\s*'+P,t): N[int(m.group(1),16)][m.group(2)]+=1
    return {a:c.most_common(1)[0][0] for a,c in N.items()}
if __name__=='__main__':
    import sys; N=load(); print(len(N),'named PC functions')
    for a in sys.argv[1:]: a=int(a,16); k=[x for x in N if x<=a]; b=max(k) if k else 0; print(hex(a),N.get(a) or 'near %s +%x'%(N[b],a-b))
