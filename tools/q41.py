import sys; sys.path.insert(0,'.')
from hbm import *
import pcnames
I=Img(sys.argv[1]); N=pcnames.load(); ok=bad=0; ex=[]
own={}                      # check: functions that sit in a class's own table should carry that class's (or a base's) name
for v,k in I.names.items():
    for i,a in enumerate(I.vt(v,200)):
        if a in N: own.setdefault(a,set()).add(k)
for a,ks in own.items():
    c=N[a].split('::')[0]
    if c in ks: ok+=1
    else: bad+=1; ex.append((hex(a),N[a],sorted(ks)[:3]))
print(len(N),'names; in a table of the class they name:',ok,'not:',bad); print(ex[:8])
