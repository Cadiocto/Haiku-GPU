# SPDX-License-Identifier: MIT
# Slot 4 has an early indirect tail. The second indirect jump is the
# bounded switch dispatch and must have edges to the real ELF targets.
def screen_dispatch(t):
    import struct
    r,pcs = t.r,t.pcs
    q=unique((i for i,row in enumerate(r) if row=='cmp $0x6,%esi'), 'screen op range')
    require(q in t.live and r[q+1].startswith('ja ') and
            r[q+3:q+7]==['mov %esi,%eax','movslq (%rcx,%rax,4),%rax','add %rcx,%rax','jmp *%rax'],
            'screen jump table dispatch')
    match=re.fullmatch(r'lea (0x[a-f0-9]+)\(%rip\),%rcx # ([a-f0-9]+) <.*>',r[q+2])
    require(match and int(match[1],16)+pcs[q+3]==int(match[2],16), 'screen table pointer')
    addr=int(match[2],16)
    dest=[pcs.index(addr+x) for x in struct.unpack('<7i',t.obj.ptr(addr,28))]
    require(len(set(dest))==6 and dest[0]==dest[4]==pcs.index(int(r[q+1].split()[1],16))
            and r[dest[0]]=='mov $0x3,%eax' and r[dest[6]]=='test %dl,%dl', 'screen opcode targets')
    require(q+6 in t.live and not t.out[q+6] and all(q+6 not in t.reach(0,[i]) for i in range(q,q+6)),
            'screen table not bounded')
    t.out[q+6].update(dest)
    t.live=t.reach(0)
    lookup=unique(t.obj.lookups(r,GATE),'screen confirmation lookup')
    require([i for i,p in enumerate(dest) if lookup in t.reach(p,[q+6])]==[1], 'confirmation slot')
    panel=t.obj.symbol(ANON+'sPanel')[0]+45
    at=unique((i for i,row in enumerate(r) if row.startswith('movb $0x1,') and '# %x ' % panel in row),
              'resident panel bit')
    require([i for i,p in enumerate(dest) if at in t.reach(p,[q+6])]==[6], 'KEEP_PCI slot')
    print('DISPLAY_SWITCH=7 CONFIRM=1 KEEP_PCI=6',*(hex(pcs[i]) for i in dest))
