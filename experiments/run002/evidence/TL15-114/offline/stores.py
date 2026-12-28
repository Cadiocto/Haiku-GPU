#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL15. Inspect reachable x86-64 sites, never execute a target binary.

Usage: python3 -B stores.py READERS EXTRACTED [--fixture]
READERS holds linkage.py and the matching run002_native_stack.py.
EXTRACTED holds the actual n150_offscreen_review from the ISO or diagnostics.
The --fixture option is only for the Linux test build.
"""
import argparse
import hashlib
from pathlib import Path
import re
import runpy

MMIO = 'n150_copy::NativeGpuMmio::'
COLD = b'%sn150_cold csb_lo=%u csb_hi=%u eq_invalid=%u mask_all=%u reset=%u%s end\n\0'
INVERT = {'je':'jne','jne':'je','jb':'jae','jae':'jb','ja':'jbe','jbe':'ja'}


def need(ok, what):
    if not ok:
        raise ValueError(what)


def one(matches, label):
    values = list(matches)
    need(len(values)==1, (label, [hex(i) for i in values]))
    return values[0]


class Flow:
    """Edges derived anew after each mutation. Only executable, reachable PCs."""
    def __init__(self, m, fn):
        self.m = m
        self.fn = m.function(fn)
        self.rows = m.code[self.fn]
        self.pcs = list(self.rows)
        self.next = dict(zip(self.pcs,self.pcs[1:]))
        self.prev = dict(zip(self.pcs[1:],self.pcs))
        self.first = self.pcs[0]
        self.edges = {}
        for pc,(op,args,_) in self.rows.items():
            dest = []
            if op.startswith('j'):
                s = args.split()[0]
                need(re.fullmatch('[a-f0-9]+',s), 'indirect jump '+hex(pc))
                if int(s,16) in self.rows:
                    dest.append(int(s,16))
            if op not in ('jmp','ret','retq','ud2','int3','hlt') and pc in self.next:
                dest.append(self.next[pc])
            self.edges[pc] = dest

    def find(self, op, pattern, scope=None):
        return [pc for pc in (self.pcs if scope is None else scope)
                if self.rows[pc][0]==op and re.fullmatch(pattern,self.rows[pc][1])]

    def calls(self,*names):
        targets = {MMIO+s for s in names}
        return [pc for pc,to,_,tail,_ in self.m.funcs[self.fn]['calls']
                if to.split('(')[0] in targets and self.rows[pc][0]==('jmp' if tail else 'call')]

    def path(self,src,dst,omit=(),local=False):
        todo,seen = [(src,[])],set(omit)
        while todo:
            pc,steps = todo.pop()
            if pc in seen or pc not in self.rows:
                continue
            seen.add(pc)
            if pc==dst:
                return steps+[pc]
            if local and pc!=src and self.rows[pc][0]=='call':
                continue
            todo.extend((nxt,steps+[pc]) for nxt in self.edges[pc])
        return []

    def step(self,src,dst):
        path = self.path(src,dst,local=True)
        need(path, 'missing local path '+hex(src)+' -> '+hex(dst))
        return path

    def split(self,b,op):
        inst,args,_ = self.rows[b]
        need(inst in (op,INVERT[op]) and len(self.edges[b])==2,'expected branch at '+hex(b))
        taken = int(args.split()[0],16)
        return (taken,self.next[b]) if inst==op else (self.next[b],taken)

    def truth(self,pc):
        test = self.next[pc]
        need(self.rows[test][:2]==('test','al,al'),'missing bool test '+hex(pc))
        b = self.next[test]
        good,bad = self.split(b,'jne')
        return b,good,bad

    def dominate(self,src,dst,*guards):
        need(self.path(src,dst), 'dead path '+hex(src)+' -> '+hex(dst))
        for pc in guards:
            need(not self.path(src,dst,[pc]),'bypassed guard '+hex(pc)+' -> '+hex(dst))


def order(m):
    """Match the five offsets actually indexed by fWriteStep, including the no-SSE build."""
    g = Flow(m,MMIO+'reg')
    start = one(g.calls('checkSubmission'),'preflight')
    idx = one(g.find('cmp',r'DWORD PTR \[rbp\+r\w+\*4-0x[0-9a-f]+\],\w+'),'write index')
    base = int(re.search(r'-(0x[0-9a-f]+)\]',g.rows[idx][1])[1],16)
    limit = one((p for p in g.find('cmp',r'\w+,0x4') if g.path(p,idx)), 'index bound')
    allowed,denied = g.split(g.next[limit],'jbe')
    need(g.path(allowed,idx) and not g.path(denied,idx),'out-of-range write index')
    same,different = g.split(g.next[idx],'je')
    need(g.path(same,start) and not g.path(different,start),'unexpected register accepted')
    last = one(g.find('mov',rf'DWORD PTR \[rbp-{base-16:#x}\],0x22550'),'LOAD final offset')
    sites = {'index_limit':g.next[limit],'index_match':g.next[idx],'LOAD_offset':last}
    if g.find('movabs',r'\w+,0x225[0-9a-f]+'):
        for index,value in enumerate((0x2251c00022518,0x2251400022510)):
            stage = one(g.find('movabs',rf'\w+,{value:#x}'),'SQ immediate')
            register = g.rows[stage][1].split(',')[0]
            copy = one(g.find('mov',rf'QWORD PTR \[rbp-{base-index*8:#x}\],{register}'),'SQ pair')
            need(g.path(stage,copy,local=True),'descriptor immediate order')
            sites['SQ_pair_'+str(index)] = stage
            sites['SQ_copy_'+str(index)] = copy
    else:
        stage = one(g.find('movdqa',r'xmm\d+,XMMWORD PTR \[rip[^]]*\]'),'SQ constant table')
        _,args,rip = g.rows[stage]
        expected = b''.join(v.to_bytes(4,'little') for v in (0x22518,0x2251c,0x22510,0x22514))
        need(rip and m.data(rip,16)==expected,'wrong descriptor order')
        copy = one(g.find('movaps',rf'XMMWORD PTR \[rbp-{base:#x}\],'+args.split(',')[0]),'SQ vector')
        sites.update(SQ_const=stage,SQ_copy=copy)
    g.dominate(g.first,start,idx,limit,*sites.values())
    return sites


def provider(m):
    """Check the provider table endpoint separately from the indirect call."""
    anon = '(anonymous namespace)::'
    g = Flow(m,anon+'holdsWindow')
    need(m.ptr(m.address(anon+'kWindows',48)+24)==m.address(g.fn),'wrong holds slot')
    dest = m.function(anon+'ticketControl')
    call = one((p for p,t,_,_,_ in m.funcs[g.fn]['calls'] if t==dest and g.rows[p][0]=='call'),
               'holdsWindow -> ticketControl')
    holds = one((p for p in g.find('mov','edi,0x1') if g.path(p,call,local=True)), 'N150_VA_HOLDS')
    g.dominate(g.first,call,holds)
    return {'VA_HOLDS':holds,'ticketControl':call}


def stores(m):
    g = Flow(m,MMIO+'reg')
    start = one(g.calls('checkSubmission'),'preflight')
    publication = one(g.calls('publicationIntact'),'publicationIntact')
    clock = one(g.calls('sampleClock')+g.find('call',r'[a-f0-9]+ <system_time(?:@[^>]*)?>'),
                'sampleClock or inlined system_time')
    writes = g.find('mov',r'DWORD PTR \[r[a-z0-9]+(?:\+0x0)?\],(?:e[a-z]+|r\d+d)')
    need(len(writes)==2,'expected two distinct SQ and LOAD stores')
    guard,ok,bad = g.truth(start)
    before = g.step(ok,clock)
    need(not any(g.path(bad,x) for x in [clock,publication,*writes]),'preflight failure reaches MMIO')
    deadline = one(g.find('cmp',r'QWORD PTR \[r\w+\+0x[0-9a-f]+\],0x0',before),'deadline enabled')
    nonzero,zero = g.split(g.next[deadline],'jne')
    need(g.path(nonzero,clock) and not g.path(zero,clock),'deadline bypass')
    g.dominate(start,clock,guard,deadline)
    middle = g.step(clock,publication)
    for pc,(op,_,_) in g.rows.items():
        if op=='call' and pc not in (clock,publication) and g.path(clock,pc) and g.path(pc,publication):
            raise ValueError('extra call between clock and publication '+hex(pc))
    # Only the last unsigned comparison decides now < deadline. Earlier
    # comparisons can be the monotonicity checks of an inlined sampleClock.
    expiry = one((p for p in middle if g.rows[p][0] in ('jb','jae')
                  and g.rows[g.prev[p]][0]=='cmp' and
                  re.fullmatch(r'rax,(?:r\w+|QWORD PTR \[r\w+\+0x[0-9a-f]+\])',
                               g.rows[g.prev[p]][1]) and
                  g.path(g.split(p,'jb')[0],publication) and
                  not g.path(g.split(p,'jb')[1],publication)), 'strict now < deadline')
    timely,late = g.split(expiry,'jb')
    need(not any(g.path(late,w) for w in writes),'expired clock reaches store')
    final = g.step(timely,publication)
    managed = one(g.find('cmp',r'BYTE PTR \[r\w+\+0x[0-9a-f]+\],0x0',final),'managed after clock')
    selected,other = g.split(g.next[managed],'jne')
    need(g.path(selected,publication) and not g.path(other,publication),'wrong managed gate polarity')
    # Both fManaged decisions must read the same object field. The first
    # selects checkSubmission rather than the unmanaged stagedIntact path.
    earlier = [p for p in g.pcs if p!=managed and g.rows[p][:2]==g.rows[managed][:2]
               and g.path(p,start,local=True)]
    first = one(earlier,'initial managed guard')
    b = one((p for p in g.step(first,start) if g.rows[p][0] in ('je','jne')
             and g.path(g.split(p,'jne')[0],start) and not g.path(g.split(p,'jne')[1],start)),
            'initial managed dispatch')
    g.dominate(g.first,start,first,b)
    g.dominate(clock,publication,expiry,managed,g.next[managed])
    checked,success,failure = g.truth(publication)
    need(not any(g.path(failure,w) for w in writes),'publication rejection reaches MMIO')
    for w in writes:
        g.dominate(selected,w,publication,checked)
        g.step(success,w)
        for pc,(op,_,_) in g.rows.items():
            if op=='call' and g.path(success,pc) and g.path(pc,w):
                raise ValueError('intervening callback at '+hex(pc))
    selector = one((p for p in g.find('cmp',r'\w+,0x22550') if all(g.path(success,w)
                   and not g.path(success,w,[p]) for w in writes)), 'LOAD selector')
    branch = g.next[selector]
    load_path,sq_path = g.split(branch,'je')
    load = one((w for w in writes if g.path(load_path,w)),'LOAD store')
    sq = one((w for w in writes if g.path(sq_path,w)),'SQ store')
    need(load!=sq and g.rows[load][:2]==g.rows[sq][:2],'distinct MMIO stores with common operand')
    flags = g.step(load_path,load)
    latch = one(g.find('mov',r'BYTE PTR \[r\w+\+0x[0-9a-f]+\],0x1',flags),'only LOAD latch')
    attempt = one(g.find('mov',r'DWORD PTR \[r\w+\+0x[0-9a-f]+\],0x1',flags),'LOAD attempted')
    g.dominate(load_path,load,latch,attempt)
    need(not g.path(sq_path,latch),'SQ sets LOAD latch')
    address = one((p for p in g.pcs if g.rows[p][0] in ('lea','sub','add') and
                   re.search(r'(?:-0x(?:22000|8800)\]|,0x(?:22000|8800|fffde000|ffff7800))$',g.rows[p][1])
                   and g.path(success,p,local=True) and g.path(p,selector,local=True)),
                  'BCS0 register base subtraction')
    g.dominate(success,selector,address)
    post = one((p for p in g.find('mov',r'\w+,DWORD PTR \[r\w+\+0x9c\]')
                if g.path(load,p,local=True) and g.path(sq,p)), 'MI_MODE posting read')
    return {'preflight':start,'preflight_branch':guard,'managed_first':b,
            'deadline_nonzero':g.next[deadline],'clock':clock,'expiry':expiry,
            'managed_again':g.next[managed],'publication':publication,'publication_branch':checked,
            'address':address,'load_selector':branch,'load_latch':latch,'load_attempt':attempt,
            'SQ':sq,'LOAD':load,'posting_read':post}


def neighbour_provider(m):
    """Prove the actual non-null kWindows+40 slot passes N150_VA_NEIGHBOURS."""
    anon='(anonymous namespace)::'
    g=Flow(m,anon+'neighbours')
    need(m.ptr(m.address(anon+'kWindows',48)+40)==m.address(g.fn),'wrong neighbours slot')
    dest=m.function(anon+'ticketControl')
    call=one((p for p,t,_,_,_ in m.funcs[g.fn]['calls'] if t==dest and g.rows[p][0]=='call'),
             'neighbours -> ticketControl')
    check=one((p for p in g.find('mov','edi,0x3') if g.path(p,call,local=True)), 'N150_VA_NEIGHBOURS')
    g.dominate(g.first,call,check)
    return {'VA_NEIGHBOURS':check,'neighbour_ticketControl':call}


def final_live(m):
    """heldAndPowered, provider->holds and PCI identity checks within live()."""
    g=Flow(m,MMIO+'live')
    power=one(g.find('call',r'QWORD PTR \[rbx\+0x48\]'),'fFence.heldAndPowered')
    pb,yes,no=g.truth(power)
    src=one(g.find('mov',r'rax,QWORD PTR \[rbx\+0x3b0\]'),'fProvider')
    test=g.next[src]
    need(g.rows[test][:2]==('test','rax,rax'),'live provider check')
    guard=g.next[test]
    supplied,absent=g.split(guard,'jne')
    ticket=one((p for p in g.find('call',r'QWORD PTR \[rax\+0x18\]')
                if g.path(supplied,p,local=True)),'provider->holds')
    checked,held,lost=g.truth(ticket)
    pci=one(g.find('cmp','eax,0x46d48086'),'device match')
    sub=one(g.find('cmp','eax,0x80391e50'),'subsystem match')
    final=one(g.find('cmp',r'DWORD PTR \[rbx\+0x2c0\],eax'),'GGC')
    g.dominate(g.first,final,power,pb,src,test,guard,pci,sub)
    g.dominate(supplied,final,ticket,checked)
    need(g.path(yes,src,local=True) and g.path(held,pci)
         and not g.path(no,pci) and not g.path(absent,ticket)
         and not g.path(lost,pci),'bypassed power or ownership check')
    for pc in (pci,sub):
        match,mismatch=g.split(g.next[pc],'je')
        need(g.path(match,final) and not g.path(mismatch,final),'device mismatch accepted')
    return {'held_powered':power,'power_gate':pb,'provider_load':src,'provider_test':test,
            'provider_guard':guard,'ticket':ticket,'gate_ticket':checked,
            'pci':pci,'subsystem':sub,'ggc':final}


def final_neighbours(g,live,pte,binding):
    """Resolve the second provider dispatch on the managed path after the clock.

    The provider structure has an optional callback for legacy fixtures.
    Its slot is separately required to be non-null in the production table.
    """
    required=one(g.find('cmp',r'QWORD PTR \[r\w+\+0x3b0\],0x0'),'required fProvider')
    accepted,missing=g.split(g.next[required],'jne')
    need(g.path(accepted,live) and not g.path(missing,live),'fProvider not required')
    lb,ok,failed=g.truth(live)
    exclusive=one(g.find('call',r'QWORD PTR \[rbx\+0x50\]'),'exclusiveBcs0')
    branch,owned,lost=g.truth(exclusive)
    g.step(ok,exclusive)
    need(not g.path(failed,exclusive) and not g.path(failed,pte)
         and not g.path(lost,pte) and not g.path(lost,binding),'owner lost before neighbours')
    reload=one(g.find('mov',r'rax,QWORD PTR \[rbx\+0x3b0\]'),'fProvider reload')
    slot=one(g.find('mov',r'rax,QWORD PTR \[rax\+0x28\]'),'neighbours slot')
    need(g.next[reload]==slot,'wrong source of neighbours slot')
    test=g.next[slot]
    need(g.rows[test][:2]==('test','rax,rax'),'missing neighbours slot test')
    taken=g.next[test]
    supplied,absent=g.split(taken,'jne')
    call=one(g.find('call','rax'),'neighbours call')
    epoch=g.prev[call]
    need(g.rows[epoch][:2]==('mov','rdi,QWORD PTR [rbx+0x2a0]'),'neighbours epoch')
    need(g.path(supplied,call,local=True) and not g.path(absent,call),
         'non-null neighbours dispatch')
    g.dominate(g.first,pte,required,g.next[required],live,lb,exclusive,branch,reload,slot,test,taken)
    g.dominate(owned,call,reload,slot,test,taken,epoch)
    g.dominate(supplied,pte,call)
    accepted,match,drift=g.truth(call)
    need(g.path(match,pte,local=True) and not g.path(drift,pte)
         and not g.path(drift,binding),'neighbours failure ignored')
    g.dominate(supplied,pte,accepted)
    return {'provider_required':required,'provider_required_gate':g.next[required],
            'live_gate':lb,'exclusive':exclusive,'exclusive_gate':branch,
            'provider_reload':reload,'neighbours_slot':slot,
            'neighbours_test':test,'neighbours_guard':taken,'neighbours_epoch':epoch,
            'neighbours_call':call,'neighbours_gate':accepted}


def publication(m):
    g = Flow(m,MMIO+'publicationIntact')
    live = one(g.calls('live'),'final live check')
    pte = one(g.calls('stagedIntact','shadowIntact'),'staged PTE check')
    fw = one(g.calls('firmwareIdle')+g.find('mov',r'\w+,DWORD PTR \[r\w+\+0x314\]'),
             'firmwareIdle or DMA read')
    engine = one(g.calls('checkEngine'),'checkEngine')
    sq = one(g.calls('compareSq'),'compareSq')
    binding = one(g.calls('checkBinding'),'checkBinding')
    sites = {'live':live,'pte':pte,'firmware':fw,'engine':engine,'compare_sq':sq,'binding':binding}
    sites.update(final_neighbours(g,live,pte,binding))
    seq = [pte,fw,engine,sq,binding]
    for pc,nxt in zip(seq,seq[1:]):
        g.dominate(g.first,nxt,pc)
        g.step(pc,nxt)
        if g.rows[pc][0]=='call':
            branch,yes,no = g.truth(pc)
            need(g.path(yes,nxt) and not g.path(no,binding),'publication failure ignored '+hex(pc))
            sites['gate_'+hex(pc)]=branch
    for reg in ('234','29c','9c','3c','b0','b8'):
        read = one(g.find('mov',r'\w+,DWORD PTR \[r\w+\+0x'+reg+r'\]',g.step(fw,engine)),
                   'BCS register +0x'+reg)
        g.dominate(fw,engine,read)
        sites['reg_'+reg] = read
    tail = g.step(sq,binding)
    pristine = one(g.find('mov','edx,0x1',tail),'pristine=true')
    no_refresh = one(g.find('xor','ecx,ecx',tail)+g.find('mov','ecx,0x0',tail),'refresh=false')
    g.dominate(sq,binding,pristine,no_refresh)
    sites.update(pristine=pristine,no_refresh=no_refresh)
    return sites


def hwsp(m):
    g = Flow(m,MMIO+'checkBinding')
    read = one(g.find('mov',r'\w+,DWORD PTR \[r\w+\+0xc8\]'),'HWSP preempt word')
    reg,base = re.fullmatch(r'(\w+),DWORD PTR \[(r\w+)\+0xc8\]',g.rows[read][1]).groups()
    test = g.next[read]
    need(g.rows[test][:2]==('test',reg+','+reg),'missing preempt zero test')
    branch = g.next[test]
    zero,nonzero = g.split(branch,'je')
    sentinel = one(g.find('mov',r'\w+,DWORD PTR \['+base+r'\+0x100\]'),'HWSP sentinel')
    need(g.path(zero,sentinel) and not g.path(nonzero,sentinel),'nonzero preempt word accepted')
    g.dominate(g.first,sentinel,read,test,branch)
    dst = g.rows[sentinel][1].split(',')[0]
    poison = g.next[sentinel]
    need(g.rows[poison][:2]==('cmp',dst+',0x5a5a5a5a'),'missing HWSP poison check')
    tails = g.find('mov',r'\w+,DWORD PTR \['+base+r'\+0xbc\]')
    need(len(tails)==2, 'expected two CSB tail reads from same HWSP')
    g.dominate(g.first,read,*tails)
    reason = one((p for p in g.find('mov',r'DWORD PTR \[[^]]+\],0x1f')
                  if g.path(nonzero,p,local=True)),'Trace::Content rejection')
    return {'csb_tail_1':tails[0],'csb_tail_2':tails[1],'hwsp_c8':read,
            'preempt_test':test,'nonzero_reject':branch,'poison':poison,'content_failure':reason}


def cold(m):
    g = Flow(m,'(anonymous namespace)::emitFinal')
    need(m.ptr(m.address('gN150BootTrace',32)+24)==m.address(g.fn),'wrong cold trace emitter')
    def key(addr,token):
        try:
            return m.data(addr,len(token))==token
        except ValueError:
            return False
    def formats(token):
        return [p for p,(op,args,addr) in g.rows.items() if op=='lea' and addr and
                args.startswith('rdi,') and key(addr,token)]
    def emit(ref):
        dest=one((p for p in g.find('call',r'.*<dprintf(?:\(.*\))?(?:@[^>]*)?>')
                  if g.path(ref,p,local=True)),'trace dprintf')
        need(not any(g.rows[pc][1].startswith(('rdi,','edi,')) for pc in g.step(ref,dest)[1:]),
             'format pointer overwritten')
        return dest
    csb=one(formats(b'%sn150_csb raw=%u seed=%u bind=%u load=%u done=%u tail=%u stop=%u exit=%u mask=%u end\n\0'),
            'CSB format reference')
    csblog=emit(csb)
    refs=formats(COLD)
    need(len(refs)==2,'cold format in seeded and unseeded branches')
    tagged=one((p for p in refs if g.path(p,csb)),'seeded')
    plain=one((p for p in refs if not g.path(p,csb)),'unseeded')
    on,off=emit(tagged),emit(plain)
    need(on!=off, 'cold trace branches should be distinct')
    valid=one((p for p in g.find('test',r'\w+,0x10000') if g.path(p,tagged,local=True)),
              'cold bit 16')
    branch=g.next[valid]
    yes,no=g.split(branch,'jne')
    seed=one(g.find('cmp',r'DWORD PTR \[rip\+\w+\],0x10000',g.step(yes,tagged)),'seed sentinel')
    seeded,missing=g.split(g.next[seed],'jne')
    need(not g.path(no,on) and not g.path(no,off) and g.path(yes,seed)
         and g.path(seeded,on) and g.path(missing,off) and not g.path(missing,on)
         and not g.path(seeded,off), 'cold/seed polarity')
    part=g.step(yes,on)
    eq=one(g.find('shr',r'r8d,0x11',part),'EQ_INVALID argument')
    mask=one(g.find('shr',r'r9d,0x12',part),'mask_all argument')
    reset=one(g.find('shr',r'\w+,0x14',part),'reset phase argument')
    for dst,ref in ((on,tagged),(off,plain)):
        g.dominate(g.first,dst,valid,branch,eq,mask,reset,seed,g.next[seed],ref)
    g.dominate(g.first,csblog,csb,on)
    return dict(cold_present=branch,cold_eq=eq,cold_mask=mask,cold_reset=reset,
                seed_present=seed,seed_branch=g.next[seed],cold_tagged=tagged,cold_plain=plain,
                cold_tagged_log=on,cold_plain_log=off,csb_format=csb,csb_log=csblog)


def verify(readers,path,fixture):
    lib=runpy.run_path(str(readers/'linkage.py'))
    m=lib['Module'](path)
    externals=set().union(*(m.funcs[m.function(MMIO+s)]['external'] for s in ('reg','sampleClock')))
    need(('system_time@KERNEL_BASE' in externals) != fixture, 'native/fixture mismatch')
    print('ELF_SHA256',hashlib.sha256(m.raw).hexdigest())
    total=0
    for fn,check in ((MMIO+'reg',stores),(MMIO+'reg',order),('(anonymous namespace)::holdsWindow',provider),
                     ('(anonymous namespace)::neighbours',neighbour_provider),
                     (MMIO+'live',final_live),(MMIO+'publicationIntact',publication),
                     (MMIO+'checkBinding',hwsp),('(anonymous namespace)::emitFinal',cold)):
        rows=m.code[m.function(fn)]
        try:
            sites=check(m)
        except Exception:
            for pc,(op,args,_) in rows.items():
                print(fn,hex(pc),op,args)
            raise
        for label,pc in sites.items():
            m.data(pc,1,5)
            op,args,rip=rows[pc]
            print('SITE',label,hex(pc),op,args)
            changes = [('invert', (INVERT[op],args,rip))] if op in INVERT else [('omit',('nop','',None))]
            # Exercise meaningful alternatives, not only omitted instructions.
            if label=='expiry':
                changes.append(('deadline_equal',('jbe' if op=='jb' else 'ja',args,rip)))
            if label=='hwsp_c8':
                changes.append(('wrong_preempt_word',(op,args.replace('+0xc8]','+0xc4]'),rip)))
            if label=='no_refresh':
                changes.append(('reenter_refresh',('mov','ecx,0x1',None)))
            if label=='ticket':
                changes.append(('claim_instead_of_holds',(op,args.replace('+0x18]','+0x10]'),rip)))
            if label=='VA_NEIGHBOURS':
                changes.append(('holds_instead_of_neighbours',(op,'edi,0x1',rip)))
            if label=='neighbours_slot':
                changes.append(('wrong_slot',(op,args.replace('+0x28]','+0x18]'),rip)))
            if label=='cold_mask':
                changes.append(('alias_eq_bit',(op,args.replace('0x12','0x11'),rip)))
            for how,patch in changes:
                need(patch!=rows[pc], 'mutation did not change instruction')
                try:
                    rows[pc]=patch
                    try:
                        check(m)
                    except ValueError:
                        total+=1
                        print('REJECT',label,hex(pc),how)
                    else:
                        raise ValueError('accepted decoded mutation '+label+' '+how)
                finally:
                    rows[pc]=(op,args,rip)
        if check is stores:
            # Inject a previously absent callback into the common success
            # path after the bool guard. The original guard remains intact.
            g=Flow(m,fn)
            good,_=g.split(sites['publication_branch'],'jne')
            landing=g.step(good,sites['load_selector'])
            pos=one(g.find('mov',r'BYTE PTR \[r\w+\+0x[0-9a-f]+\],0x1',landing),
                    'common write attempt marker')
            original=rows[pos]
            try:
                rows[pos]=('call','rax',None)
                try:
                    check(m)
                except ValueError as exc:
                    need('missing local path' in str(exc) or 'intervening callback' in str(exc),
                         'unexpected failure on late callback')
                    total+=1
                    print('REJECT callback_after_publication',hex(pos))
                else:
                    raise ValueError('accepted callback after final publication check')
            finally:
                rows[pos]=original
    print('TL15_K_STATIC=PASS', 'HOST_FIXTURE' if fixture else 'NATIVE_ELF',
          'mutations='+str(total), 'scope=managed_with_deadline NO_TARGET_EXECUTION NO_HARDWARE')


if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('readers',type=Path)
    args.add_argument('folder',type=Path)
    args.add_argument('--fixture',action='store_true')
    a=args.parse_args()
    verify(a.readers,a.folder/'n150_offscreen_review',a.fixture)
