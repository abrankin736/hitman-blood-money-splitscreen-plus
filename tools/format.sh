#!/bin/bash
# format.sh [files]: brings the source into one style (.clang-format). A comment behind a line that is too long goes above it, and long comments are wrapped, each line for itself so that lists stay lists.
# Tables that are easier to read as they are stand between "clang-format off" and "on". Afterwards tools/same.sh must say SAME PROGRAM.
cd "$(dirname "$0")/.." || exit 1; F="/c/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Tools/Llvm/x64/bin/clang-format.exe"; [ $# -gt 0 ] || set -- src/*.h src/test/*.h src/split.cpp
comments() { python -I - "$@" <<'PY'
import sys,re,textwrap
W=130
for p in sys.argv[1:]:
    s=open(p,encoding='utf-8',newline='').read(); out=[]; off=False
    def comment(ind,c):
        if len(ind)+len(c)<=W or off: out.append(ind+c); return
        lead=re.match(r'//+\s*',c).group(0); more=lead+('    ' if len(lead)>3 else ''); out.extend(textwrap.wrap(c[len(lead):],W,initial_indent=ind+lead,subsequent_indent=ind+more,break_long_words=False,break_on_hyphens=False))
    for l in s.split('\n'):
        l=l.rstrip(); ind=re.match(r'\s*',l).group(0)
        if 'clang-format off' in l: off=True
        if 'clang-format on' in l: off=False
        m=re.match(r'''((?:"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|/\*.*?\*/|(?!//)[^"'])*)(//.*)$''',l)
        if m and not m.group(1).strip(): comment(ind,m.group(2))
        elif m and len(l)>W and not off and not l.lstrip().startswith('#'): comment(ind,m.group(2)); out.append(m.group(1).rstrip())
        else: out.append(l)
    open(p,'w',encoding='utf-8',newline='').write('\n'.join(out))
PY
}
comments "$@"; "$F" -i --style=file "$@"; comments "$@"; "$F" -i --style=file "$@"
python -I - "$@" <<'PY'
import sys,re,textwrap      # last: a plain list of names (enum) fills its lines instead of one name on each
for p in sys.argv[1:]:
    s=open(p,encoding='utf-8',newline='').read()
    def pack(m):
        t=' '.join(m.group(2).split()); one='%senum %s{ %s }'%(m.group(1),m.group(0).split('enum ')[1].split('{')[0],t)
        return one if len(one)<=128 else '\n'.join([one.split('{')[0]+'{']+textwrap.wrap(t,130,initial_indent=m.group(1)+'    ',subsequent_indent=m.group(1)+'    ')+[m.group(1)+'}'])
    s=re.sub(r'(?m)^([ ]*)enum (?:\w+ )?\{\n((?:[ ]+\w+(?: = [^,\n/]+)?,?\n)+)[ ]*\}',pack,s); open(p,'w',encoding='utf-8',newline='').write(s)
PY
