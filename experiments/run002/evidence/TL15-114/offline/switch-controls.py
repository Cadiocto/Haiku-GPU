#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Negative controls for the GCC screen opcode dispatch decoded in memory."""
from pathlib import Path
import runpy
import struct
import sys

def verify(readers,root):
    b=runpy.run_path(str(readers/'boot-edges.py'))
    name=b['ANON']+'screenLocked'
    owner=b['Elf'](root/'n150_display_owner')
    t=b['Trace'](owner,name,('jmp *%rax',))
    b['screen_dispatch'](t)
    table=next(i for i,s in enumerate(t.r) if s=='cmp $0x6,%esi')+2
    addr=int(t.r[table].split('# ')[1].split()[0],16)
    raw=owner.ptr(addr,28)
    values=struct.unpack('<7i',raw)
    class Altered:
        def __init__(self,v):
            self.data=struct.pack('<7i',*v)
        def __getattr__(self,key):
            return getattr(owner,key)
        def ptr(self,va,n,*args):
            if va==addr and n==28:
                return self.data
            return owner.ptr(va,n,*args)
    tested=0
    for a,c in ((1,6),(2,6),(3,6),(5,6),(1,2),(1,3),(1,5),(0,1),(4,6)):
        v=list(values)
        v[a],v[c]=v[c],v[a]
        u=b['Trace'](Altered(v),name,('jmp *%rax',))
        try:
            b['screen_dispatch'](u)
        except ValueError as ex:
            if str(ex) not in ('screen opcode targets','confirmation slot','KEEP_PCI slot'):
                raise
            print('REJECT decoded screen slot swap',a,c,str(ex))
            tested+=1
        else:
            raise ValueError(('accepted wrong opcode dispatch',a,c))
    if tested!=9:
        raise ValueError('incomplete table controls')
    print('DISPLAY_DISPATCH_MUTATIONS=9 PASS NO_TARGET_EXECUTION')

if __name__=='__main__':
    verify(*map(Path,sys.argv[1:]))
