#!/bin/bash
# same.sh base | same.sh: for tidying. "base" builds the source as it is now and remembers the program; without a word it builds again and says whether every function and every variable is still the same, instruction by instruction.
# Compared is the listing of the compiler, by name: where something lies in memory depends on the name of its file (seen when split.cpp was cut up), and that does not matter. "changed" lists what differs.
# Builds in out/build_same, never in the test copy.
H="$(cd "$(dirname "$0")/.." && pwd)"; O="$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen/out/build_same"; mkdir -p "$O"; cd "$O" || exit 1
{ echo '@echo off'; echo 'call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul'
  echo "cl /nologo /LD /O2 /MT ${WARN:-/W3} /EHa /D_CRT_SECURE_NO_WARNINGS /DMOD_REV=same \"$(cygpath -w "$H/src/split.cpp")\" /Fe:new.dll /FA /Fanew.asm /link /DEF:\"$(cygpath -w "$H/src/split.def")\" /MAP:new.map user32.lib"; } > b.bat
rm -f new.dll new.asm; cmd //c ".\\b.bat" > out.txt 2>&1; [ -f new.dll ] || { echo "BUILD FAILED"; grep -E "error" out.txt | cut -c1-240 | head; exit 1; }
[ "$1" = base ] && { cp new.dll base.dll; cp new.asm base.asm && echo "remembered" && exit 0; exit 1; }
python -I - <<'PY'
import re,sys,collections
def parts(f):      # name -> its text, with the compiler's running numbers replaced by the order in which they appear
    out=collections.defaultdict(list); cur=None; seg=[]; sect=''
    def put(n,t):
        ids={}; t='\n'.join(t); t=re.sub(r'<lambda_[0-9a-f]+>','<lambda>',t); t=re.sub(r'\?A0x[0-9a-f]{8}','A0x',t)
        t=re.sub(r'(?<=\$)(?:LN|SG|S|T|ln|M|initVal|)\d+(?=\b|@|\$)',lambda m:ids.setdefault(m.group(0),'#%d'%len(ids)),t); out[re.sub(r'<lambda_[0-9a-f]+>','<lambda>',re.sub(r'\d+(?=@|$)','#',n) if '$' in n or '?1?' in n else n)].append(t)
    for l in open(f,encoding='latin-1'):
        l=re.sub(r'\?\?_C@_08\w+@\d\d\?3\d\d\?3\d\d@','TIME',re.sub(r'\d\d:\d\d:\d\d','TIME',l.rstrip()))      # the time of the build
        m=re.match(r'(\S+)\s+(PROC|SEGMENT|ENDS|ENDP)\b',l)
        l=re.sub(r'\s*;.*$','',l) if not re.search(r"'[^']*;",l) else l
        if m and m.group(2)=='PROC': cur=m.group(1); seg=[]
        elif m and m.group(2)=='ENDP': put(cur,seg); cur=None
        elif m: sect=m.group(1)+m.group(2)
        elif cur: seg.append(l) if l else None
        elif l and not re.match(r'\s*(ORG|PUBLIC|EXTRN|include|includelib|TITLE|\.|END|COMDAT|COMM|npad)',l,re.I): put('data '+re.split(r'\s',l.strip())[0],[l])
    return {k:sorted(v) for k,v in out.items()}
a,b=parts('base.asm'),parts('new.asm'); d=sorted(k for k in a.keys()|b.keys() if a.get(k)!=b.get(k)); fn=sum(not k.startswith('data ') for k in b)
if not d: print('SAME PROGRAM (%d functions, %d other entries)'%(fn,len(b)-fn)); sys.exit(0)
print('DIFFERENT: %d of %d'%(len(d),len(b))); [print('  ',('gone    ' if k not in b else 'new     ' if k not in a else 'changed ')+k[:150]) for k in d[:40]]; sys.exit(1)
PY
