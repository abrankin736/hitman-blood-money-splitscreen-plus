import sys,re; sys.path.insert(0,'.')
from hbm import *; import names47
I=Img(sys.argv[1]); T=names47.table('ZHitman3'); vt=I.vt(0x78fe8c,420)
for i,(k,a,c) in enumerate(T):
    if re.search(r'die|hit|damag|dead|kill|shot|health|^~|shield|push|activateragdoll|cutseq|disablecontrol|enablecontrol|StartAction|DieSeq',k,re.I): print('guide slot',hex(i*4),c,k,a[:60],'-> pc',[hex(x) for x in vt[max(0,i-1):i+3]])
print(len(vt),[hex(x) for x in vt[:4]])
