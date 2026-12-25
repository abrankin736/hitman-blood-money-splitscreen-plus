#!/bin/bash
# same.sh base | same.sh: for tidying. "base" builds the source as it is now and remembers the program; without a word it builds again and says whether the program is still the same, byte for byte (only the time of the build may differ).
# Builds in out/build_same, never in the test copy.
H="$(cd "$(dirname "$0")/.." && pwd)"; O="$(cygpath -u "$USERPROFILE")/Documents/Productivity/Games Etc/Mods/Hitman Blood Money Splitscreen/out/build_same"; mkdir -p "$O"; cd "$O" || exit 1
{ echo '@echo off'; echo 'call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul'
  echo "cl /nologo /LD /O2 /MT ${WARN:-/W3} /EHa /D_CRT_SECURE_NO_WARNINGS /DMOD_REV=same \"$(cygpath -w "$H/src/split.cpp")\" /Fe:new.dll /link /DEF:\"$(cygpath -w "$H/src/split.def")\" /MAP:new.map user32.lib"; } > b.bat
rm -f new.dll; cmd //c ".\\b.bat" > out.txt 2>&1; [ -f new.dll ] || { echo "BUILD FAILED"; grep -E "error" out.txt | cut -c1-240 | head; exit 1; }
[ "$1" = base ] && { cp new.dll base.dll; cp new.map base.map; echo "remembered"; exit 0; }
python -I - <<'PY'
import re,struct,sys
def norm(f):
    d=bytearray(open(f,'rb').read()); pe=struct.unpack_from('<I',d,0x3c)[0]; d[pe+8:pe+12]=b'\0'*4; d[pe+24+64:pe+24+68]=b'\0'*4
    n=struct.unpack_from('<H',d,pe+6)[0]; so=pe+24+struct.unpack_from('<H',d,pe+20)[0]; S=[struct.unpack_from('<8sIIII',d,so+40*i) for i in range(n)]
    at=lambda r: next(r-s[2]+s[4] for s in S if s[2]<=r<s[2]+max(s[1],s[3]))
    for k in (0,2,6):                                   # time stamps of the export, resource and debug tables
        r,z=struct.unpack_from('<II',d,pe+24+96+8*k)
        if r: o=at(r); [d.__setitem__(slice(o+28*i+4,o+28*i+8),b'\0'*4) for i in range(z//28 if k==6 else 1)]
    d=re.sub(rb'(Jan|Feb|Mar|Apr|May|Jun|Jul|Aug|Sep|Oct|Nov|Dec) [ \d]\d 20\d\d\0',b'D'*12,bytes(d)); return re.sub(rb'\d\d:\d\d:\d\d\0',b'T'*9,d),S
a,S=norm('base.dll'); b,_=norm('new.dll')
if a==b: print('SAME PROGRAM (%d bytes)'%len(a)); sys.exit(0)
print('DIFFERENT: %d and %d bytes'%(len(a),len(b))); k=[i for i in range(min(len(a),len(b))) if a[i]!=b[i]]; print(len(k),'bytes differ, first at',[hex(i) for i in k[:6]],[(s[0].rstrip(b'\0').decode(),hex(s[4])) for s in S]); sys.exit(1)
PY
