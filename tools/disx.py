import sys;sys.path.insert(0,'recomp')
from y0pe import Image
from capstone import *
i=Image();md=Cs(CS_ARCH_X86,CS_MODE_64)
for a in sys.argv[1:]:
    va,n=a.split(':'); va=int(va,16); n=int(n,16)
    print('==',hex(va))
    for x in md.disasm(i.code(va,n),va): print(hex(x.address),x.mnemonic,x.op_str)
