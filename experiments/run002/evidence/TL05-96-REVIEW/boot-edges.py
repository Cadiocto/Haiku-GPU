#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Static checks tied to the exact x86-64 Live 96 build and its compiler.
Confirm the boot item table, publication and consumer calls in real PT_LOAD
segments. Complements linkage.py. No execution of the target files.
"""
from pathlib import Path
import struct
import subprocess as sp
import re
assert __debug__
gate=b'renku/n150/ggtt-gate/v1\0'
class Elf:
    def __init__(self,path):
        self.path=path
        self.raw=path.read_bytes()
        header=struct.unpack_from('<16sHHIQQQIHHHHHH',self.raw)
        assert header[0][:7]==b'\x7fELF\x02\x01\x01' and header[2]==62
        self.loads=[]
        for i in range(header[10]):
            kind,flags,off,va,_,n,size,_=struct.unpack_from('<IIQQQQQQ',self.raw,header[5]+i*header[9])
            if kind==1:
                assert off+n<=len(self.raw) and size>=n
                self.loads.append((va,off,n,flags))
        self.sym={}
        for line in sp.check_output(['nm','-SC','--defined-only',path],text=True).splitlines():
            p=line.split(maxsplit=3)
            if len(p)==4:
                self.sym.setdefault(p[-1],[]).append((int(p[0],16),int(p[1],16)))
    def ptr(self,addr,n,mask=4):
        off=[a+addr-b for b,a,s,f in self.loads if b<=addr and addr+n<=b+s and f&mask==mask]
        assert len(off)==1
        return self.raw[off[0]:off[0]+n]
    def symbol(self,name):
        matches=[item for key,val in self.sym.items() if key==name or key.startswith(name+'(') for item in val]
        assert len(matches)==1,(name,matches)
        return matches[0]
    def dis(self,name):
        a,b=self.symbol(name)
        self.ptr(a,b,5)
        return sp.check_output(['objdump','-dwC','--no-show-raw-insn','--start-address='+hex(a),
                 '--stop-address='+hex(a+b),self.path],text=True)
    def ref(self,dis,needle):
        sites=[m for m in re.finditer(r'\blea\s+.*?\(%rip\),%(\w+)\s+# ([0-9a-f]+) ',dis)
               if any(b<=int(m[2],16) and int(m[2],16)+len(needle)<=b+s for b,a,s,f in self.loads)
               and self.ptr(int(m[2],16),len(needle))==needle]
        assert len(sites)==1,(needle,sites)
        return sites[0]

def verify(folder):
    k=Elf(folder/'kernel_x86_64')
    table,size=k.symbol('n150_gate::sGgttService')
    assert size==32
    names=['permitGgtt','mapGgtt','bindGgtt']
    dest=[k.symbol('n150_gate::'+n)[0] for n in names]
    assert len(set(dest))==3
    for p in dest: k.ptr(p,1,5)
    assert struct.unpack('<IIQQQ',k.ptr(table,size))==(1,32,*dest)
    post=k.dis('frame_buffer_console_init_post_vm')
    add=re.search(r'mov\s+\$0x20,%edx\n.*mov\s+\$0x'+format(table,'x')+r',%rsi\n.*mov\s+\$0x([0-9a-f]+),%rdi\n.*call\w*\s+\w+ <add_boot_item>',post)
    assert add and k.ptr(int(add[1],16),len(gate))==gate
    assert re.search(r'call\w*\s+\w+ <n150_gate::mapGgttPage\(',k.dis('n150_gate::mapGgtt'))
    print('KERNEL_GGTT_PUBLICATION=post_vm v1 bytes=32 slots=permit,map,bind mapGgttPage=direct')
    mod=Elf(folder/'n150_offscreen_review')
    owner=Elf(folder/'n150_display_owner')
    anon='(anonymous namespace)::'
    for e,caller,offset,first,last in [
            (mod,'offerWindows',8,'0x8(%rax),%rcx','*%rcx'),
            (mod,'mapWindow',16,'','*0x10(%rax)'),
            (owner,'screenLocked',24,'0x18(%rax),%rax','*%rax')]:
        dis=e.dis(anon+caller)
        m=e.ref(dis,gate)
        assert m[1]=='rdi'
        seq=dis[m.end():].splitlines()[:32]
        idx=next(i for i,s in enumerate(seq) if '<get_boot_item@plt>' in s)
        assert idx<=5
        after=seq[idx+1:]
        site=next(i for i,s in enumerate(after) if re.search(r'call\w*\s+'+re.escape(last)+r'$',s))
        before='\n'.join(after[:site])
        assert first in before and '$0x20,0x4(%rax)' in before and '$0x1,(%rax)' in before
        print('KERNEL_GGTT_CLIENT',caller,'slot_offset',offset,'v1 size=32 PASS')
    provider=mod.dis('n150_copy::windowProvider')
    assert all(anon+key in provider for key in ('sWindows>','kWindows>','inspectQualified('))
    d=Elf(folder/'intel_extreme_n150_candidate')
    use=d.dis('device_open')
    m=d.ref(use,b'generic/n150_offscreen_review/candidate_boot_exercise/v1\0')
    start=d.ref(use,b'n150_route stage=exercise_enter\n\0')
    guard=use[m.end():].splitlines()[:16]
    assert '%'+m[1]+',%rdi' in guard[1] and '<get_module@plt>' in guard[2]
    pc=use[:start.start()].splitlines()[-1].strip().split(':')[0]
    assert any(re.search(r'\bje\s+'+pc+r' ',row) for row in guard)
    body=use[start.end():].splitlines()
    assert '<dprintf@plt>' in body[2] and '(%rbp),%rax' in body[3] and '*0x18(%rax)' in body[4]
    assert any('<put_module@plt>' in line for line in body[5:15])
    print('DEVICE_OPEN_BOOT_EXERCISE=v1 slot_offset=24 STATIC_ONLY')
