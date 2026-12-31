#!/usr/bin/env python3
"""One line per original function: size, name and its whole code with names filled in. Good for finding easy functions.
usage: tools/brief.py <regex over demangled names> <smallest size> <largest size> [--todo]   (--todo leaves out matched ones)"""
import json
import re
import struct
import sys

from elf import Retail,demangle
from capstone import CS_ARCH_ARM, CS_MODE_ARM, Cs
r=Retail('game/libRSBR.so'); md=Cs(CS_ARCH_ARM,CS_MODE_ARM); md.skipdata=True
pat,lo,hi=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
done=set(json.load(open('build/report.json'))['matched']) if '--todo' in sys.argv else set()
def nice(n): return n if n[0]=='@' else demangle([n])[0]
for a,(z,m,d) in sorted(r.game_functions().items()):
    if not re.search(pat,d) or not lo<=z<=hi or '%x'%a in done: continue
    code=r.bytes(a,z); pool={}; L=[]
    for i in md.disasm(code,a):
        k=re.search(r'\[pc, #(-?0x[0-9a-f]+|-?\d+)\]',i.op_str)
        if k:
            p=i.address+8+int(k.group(1),0); w=r.word(p); s=w-(1<<32) if w>>31 else w
            g=r.got_names.get(r.got+s) if s>=0 else None
            f=struct.unpack('<f',struct.pack('<I',w))[0]
            pool[p]=nice(g) if g else (('%g'%f) if 1e-6<abs(f)<1e9 else '0x%x'%w)
            L.append(i.mnemonic+' '+i.op_str.split('[')[0]+'{'+pool[p]+'}'); continue
        if i.address in pool or i.address-4 in pool and 0: continue
        o=i.op_str
        if i.mnemonic[0]=='b' and o.startswith('#0x'):
            t=int(o[1:],16); o='+%d'%((t-i.address)//4) if a<=t<a+z else nice(r.target(t))
        L.append((i.mnemonic+' '+o).strip())
    print(f'{a:x} {z} {d}  ::  '+'; '.join(L))
