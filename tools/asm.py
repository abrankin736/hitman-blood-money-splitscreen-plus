"""usage: dis.py <image> <addr>[:count] ...   plain disassembly from an address (default 60 instructions, stops at int3)"""
import sys,struct
from capstone import *
d=open(sys.argv[1],'rb').read(); B=0x400000; md=Cs(CS_ARCH_X86,CS_MODE_32)
for q in sys.argv[2:]:
    a,_,n=q.partition(':'); a=int(a,16); n=int(n or 60); print('---',hex(a))
    for k,x in enumerate(md.disasm(d[a-B:a-B+n*12],a)):
        if k>=n or x.mnemonic=='int3': break
        print('%x %s %s'%(x.address,x.mnemonic,x.op_str))
