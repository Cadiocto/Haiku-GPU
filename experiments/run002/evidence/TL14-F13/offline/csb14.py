#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL14 CSB instruction checks for x86-64 modules extracted by offline replay.

Run after the existing image, symbol and route checks. No target execution.
Use the replay's linkage.py decoder and its matching run002_native_stack.py.
Changes for negative controls exist only in the decoded instruction graph.
"""
import argparse
import hashlib
from pathlib import Path
import re
import runpy

P = 'n150_copy::NativeEnginePark::'
G = 'n150_copy::NativeGpuMmio::'
B = 'n150_copy::BcsPollingBinding::'
O = 'n150_copy::BcsCsb::observe'
INVERSE = {'je': 'jne', 'jne': 'je', 'ja': 'jbe', 'jbe': 'ja'}


def need(ok, what):
    if not ok:
        raise ValueError(what)


def one(values, label):
    values = list(values)
    need(len(values) == 1, (label, list(map(hex, values))))
    return values[0]


class Flow:
    def __init__(self, m, fn):
        self.m = m
        self.fn = fn if fn in m.code else m.function(fn)
        self.rows = m.code[self.fn]
        self.pcs = list(self.rows)
        self.first = self.pcs[0]
        self.next = dict(zip(self.pcs, self.pcs[1:]))
        self.prev = dict(zip(self.pcs[1:], self.pcs))
        self.edges = {}
        for pc, (op, args, _) in self.rows.items():
            dest = []
            if op.startswith('j'):
                s = args.split()[0]
                need(re.fullmatch('[a-f0-9]+', s), 'indirect jump at ' + hex(pc))
                if int(s, 16) in self.rows:
                    dest.append(int(s, 16))
            if op not in ('jmp', 'ret', 'retq', 'ud2', 'int3', 'hlt') and pc in self.next:
                dest.append(self.next[pc])
            self.edges[pc] = dest

    def find(self, op, args, within=None):
        return [p for p in (self.pcs if within is None else within)
                if self.rows[p][0] == op and re.fullmatch(args, self.rows[p][1])]

    def calls(self, target):
        return [pc for pc, name, _, tail, _ in self.m.funcs[self.fn]['calls']
                if name.startswith(target+'(') and self.rows[pc][0] == ('jmp' if tail else 'call')]

    def path(self, src, dst, omit=(), local=False):
        todo, seen = [(src, [])], set(omit)
        while todo:
            pc, steps = todo.pop()
            if pc in seen or pc not in self.rows:
                continue
            seen.add(pc)
            if pc == dst:
                return steps+[pc]
            if local and pc != src and self.rows[pc][0] == 'call':
                continue
            todo.extend((nxt, steps+[pc]) for nxt in self.edges[pc])
        return []

    def step(self, src, dst):
        path = self.path(src, dst, local=True)
        need(path, 'missing local path '+hex(src)+' -> '+hex(dst))
        return path

    def dominate(self, src, dst, *guards):
        need(self.path(src, dst), 'dead path '+hex(src)+' -> '+hex(dst))
        for pc in guards:
            need(not self.path(src, dst, [pc]), 'bypassed guard '+hex(pc)+' -> '+hex(dst))

    def guard(self, test, op, dst):
        branch = self.next[test]
        code, args, _ = self.rows[branch]
        need(code in (op, INVERSE[op]) and len(self.edges[branch]) == 2,
             'missing guard '+hex(branch))
        taken = int(args.split()[0], 16)
        nxt = self.next[branch]
        good, bad = (taken, nxt) if code == op else (nxt, taken)
        need(self.path(good, dst) and not self.path(bad, dst), 'guard polarity '+hex(branch))
        return branch

    def checked(self, call, dst):
        test = self.next[call]
        need(self.rows[test][:2] == ('test', 'al,al'), 'missing result test '+hex(call))
        return self.guard(test, 'jne', dst)


def capture(g):
    adopt = one(g.calls(P+'adopt'), 'cold adoption')
    token = one(g.find('cmp', r'\w+,0x7007'), 'exact cold sample')
    reg = g.rows[token][1].split(',')[0]
    ctrl = one(g.find('cmp', reg+',0x7'), 'zero-extension control')
    guard = g.guard(ctrl, 'je', adopt)
    # A matched pair takes a different path. In the mismatch path accept
    # only these two exact observations, then require another UC sampling.
    branch = g.next[token]
    need(g.rows[branch][0] in ('je', 'jne'), 'cold branch')
    target = int(g.rows[branch][1].split()[0], 16)
    yes, no = (target, g.next[branch]) if g.rows[branch][0] == 'je' else (g.next[branch], target)
    need(g.path(yes, adopt) and not g.path(yes, ctrl) and g.path(no, ctrl)
         and not g.path(no, adopt, [ctrl]), 'cold sample polarity')
    ptrs = g.find('mov', 'esi,0x223a0')
    before = [p for p in ptrs if g.path(p, token)]
    need(before and not g.path(g.first, token, before), 'no initial cursor')
    after = one((p for p in ptrs if g.path(token, p) and g.path(p, adopt)), 'repeat cursor')
    reread = one((p for p in g.calls(P+'read') if g.path(after, p, local=True)), 'MMIO reread')
    need(not any(g.rows[pc][1].startswith('esi,') for pc in g.step(after,reread)[1:]),
         'CSB read argument overwritten')
    g.dominate(g.first, adopt, after, reread)
    return dict(raw=token, sample_branch=branch, control=ctrl, control_branch=guard,
                reread_at=after, reread=reread, adopt=adopt)


def nearby(g, pc, n=10):
    i = g.pcs.index(pc)
    return g.pcs[max(0,i-n):i]


def result(g, call, dst):
    # GCC may schedule argument reloads between CALL, TEST and Jcc.
    pc = g.next[call]
    for _ in range(6):
        if g.rows[pc][0]!='mov':
            break
        pc = g.next[pc]
    need(g.rows[pc][:2] == ('test','al,al'), 'missing return check '+hex(call))
    test=pc
    pc=g.next[test]
    for _ in range(5):
        if g.rows[pc][0]!='mov':
            break
        pc = g.next[pc]
    return test, g.guard(g.prev[pc], 'jne', dst)


def offset(g, n):
    return one(g.find('lea',r'r\w+,\[r\w+\+'+hex(n)+r'\]')+
               g.find('add',r'r\w+,'+hex(n)), 'offset '+hex(n))


def sequence(g, start, label, *instructions):
    """Exact adjacent instructions. Return all sites for mutation testing."""
    sites={}
    pc=start
    for i,expected in enumerate(instructions):
        need(pc in g.rows and ' '.join(g.rows[pc][:2])==expected,(label,i,expected,pc))
        sites[label+str(i)]=pc
        pc=g.next.get(pc)
    return sites


def native_seed_address(g, write, mode):
    # Native GCC subtracts the UC page offset from the absolute address,
    # rounds down to the dword boundary and spills the computed pointer.
    start=one(g.find('mov','edi,0x223a0'),'absolute CSB_PTR')
    sites=sequence(g,start,'address','mov edi,0x223a0','sub rdi,rsi',
                   'mov rsi,rdi','and esi,0xfffffffc','add rdx,rsi')
    spill=g.next[sites['address4']]
    code,args,_=g.rows[spill]
    need(code=='mov' and re.fullmatch(r'QWORD PTR \[rbp-0x[\da-f]+\],rdx',args),
         'CSB_PTR spill')
    slot=args.split(',')[0]
    guard=one(g.find('cmp',re.escape(slot)+',0x0'),'CSB_PTR null check')
    need(g.path(spill,guard),'disconnected CSB_PTR')
    g.dominate(g.first,mode,guard)
    need(g.rows[g.prev[write]][:2]==('mov','rax,'+slot)
         and g.rows[write][1].startswith('DWORD PTR [rax],'),'CSB_PTR write address')
    sites.update(address_spill=spill,address_guard=guard,
                 address_valid=g.guard(guard,'jne',mode))
    return sites


def stopped(g):
    reset = one(g.calls(P+'resetCopy'), 'BCS0 local reset')
    mode = one(g.find('mov', r'DWORD PTR \[[^]]+\],0x80008'), 'enable')
    write = one(g.find('mov', r'DWORD PTR \[[^]]+\],0xffff0000'), 'owned CSB seed')
    ok = g.checked(reset, mode)
    if b'KERNEL_BASE\0' in g.m.raw:
        address=native_seed_address(g,write,mode)
    else:
        address={'address':offset(g,0x3a0)}
        need(g.path(address['address'],mode), 'CSB_PTR reference')
    slot=g.rows[write][1].split(',')[0]
    post = g.next[write]
    spill={}
    if g.rows[post][0]=='mov' and ',QWORD PTR [rbp-' in g.rows[post][1]:
        before=g.prev[write]
        need(g.rows[before][:2]==g.rows[post][:2], 'reloaded seed register')
        spill=dict(preload=before,reload=post)
        post=g.next[post]
    op,addr,_=g.rows[post]
    need(op=='mov' and addr.endswith(','+slot), 'CSB MMIO post')
    reg=addr.split(',')[0]
    published = one((p for p in g.find('or', r'DWORD PTR \[r\w+\+0xb8\],0x80000')
                       if g.path(post,p)), 'working baseline flag')
    tests=one(g.find('test', reg+','+reg,g.step(post,published)), 'zero CSB seed test')
    guarded=g.guard(tests,'je',published)
    ready = one((p for p in g.find('call',r'.*::adopt\(.*\)::*\{lambda.*')
                 if g.path(p,write,local=True)),'preseed owner')
    target=g.rows[ready][1]
    check = one((p for p in g.find('call',re.escape(target)) if g.path(published,p)),
                'repeat same owner after seed')
    g.dominate(g.first,write,reset,ok,mode,ready)
    g.dominate(g.first,check,write,post,tests,guarded,published)
    need(not g.path(post,write), 'seed retry possible')
    vector = one(g.find('or',r'\w+,0x199'),'required BCS HWSTAM bits')
    combine=g.next[vector]
    compare=g.next[combine]
    need(g.rows[combine][0]=='and' and g.rows[compare][0]=='cmp', 'HWSTAM masked equality')
    guard=g.guard(compare,'je',mode)
    stable=one((p for p in g.find('cmp',r'\w+,DWORD PTR \[\w+\+0xb4\]')
                if g.path(p,mode)), 'stable posted HWSTAM')
    g.dominate(g.first,mode,vector,combine,compare,guard,stable)
    ptrs=g.find('cmp',r'\w+,0xf00f')
    need(len(ptrs)==2,'initial and delayed cursor')
    for sample in ptrs:
        need(g.path(mode,sample) and g.path(sample,write)
             and not g.path(g.first,sample,[mode]) and not g.path(write,sample),
             'wider cursor outside mode change')
    return dict(reset=reset,reset_ok=ok,mode=mode,ready=ready,switched=ptrs[0],late=ptrs[1],
                hwstam=vector,combine=combine,mask_cmp=compare,masked=guard,stable=stable,
                mask_stable=g.guard(stable,'je',mode),
                owner_ok=g.checked(ready,write),seed=write,posted=post,zero=tests,
                seed_guard=guarded,published=published,post_ready=check,**spill,**address)


def native_rejection(g, compare, mask):
    # The native compiler merges the HWS and cursor failures. It encodes
    # Activate * 10 + Hws + (maskPost == workingMask), i.e. 92 or 93.
    fail=one((p for p in g.find('mov',r'DWORD PTR \[r9\+0x278\],0x5')
              if g.path(compare,p)), 'Preimage switch failure')
    need(g.edges[g.next[compare]][0]==fail and g.next[g.next[mask]]==fail,
         'HWS and CSB failures must share the rejection path')
    need(g.rows[mask][:2]==('cmp','DWORD PTR [r10+0xb4],eax')
         and g.rows[compare][:2]==('cmp','edx,DWORD PTR [r10+0xc]'),
         'different working image')
    sites=sequence(g,fail,'reject','mov DWORD PTR [r9+0x278],0x5',
                   'mov rcx,QWORD PTR [r12+0x20]','mov rdx,QWORD PTR [r12+0x8]',
                   'cmp DWORD PTR [rcx+0xb4],eax','sete al',
                   'mov ecx,DWORD PTR [rdx+0x20c]','movzx eax,al',
                   'add eax,0x2','test ecx,ecx')
    record=g.next[g.next[sites['reject8']]]
    sites.update(sequence(g,record,'reason','add eax,0x5a','mov DWORD PTR [rdx+0x20c],eax'))
    sites['sticky']=g.guard(sites['reject8'],'je',record)
    refused=g.edges[sites['sticky']][0]
    need(g.rows[refused][:2]==('xor','r8d,r8d') and
         g.edges[g.next[sites['reason1']]]==[refused],'fail closed on both rejection paths')
    sites['refused']=refused
    return fail,sites


def ready_check(g):
    admit=one(g.find('call',r'QWORD PTR \[r\w+\+0x140\]'),'final work permission')
    peer=one((p for p in g.calls(P+'peersStopped') if g.path(admit,p)), 'neighbours')
    mode=one(g.find('mov','esi,0x2229c'), 'final mode')
    eq=one(g.find('mov','esi,0x22234'), 'final EQ')
    compare=one(g.find('cmp',r'(?:\w+,DWORD PTR \[r\w+\+0xc\]|DWORD PTR \[r\w+\+0xc\],\w+)'),
                'final cursor')
    idle=one(g.calls(P+'resetIdle'),'reset completion before seed')
    mask=one((p for p in g.find('cmp',r'DWORD PTR \[\w+\+0xb4\],\w+') if g.path(p,compare)),
             'held HWSTAM')
    if b'KERNEL_BASE\0' in g.m.raw:
        fail,failure=native_rejection(g,compare,mask)
    else:
        fail=one((p for p in g.find('mov',r'\w+,0x3') if g.path(compare,p)), 'cursor failure')
        failure={'csb_fail': fail}
    g.dominate(g.first,compare,admit,peer,idle,mode,eq,mask)
    need(g.path(compare,fail), 'missing cursor rejection')
    return dict(admit=admit,authorized=g.checked(admit,peer),peers=peer,peer_ok=g.checked(peer,mode),
                idle=idle,reset_ok=g.checked(idle,mode),hwstam=mask,masked=g.guard(mask,'je',compare),
                mode=mode,eq=eq,compare=compare,unequal=g.guard(compare,'jne',fail),**failure)


def client(g):
    cursor = one(g.find('mov', r'edx,DWORD PTR \[r\w+\+0xc\]'), 'working cursor')
    raw = one(g.find('movzx', r'ecx,WORD PTR \[r\w+\+0xb8\]'), 'firmware cursor')
    flag = one(g.find('test', r'BYTE PTR \[r\w+\+0xba\],0x8'), 'seed flag')
    mode = one(g.find('cmp', r'DWORD PTR \[r\w+\+0xd4\],0x2'), 'confirmed adoption')
    proof = one((p for p in g.calls(G+'preimage') if g.path(flag, p)), 'preimage validation')
    bind = one((p for p in g.calls(B+'bind') if g.path(cursor, p, local=True)), 'owned bind')
    g.dominate(flag, bind, proof, cursor, raw)
    return dict(mode=mode, adopted=g.guard(mode, 'je', proof), flag=flag, seeded=g.guard(flag, 'jne', proof),
                proof=proof, intact=g.checked(proof, bind), raw=raw, cursor=cursor, bind=bind)


def transfer(g):
    calls = g.calls(B+'writeAndCheck')
    need(len(calls) == 2, 'HWS and CSB writes')
    seed = one(g.find('mov', 'edx,0xffff0000'), 'resident CSB value')
    csb = one((p for p in calls if g.path(seed, p, local=True)), 'CSB write')
    hws = one((p for p in calls if p != csb), 'HWS write')
    arg = one((p for p in g.find('mov', 'esi,0x22080') if g.path(p, hws, local=True)),
              'HWS register')
    ptr = one((p for p in g.find('mov', 'esi,0x223a0') if g.path(p, csb, local=True)),
              'CSB register')
    mask = one((p for p in g.find('mov', 'ecx,0xffff') if g.path(p, csb, local=True)),
               'CSB readback mask')
    g.dominate(g.first, hws, arg)
    g.dominate(g.first, csb, ptr, mask)
    need(not g.path(csb, hws), 'incorrect binding order')
    result = dict(hws_arg=arg, hws=hws, hws_ok=g.checked(hws, csb), csb_arg=ptr,
                  seed=seed, mask=mask, csb=csb)
    if g.fn.startswith(B+'bind('):
        g.dominate(g.first, csb, hws, seed)
        managed = one(g.find('cmp',r'\w+,0xffffffff'),'managed seed sentinel')
        reg=g.rows[managed][1].split(',')[0]
        zero=one(g.find('test',reg+','+reg),'zero managed seed')
        sample=one(g.find('cmp',r'(?:'+reg+r',\w+|\w+,'+reg+r')',g.step(zero,hws)), 'cursor equality')
        g.dominate(zero,hws,sample)
        result.update(sentinel=managed,zero=zero,managed_zero=g.guard(zero,'je',hws),
                      sample=sample,authorized=g.guard(sample,'je',hws))
    return result


def mmio(g):
    command = one(g.find('cmp', r'\w+,0xffff0000'), 'resident CSB write restriction')
    check = one((p for p in g.calls(G+'bcsIdle') if g.path(command, p, local=True)),
                'idle check after allowed CSB command')
    guard = g.guard(command, 'je', check)
    prior = one(g.find('mov', r'\w+,DWORD PTR \[r\w+\+0x3a0\]'), 'retained cursor reread')
    need(g.path(check, prior), 'missing retained preimage check')
    return dict(command=command, permit=guard, idle=check, prior=prior)


def binding(g):
    gate = one(g.find('lfence', ''), 'HWSP read barrier')
    begin = one(g.find('lea', r'\w+,\[r\w+\+0x40\]'), 'first CSB slot')
    limit = one(g.find('lea', r'\w+,\[r\w+\+0xa0\]'), '12 CSB slots')
    sample = g.find('mov', r'\w+,DWORD PTR \[r\w+\+0xbc\]')
    need(len(sample) == 2, 'two HWSP tail reads')
    first, last = sample
    g.dominate(g.first, last, first, gate, begin, limit)
    result = dict(first=first, fence=gate, begin=begin, limit=limit, last=last)
    checks=g.find('call',r'.*::checkBinding\(.*\)::\{lambda.*')
    need(len(checks)==2 and g.path(checks[0],first) and g.path(last,checks[1]),'binding checks')
    for n,pc in enumerate((first,last)):
        reg=g.rows[pc][1].split(',')[0]
        zero=g.next[pc]
        need(g.rows[zero][:2]==('test',reg+','+reg),'initial HWSP tail must be zero')
        result['zero'+str(n)]=zero
        result['zero_ok'+str(n)]=g.guard(zero,'je',last if not n else checks[1])
    result.update(before=checks[0],after=checks[1])
    return result


def complete(g):
    result={}
    resets = g.find('and', r'(?:[abcd]h,0xdf|\w+,0x(?:ffff)?dfff)')
    need(len(resets)==1, 'stopped/retired CSB predicate')
    for i, mask in enumerate(resets):
        reg = g.rows[mask][1].split(',')[0]
        if reg.endswith('h'):
            reg='e'+reg[0]+'x'
        finish=g.next[mask]
        need(g.rows[finish][:2]==('cmp',reg+',0x2'), 'accept only 2 or 0x2002')
        result['mask'+str(i)] = mask
        result['writer'+str(i)] = finish
        full=one(g.find('cmp',r'(?:\w+,DWORD PTR \[\w+\+0x520\]|DWORD PTR \[\w+\+0x520\],\w+)'),
                 'pin full 16-bit completion word')
        result['same_word']=full
        result['done_ok']=g.guard(finish,'je',full)
    return result


def events(g):
    reads = g.find('mov', r'\w+,DWORD PTR \[r\w+\+0xbc\]')
    barriers = g.find('lfence', '')
    a = g.find('mov', r'\w+,QWORD PTR \[r\w+\+0x48\]')
    b = g.find('mov', r'\w+,QWORD PTR \[r\w+\+0x50\]')
    need(len(a) == len(b) == 2 and len(reads) >= 2, 'two samples of the two owned events')
    mid = one((p for p in reads if g.path(a[0], p) and g.path(p, a[1])), 'cursor between event samples')
    first = one((p for p in reads if g.path(p, a[0])), 'initial cursor')
    f0 = one((p for p in barriers if g.path(first, p) and g.path(p, a[0])), 'cursor before data')
    f1 = one((p for p in barriers if g.path(b[0], p) and g.path(p, mid)), 'data before second cursor')
    f2 = one((p for p in barriers if g.path(mid, p) and g.path(p, a[1])), 'cursor before second data')
    # GCC can keep the zero-entry path through both cursor reads. It
    # tests the SAME unchanged count register twice in this lowering.
    g.dominate(g.first, a[1], first, f0, f1, mid, f2)
    g.dominate(g.first, b[1], first, f0, f1, mid, f2)
    cond={}
    for label,reads_,cmp_,branch in [('enter',a,'test','je'),('away',b,'cmp','jne')]:
        reg=None
        for n,pc in enumerate(reads_):
            j=g.prev[pc]
            t=g.prev[j]
            target=g.rows[t][1].split(',')[0]
            if reg is None: reg=target
            need(reg==target and g.rows[t][:2]==(cmp_,reg+','+(reg if label=='enter' else '0x2')),'unchanged event count')
            need(g.rows[j][0]==branch and g.edges[j][1]==pc and not g.path(g.edges[j][0],pc),
                 'event count guard')
            cond[label+'_test'+str(n)]=t
            cond[label+'_skip'+str(n)]=j
        if label=='enter':
            same=reg
        need(reg==same,'same counter for both events')
    for pc in g.pcs:
        if not cond['enter_test0'] < pc < cond['away_test1']: continue
        op,operands,_=g.rows[pc]
        need(op!='call' and (op in ('test','cmp') or operands.split(',')[0]!=same),
             'count modified before second event sample')
    second=g.rows[mid][1].split(',')[0]
    prior=g.rows[first][1].split(',')[0]
    back=g.next[mid]
    lim=g.next[g.next[back]]
    need(g.rows[back][:2]==('cmp',second+','+prior) and g.rows[g.next[back]][0]=='jb'
         and g.rows[lim][:2]==('cmp',second+',0x2') and g.rows[g.next[lim]][0]=='ja'
         and g.edges[g.next[back]][0]==g.edges[g.next[lim]][0]
         and not g.path(g.edges[g.next[lim]][0],f2),'regressed or out-of-range HWSP tail')
    cond.update(back=back,regressed=g.next[back],upper=lim,outside=g.next[lim])
    to = one(g.find('shr', r'\w+,0xf'), 'to-context shift')
    away = one(g.find('shr', r'\w+,0x2f'), 'away-context shift')
    need(g.path(b[1], to) and g.path(b[1], away), 'tag extraction path')
    poison_base=one(g.find('lea',r'\w+,\[r\w+\+0x40\]'),'poison slot zero')
    poison_limit=one((p for p in g.find('cmp',r'\w+,0xb')
                      if g.path(poison_base,p,local=True)), 'poison slot upper bound')
    poison_read=one(g.find('mov',r'\w+,QWORD PTR \[r\w+\]',g.step(poison_base,poison_limit)),
                    'read unowned slots')
    g.dominate(g.first,a[0],poison_base)
    need(g.path(poison_read,poison_limit,local=True),'poison boundary')
    return dict(poison=poison_base,unowned=poison_read,limit=poison_limit,cursor0=first, fence0=f0, enter0=a[0], away0=b[0], fence1=f1, cursor1=mid,
                fence2=f2, enter1=a[1], away1=b[1], to=to, away=away, **cond)


def native_reset_addresses(g, req, launch):
    # Native GCC emits three RESET_CTL calculations sharing one final
    # scaling step. GDRST belongs to a different page and spills to stack.
    starts=g.find('mov','r8d,0x220d0')
    need(len(starts)==3,'RESET_CTL page paths')
    scale=one(g.find('shr','r8d,0x2',
                     g.step(starts[0],one(g.find('add','r14,rcx'),'RESET_CTL page base'))),
              'RESET_CTL scaling')
    sites=sequence(g,scale,'ctl_address','shr r8d,0x2','lea r14d,[r8*4+0x0]','add r14,rcx')
    need(g.rows[req][1].startswith('DWORD PTR [r14],') and g.path(scale,req),
         'RESET_CTL destination')
    for i,start in enumerate(starts):
        path=g.step(start,scale)
        need(len(path)<=7 and all(g.rows[p][0] in ('mov','sub','and','add','jmp','lea')
                                  for p in path[:-1]),'unexpected page calculation')
        sub=one(g.find('sub','r8d,edx',path),'RESET_CTL subtract')
        need(all(g.rows[p][1].split(',')[0] not in ('r8','r8d','edx','rdx')
                 for p in path[1:-1] if p!=sub),'RESET_CTL overwritten')
        sites['request_address'+str(i)]=start
        sites['request_subtract'+str(i)]=sub
    domain=one(g.find('mov','r10d,0x941c'),'GDRST absolute register')
    use=one(g.find('mov','esi,r10d'),'GDRST address copy')
    g.dominate(g.first,use,domain)
    sites['domain_address']=domain
    sites.update(sequence(g,use,'domain','mov esi,r10d','sub esi,edx','cmp esi,0xffc'))
    scale=g.next[g.next[sites['domain2']]]
    need(g.rows[g.next[sites['domain2']]][0]=='ja','GDRST page bound')
    sites['domain_guard']=g.next[sites['domain2']]
    sites.update(sequence(g,scale,'domain_scale','shr esi,0x2','lea edx,[rsi*4+0x0]','add rcx,rdx'))
    spill=g.next[sites['domain_scale2']]
    code,args,_=g.rows[spill]
    need(code=='mov' and re.fullmatch(r'QWORD PTR \[rbp-0x[\da-f]+\],rcx',args),
         'GDRST spill')
    slot=args.split(',')[0]
    load=one((p for p in g.find('mov','rdi,'+re.escape(slot))
              if g.path(p,launch,local=True)),'GDRST destination reload')
    g.dominate(g.first,launch,load)
    need(g.path(spill,load) and g.rows[launch][1]=='DWORD PTR [rdi],0x4' and
         not any(g.rows[p][1].split(',')[0] in ('edi','rdi') for p in g.step(load,launch)[1:]),
         'GDRST destination')
    sites.update(domain_spill=spill,domain_load=load)
    return sites


def native_round_guards(g, loop, split, launch):
    # Pin both the GT stage table and the cold snapshot index. The former
    # is indexed by 0/1, the latter by 4/5.
    code,args,table=g.rows[loop]
    need(code=='lea' and args.startswith('rax,[rip+') and table and
         g.m.data(table,8)==bytes.fromhex('04000000 05000000'),'GT reset phases')
    sites={'phase_table': loop}
    sites.update(sequence(g,g.next[loop],'phase','mov edx,r15d',
                          'mov rdi,QWORD PTR [rbp-0xe8]','mov eax,DWORD PTR [rax+r15*4]',
                          'shl edx,0x14','add edx,0x400000','mov DWORD PTR [rbx+0x364],eax'))
    # First RESET_CTL sample admits 2 or 3. Only the second may also
    # admit 0, after the first acknowledged domain reset.
    joins=[]
    for i,edge in enumerate(g.edges[g.next[split]]):
        sample=one((p for p in g.find('mov',r'esi,DWORD PTR \[r14\]') if
                    g.path(edge,p,[launch])),'round-specific RESET_CTL')
        g.dominate(edge,launch,sample)
        name='round'+str(i+1)+'_'
        sites.update(sequence(g,sample,name,'mov esi,DWORD PTR [r14]',
                     'or DWORD PTR [rbx+0x25c],'+hex(1<<i),'mov ecx,esi','and ecx,0x7',
                     'lea eax,[rcx-0x2]','mov DWORD PTR [rbx+'+hex(0x260+4*i)+'],ecx',
                     'cmp eax,0x1'))
        valid=g.next[sites[name+'6']]
        need(g.rows[valid][0]=='jbe','accept only 2/3')
        sites[name+'pair']=valid
        ok,bad=g.edges[valid]
        joins.append(ok)
        if i==0:
            need(not g.path(bad,launch),'zero accepted in first round')
        else:
            need(g.rows[bad][:2]==('test','ecx,ecx') and g.next[g.next[bad]]==ok,
                 'zero check in second round')
            sites['second_zero']=bad
            sites['second_zero_ok']=g.guard(bad,'je',launch)
    need(joins[0]==joins[1],'disjoint request ownership checks')
    owner=joins[0]
    need(g.rows[owner][:2]==('cmp','BYTE PTR [rbp-0xc1],0x0')
         and g.rows[g.next[owner]][0]=='jne','request owner check')
    foreign=g.next[g.next[owner]]
    need(g.rows[foreign][:2]==('test','sil,0x1') and
         g.next[g.next[foreign]]==g.edges[g.next[owner]][0],'foreign request')
    stable=g.prev[g.prev[launch]]
    sites.update(sequence(g,g.prev[g.prev[stable]],'stable','mov eax,DWORD PTR [r14]',
                          'and eax,0x7','cmp eax,ecx'))
    g.dominate(split,launch,owner,stable)
    sites.update(owner=owner,owned=g.next[owner],foreign=foreign,
                 reject_foreign=g.guard(foreign,'je',launch),
                 stable_ok=g.guard(stable,'je',launch))
    return sites


def native_rounds(g, handshake, launch, gdrst):
    # This lowering uses a boolean induction variable in callee-saved r15.
    # Both iterations use one store site. Only state 0 can take the back
    # edge, and it must first set 1. State 1 exits towards stabilization.
    end=one((p for p in g.find('test','r15,r15') if g.path(gdrst,p,local=True)),
            'last round test')
    back=g.guard(end,'je',launch)
    need(g.rows[back][0]=='jne','round exit')
    again=g.next[back]
    jump=g.next[again]
    need(g.rows[again][:2]==('mov','r15d,0x1') and g.rows[jump][0]=='jmp',
         'second round must set one')
    loop,=g.edges[jump]
    first=g.step(handshake,loop)
    init=one(g.find('xor','ecx,ecx',first),'initial round zero')
    copy=one(g.find('mov','r15,rcx',first),'initial round transfer')
    need(g.next[copy]==loop and not any(g.rows[p][1].split(',')[0] in ('ecx','rcx')
         for p in g.step(init,copy)[1:]),'round zero overwritten')
    g.dominate(handshake,launch,init,copy,loop)
    g.dominate(gdrst,launch,end,back,again,jump,loop)
    need(not g.path(back,init),'zero initialized on back edge')
    split=one((p for p in g.find('test','r15,r15') if g.path(loop,p) and g.path(p,launch) and p!=end),
              'first round vs second round')
    g.dominate(loop,launch,split)
    need(g.rows[g.next[split]][0]=='je' and
         all(g.path(dst,launch) for dst in g.edges[g.next[split]]),'round split')
    # The state must not be redefined on either path inside the loop.
    for pc,(op,args,_) in g.rows.items():
        if pc!=again and op not in ('cmp','test') and args.split(',')[0] in ('r15','r15d','r15w','r15b'):
            need(not (g.path(loop,pc) and g.path(pc,back)), 'round index overwritten')
    sites=native_round_guards(g,loop,split,launch)
    sites.update(round_zero=init,round_copy=copy,round_split=split,
                 split_branch=g.next[split],round_test=end,exit=back,
                 next_round=again,repeat=jump)
    return end,back,sites


def fixture_rounds(g, handshake, launch, gdrst):
    result_sites={}
    rounds=one((p for p in g.find('cmp',r'\w+,0x2') if g.path(gdrst,p,local=True)
                and g.path(p,launch)), 'two pre-MTL rounds')
    back=g.next[rounds]
    need(g.rows[back][0]=='jne' and g.path(g.edges[back][0],launch)
         and not g.path(g.next[back],launch), 'GDRST loop direction')
    count=g.rows[rounds][1].split(',')[0]
    body=g.step(gdrst,rounds)
    plus=one(g.find('lea',count+r',\[r\w+\+0x1\]',body),'increment')
    src=g.rows[plus][1].split('[')[1].split('+')[0]
    low=('e'+src[1:]) if len(src)==3 and src[1].isalpha() else src+'d'
    again=one(g.find('mov',low+',0x1',body),'next round')
    loop=g.edges[back][0]
    first=g.step(handshake,loop)
    init=one(g.find('xor',r'(\w+),\1',first),'initial round zero')
    reg=g.rows[init][1].split(',')[0]
    if reg!=low:
        need(re.fullmatch(r'e[abcd]x|e[sd]i|r\d+d',reg),'round source')
        wide='r'+reg[1:] if reg.startswith('e') else reg[:-1]
        copy=one(g.find('mov',src+','+wide,first),'initial round transfer')
        g.dominate(handshake,loop,copy)
        need(g.path(init,copy,local=True),'disconnected zero transfer')
        result_sites['round_copy']=copy
    g.dominate(handshake,launch,init,loop)
    g.dominate(gdrst,back,plus,again,rounds)
    need(not g.path(back,init),'zero initialized on back edge')
    result_sites['round_zero']=init
    result_sites.update(rounds=rounds,increment=plus,next_round=again,repeat=back)
    return rounds,back,result_sites


def reset(g):
    # The branch which cancels our expired REQUEST has a second release
    # instruction. It must not be a route to a domain write or to success.
    def store(value):
        return g.find('mov',r'DWORD PTR \[r(?:[a-z0-9]+)(?:\+0x0)?\],'+hex(value))
    def pollsite(register, mask, expect, deadline):
        found=[]
        for pc in g.find('call',r'.*::resetCopy\(.*\)::\{lambda\(unsigned int, unsigned int, unsigned int, unsigned int\).*'):
            prior=nearby(g,pc,13)
            params=[g.find('mov','esi,'+hex(register),prior),
                    g.find('or' if mask==0xffffffff else 'mov','edx,'+hex(mask),prior),
                    g.find('mov' if expect else 'xor','ecx,'+(hex(expect) if expect else 'ecx'),prior),
                    g.find('mov','r8d,'+hex(deadline),prior)]
            if all(len(x)==1 for x in params):
                args=[p for p, in params]
                if all(g.path(p,pc,local=True) for p in args):
                    found.append((pc,*args))
        return found
    prefetch=one(store(0x4000400),'disable prefetch')
    req=one(store(0x10001),'request')
    launch=one(store(4),'BCS0-only reset')
    stop=one(store(0x1000100),'reassert STOP')
    releases=store(0x10000)
    need(len(releases)==2,'complete and cancellation releases')
    clear=one((p for p in releases if g.path(launch,p)), 'clear REQUEST')
    cancel=one((p for p in releases if not g.path(launch,p)), 'cancel REQUEST')
    need(not g.path(cancel,launch) and not g.path(cancel,stop),'unsafe retry after timeout')
    ctl=g.rows[req][1].split(',')[0]
    for pc in releases:
        need(g.rows[pc][1].split(',')[0]==ctl,'different RESET_CTL operand')
    need(g.path(prefetch,req) and g.path(req,launch), 'prefetch, request, reset order')
    result_sites=dict(prefetch=prefetch,request=req,bcs0=launch,clear=clear,cancel=cancel,stop=stop)
    native=b'KERNEL_BASE\0' in g.m.raw
    if native:
        result_sites.update(native_reset_addresses(g,req,launch))
    else:
        result_sites.update(request_address=offset(g,0xd0),domain_address=offset(g,0x41c))
    ready=pollsite(0x220d0,6,2,700)
    domain=pollsite(0x941c,0xffffffff,0,2000)
    release=pollsite(0x220d0,5,0,700)
    stopped=pollsite(0x2209c,0x300,0x300,1000)
    need(len(ready)==1 and len(release)==2 and len(domain)==len(stopped)==1,
         ('READY, clear, GDRST and STOP polls',ready,release,domain,stopped))
    for label,series in (('ready',ready),('clear',release),('gdrst',domain),('stopped',stopped)):
        for i,sites in enumerate(series):
            for name,site in zip(('call','register','mask','expect','deadline'),sites):
                result_sites[label+str(i)+'_'+name]=site
    need(not g.path(g.first,launch,[t[0] for t in ready]), 'missing READY poll')
    for i,site in enumerate(ready):
        test,guard=result(g,site[0],launch)
        result_sites['ready_test'+str(i)]=test
        result_sites['ready_ok'+str(i)]=guard
    need(any(g.path(req,t[0],local=True) for t in ready),'missing REQUEST poll')
    ctlpoll=one((t[0] for t in release if g.path(clear,t[0],local=True)), 'release poll')
    aborted=one((t[0] for t in release if g.path(cancel,t[0],local=True)), 'cancel poll')
    need(aborted!=ctlpoll and not g.path(aborted,stop), 'cancel continued')
    gdrst=domain[0][0]
    need(g.path(launch,gdrst,local=True) and g.path(gdrst,launch), 'repeated GDRST')
    # GT phase indexing gives the counter a separate register. Do not
    # confuse the flags from RESET_CTL with the initial round number.
    handshake=ready[0][0]
    tests=g.find('test','al,0x5')
    need(len(tests)==3,'pre-prefetch, post-prefetch and ownership guards')
    for i,test in enumerate(tests):
        read=g.prev[test]
        need(g.rows[read][:2]==('mov','eax,'+ctl),'wrong RESET_CTL source')
        branch=g.guard(test,'je',handshake)
        g.dominate(g.first,handshake,read,test,branch)
        result_sites.update({f'ctl_{i}_load':read, f'ctl_{i}_busy':test, f'ctl_{i}_ok':branch})
    g.dominate(g.first,prefetch,tests[0])
    g.dominate(prefetch,req,*tests[1:])
    check_rounds=native_rounds if native else fixture_rounds
    rounds,back,seen=check_rounds(g,handshake,launch,gdrst)
    result_sites.update(seen)
    test,passed=result(g,gdrst,rounds)
    need(not g.path(g.next[launch],launch,[gdrst]),'GDRST retry without poll')
    delay=one(g.find('cmp',r'r\w+,0x31'), '50us delay')
    loop=g.next[delay]
    need(g.rows[loop][0]=='jbe' and g.path(g.edges[loop][0],delay)
         and not g.path(g.next[loop],delay), 'stabilization loop')
    phase9=one(g.find('or',r'\w+,0x900000'),'phase 9')
    g.dominate(g.first,phase9,launch,gdrst,test,passed,rounds,back,delay,loop,ctlpoll,stopped[0][0])
    g.dominate(launch,clear,delay,loop)
    g.dominate(g.first,stop,ctlpoll)
    for name,poll,dst in [('release',ctlpoll,phase9),('stop',stopped[0][0],phase9)]:
        test,guard=result(g,poll,dst)
        result_sites[name+'_test']=test
        result_sites[name+'_ok']=guard
    cursor=one(g.find('cmp',r'\w+,0x7007'),'reset cursor')
    result_sites['reset_cursor']=cursor
    result_sites['cursor_ok']=g.guard(cursor,'je',phase9)
    idle=g.calls(P+'resetIdle')
    need(len(idle)==3,'reset state rechecks')
    for n,pc in enumerate(idle):
        g.dominate(g.first,phase9,pc)
        result_sites['idle'+str(n)]=pc
        result_sites['idle_ok'+str(n)]=g.checked(pc,phase9)
    result_sites.update(poll_ok=passed,delay=delay,delay_loop=loop,complete=phase9)
    return result_sites


def reset_poll(g):
    read=one(g.calls(P+'read'),'reset poll MMIO')
    peers=one(g.calls(P+'peersStopped'),'powered peers')
    ctl=one(g.find('cmp',r'\w+,0x220d0'),'RESET_CTL check')
    domain=one(g.find('cmp',r'\w+,0x941c'),'GDRST check')
    other=one(g.find('test',r'\w+,0xfffffffb'),'reject other domains')
    catastrophic=one(g.find('test',r'\w+,0x4'),'reject catastrophic')
    g.dominate(g.first,other,peers,read,ctl,domain)
    g.dominate(g.first,catastrophic,peers,read,ctl)
    need(g.rows[g.next[other]][0]=='je' and g.rows[g.next[catastrophic]][0]=='jne',
         'poll failure branch')
    return dict(peers=peers,read=read,ctl=ctl,domain=domain,other=other,
                reject_other=g.next[other],catastrophic=catastrophic,reject_catastrophic=g.next[catastrophic])


def subroutine(m, parent, signature, count):
    calls=[(p,name) for p,name,_,tail,_ in m.funcs[m.function(parent)]['calls']
           if name.startswith(parent+'(') and signature in name and not tail]
    names={f for _,f in calls if sum(n==f for _,n in calls)==count}
    need(len(names)==1,(parent,signature,count,sorted(names)))
    target,=names
    for p,n in calls:
        if n==target:
            m.data(p,1,5)
            print('ELF_SUBROUTINE',parent,hex(p),n)
    return target


def telemetry(elf,cli,commit):
    need(commit and re.fullmatch('[a-f0-9]{40}',commit), 'required commit')
    sha=commit.encode('ascii')
    origin=b'%sn150_origin tl=14 build='+sha+b' sample=%u park=%02x%x%x%04x%08x%04x gt=%u%02u%08x end\n\0'
    trace=b'candidate_telemetry=14 build='+sha+b' sid=%s\n\0'
    need(set(re.findall(rb'n150_origin tl=14 build=([^ ]+)',elf.raw))=={sha}, 'kernel SHA')
    need(set(re.findall(rb'candidate_telemetry=14 build=([^ ]+)',cli))=={sha}
         and trace in cli, 'reporter SHA')
    g=Flow(elf,'(anonymous namespace)::emitFinal')
    def key(addr):
        try:
            return elf.data(addr,len(origin))==origin
        except ValueError:
            return False
    ref=one((p for p,(op,args,addr) in g.rows.items() if op=='lea' and addr and
             args.startswith('rdi,') and key(addr)), 'origin SHA in emitFinal')
    emit=one((p for p in g.find('call',r'.*<dprintf(?:\(.*\))?(?:@[^>]*)?>')
              if g.path(ref,p,local=True)),'origin emission')
    g.dominate(g.first,emit,ref)
    return ref,emit


def main(args):
    lib = runpy.run_path(str(args.readers/'linkage.py'))
    platform = lib['Module'](args.extracted/'n150_platform_46d4_contract')
    client_elf = lib['Module'](args.extracted/'n150_offscreen_review')
    for name, elf in (('platform', platform), ('client', client_elf)):
        print(name, 'SHA256', hashlib.sha256(elf.raw).hexdigest())
        kernel = b'KERNEL_BASE\0' in elf.raw
        need(kernel != args.fixture, 'native vs fixture mode')
    commit='0123456789abcdef0123456789abcdef01234567' if args.fixture else args.commit
    need(not (args.fixture and args.commit), 'fixture cannot attest a native commit')
    cli=(args.extracted/'n150-candidate-report').read_bytes()
    pcs=telemetry(client_elf,cli,commit)
    print('TELEMETRY',commit,*map(hex,pcs),'REPORT_SHA256',hashlib.sha256(cli).hexdigest())
    changed=bytes([ord('1') if commit[0]=='0' else ord('0')])+commit[1:].encode()
    for source,report in ((changed.decode(),cli),(commit,cli.replace(commit.encode(),changed))):
        try:
            telemetry(client_elf,report,source)
        except ValueError as exc:
            print('REJECT mismatched telemetry',exc)
        else:
            raise ValueError('accepted mismatched telemetry')
    ready_fn=subroutine(platform,P+'adopt','::{lambda()',2)
    poll_fn=subroutine(platform,P+'resetCopy','::{lambda(unsigned int, unsigned int, unsigned int, unsigned int)',5)
    binding_fn=subroutine(client_elf,G+'checkBinding','::{lambda()',2)
    checks = [(platform,P+'resetCopy',reset),(platform,poll_fn,reset_poll),(platform,ready_fn,ready_check),
              (client_elf,binding_fn,complete),(platform, P+'saveOriginal', capture), (platform, P+'adopt', stopped),
              (client_elf, G+'bindEngine', client), (client_elf, B+'bind', transfer),
              (client_elf, B+'restore', transfer), (client_elf, G+'bcsWrite', mmio),
              (client_elf, G+'checkBinding', binding), (client_elf, O, events)]
    rejected = 0
    for elf, fn, check in checks:
        g = Flow(elf, fn)
        if args.inspect:
            for pc, (op, operands, _) in g.rows.items():
                print(fn, hex(pc), op, operands)
        sites = check(g)
        for label, pc in sites.items():
            elf.data(pc, 1, 5)
            orig = g.rows[pc]
            op, operands, ref = orig
            print('SITE', fn, label, hex(pc), op, operands)
            if op in INVERSE:
                mutated = (INVERSE[op], operands, ref)
            elif label=='bcs0':
                mutated=(op,operands.replace(',0x4',',0x1'),ref)
            elif label=='rounds':
                mutated=(op,operands.replace(',0x2',',0x1'),ref)
            elif label=='delay':
                mutated=(op,operands.replace(',0x31',',0x30'),ref)
            elif label=='hwstam' and '0x199' in operands:
                mutated=(op,operands.replace(',0x199',',0x99'),ref)
            elif label == 'seed':
                mutated = (op, operands.replace('0xffff0000', '0xffff0b0b'), ref)
            elif label == 'raw' and '0x7007' in operands:
                mutated = (op, operands.replace('0x7007', '0x707'), ref)
            else:
                mutated = ('nop', '', None)
            need(mutated != orig, 'ineffective mutation')
            try:
                g.rows[pc] = mutated
                try:
                    check(Flow(elf, fn))
                except ValueError:
                    rejected += 1
                    print('REJECT', label, hex(pc), *mutated[:2])
                else:
                    raise ValueError(('accepted decoded mutation', label, hex(pc)))
            finally:
                g.rows[pc] = orig
    print('TL14_CSB_STATIC=PASS', 'HOST_FIXTURE' if args.fixture else 'NATIVE_ELF',
          'mutations='+str(rejected), 'NO_TARGET_EXECUTION NO_HARDWARE')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('readers', type=Path)
    parser.add_argument('extracted', type=Path)
    parser.add_argument('--commit')
    parser.add_argument('--fixture', action='store_true')
    parser.add_argument('--inspect', action='store_true')
    main(parser.parse_args())
