#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Disassembly checks specific to the TL14 GT changes. Never load a target DSO."""
import argparse, hashlib, re, runpy
from pathlib import Path

csb = runpy.run_path(str(Path(__file__).with_name('csb14.py')))
Flow, one, need = (csb[x] for x in ('Flow', 'one', 'need'))
G, P = csb['G'], csb['P']
F = 'n150_copy::NativeForcewake::'
S = 'n150_copy::NativeCopySession::'


def unique(g, op, args):
    return one(g.find(op, args), (g.fn, op, args))


def call(g, name):
    return one(g.calls(name), name)


def merged_word(g, src, offset):
    """Haiku GCC uses CMOV for phase selection and SBB for fault kind.
    Match register flow across the shared raw store and all three exits.
    A layout change must be reviewed, not matched by a loose offset scan.
    """
    sites = []

    def block(pc, lines):
        for text in lines.splitlines():
            if not text.strip():
                continue
            ins = text.strip().split(' ', 1)
            need(pc in g.rows and g.rows[pc][0] == ins[0] and
                 (len(ins) == 1 or g.rows[pc][1] == ins[1]),
                 ('GT sequence', hex(pc), g.rows.get(pc), text))
            sites.append(pc)
            pc = g.next[pc]
        return pc

    if offset == '0x218':
        # The return value of read(0xcec4) is in EAX.
        start = g.next[src]
        prefix = """
            mov edx,DWORD PTR [r8+0x210]
            cmp edx,0x1
            ja
            mov esi,0x1
            test edx,edx
            mov DWORD PTR [r8+0x218],eax
            cmove r9d,esi
            mov DWORD PTR [r8+0x214],r9d
            cmp eax,0xffffffff
            je
            test al,0x1
            je"""
        fault = """
            cmp edx,0x1
            sbb eax,eax
            add eax,0x3
            mov DWORD PTR [r8+0x210],eax"""
        unknown = 'mov DWORD PTR [r8+0x210],0x4'
        clean = """
            mov ecx,r9d
            mov rdi,r8
            mov DWORD PTR [r8+0x210],0x1
            shl esi,cl
            or DWORD PTR [r8+0x21c],esi"""
    elif offset == '0x78':
        # The caller checks the sticky kind before sampling. The code at
        # the fault exit is shared by the unreadable and VALID paths.
        start = g.prev[src]
        prefix = """
            mov r10d,0x1
            mov r9d,DWORD PTR [rcx+0xec4]
            test r8d,r8d
            mov ecx,r10d
            cmovne ecx,esi
            mov DWORD PTR [rdi+0x78],r9d
            mov DWORD PTR [rdi+0x74],ecx
            cmp r9d,0xffffffff
            je
            and r9d,0x1
            je"""
        fault = """
            cmp r8d,0x1
            mov ecx,0x2
            sbb ecx,0xffffffff
            mov DWORD PTR [rdi+0x70],ecx"""
        unknown = 'mov ecx,0x4\njmp'
        clean = """
            shl r10d,cl
            or DWORD PTR [rdi+0x7c],r10d
            mov DWORD PTR [rdi+0x70],0x1"""
    else:
        need(offset == '0x8', 'unexpected GT register layout')
        # ECX holds the confirmed ACK (one), ESI holds Close (18).
        start = g.prev[src]
        prefix = """
            mov eax,DWORD PTR [r15]
            mov edx,DWORD PTR [r14+0xec4]
            cmp eax,0x1
            ja
            test eax,eax
            mov esi,0x12
            mov DWORD PTR [r15+0x8],edx
            cmovne ecx,esi
            mov DWORD PTR [r15+0x4],ecx
            cmp edx,0xffffffff
            je
            and dl,0x1
            je"""
        fault = """
            cmp eax,0x1
            sbb eax,eax
            add eax,0x3
            mov DWORD PTR [r15],eax"""
        unknown = 'mov DWORD PTR [r15],0x4'
        clean = """
            mov eax,0x1
            mov DWORD PTR [r15],0x1
            shl eax,cl
            or DWORD PTR [r15+0xc],eax"""

    valid_exit = block(start, prefix)
    minus, unreadable, valid, good = sites[-4:]
    raw = unique(g, 'mov', rf'DWORD PTR \[\w+\+{offset}\],\w+')
    g.dominate(g.first, raw, src, start)
    if offset != '0x78':
        sticky = one([s for s in sites if g.rows[s][0]=='ja'], 'sticky latch')
        g.guard(g.prev[sticky], 'jbe', raw)
    block(valid_exit, fault)
    store = sites[-1]
    block(g.edges[unreadable][0], unknown)
    if offset == '0x78':
        need(g.edges[sites[-1]] == [store], 'shared fault write')
    block(g.edges[good][0], clean)
    seen = unique(g, 'or', rf'DWORD PTR \[\w+\+{hex(int(offset,16)+4)}\],\w+')
    g.dominate(g.first, seen, raw, minus, valid)
    g.guard(minus, 'jne', seen)
    g.guard(valid, 'je', seen)
    return [s for s in sites if s != src]


def check_word(g, src, offset):
    # Each entry/new path must preserve the raw value, test all ones
    # and inspect bit zero. Never accept all ones as an inherited fault.
    saves = g.find('mov', rf'DWORD PTR \[\w+\+{offset}\],\w+')
    if b'KERNEL_BASE\0' in g.m.raw:
        need(len(saves) == 1, ('shared raw store', saves))
        return merged_word(g, src, offset)
    need(len(saves) == 2, ('raw paths', saves))
    seen = unique(g,'or',rf'DWORD PTR \[\w+\+{hex(int(offset,16)+4)}\],\w+')
    picked = []
    for pc in saves:
        g.dominate(g.first, pc, src)
        reg = g.rows[pc][1].split(',')[1]
        minus = g.next[pc]
        need(g.rows[minus][:2] == ('cmp', reg+',0xffffffff'), 'all ones')
        branch = g.next[minus]
        need(g.rows[branch][0] == 'je', 'unreadable polarity')
        valid = g.next[branch]
        while g.rows[valid][0] == 'mov':
            valid = g.next[valid]
        op, args, _ = g.rows[valid]
        low = {'eax':'al','edx':'dl','ecx':'cl','esi':'sil','edi':'dil'}.get(reg, reg[:-1]+'b')
        need(op in ('and','test') and args in (reg+',0x1',low+',0x1'), 'VALID')
        g.guard(minus, 'jne', seen)
        g.guard(valid, 'je', seen)
        picked.extend((pc, minus, branch, valid, g.next[valid]))
    need(len({g.edges[picked[i]][0] for i in (2,7)}) == 1, 'different unknown targets')
    return picked+[seen]


def park(g):
    addr = unique(g,'mov','esi,0xcec4')
    rd = one((p for p in g.calls(P+'read') if g.path(addr,p,local=True)), 'park GT read')
    g.dominate(g.first, rd, addr)
    ack = unique(g,'mov','esi,0x130044')
    render = unique(g,'mov','esi,0xd84')
    g.dominate(g.first, addr, ack, render)
    return [ack,render,addr,rd] + check_word(g,rd,'0x218')


def sample(g):
    rd = unique(g,'mov',r'\w+,DWORD PTR \[\w+\+0xec4\]')
    prev = unique(g,'mov',r'\w+,DWORD PTR \[\w+\+0x70\]')
    cmp = g.next[prev]
    need(g.rows[cmp][:2] == ('cmp',g.rows[prev][1].split(',')[0]+',0x1'), 'sticky kind')
    guard = g.guard(cmp,'jbe',rd)
    g.dominate(g.first,rd,prev,guard)
    reason = unique(g,'mov',r'DWORD PTR \[\w+\+0x448\],0x21')
    need(g.path(rd,reason), 'gt_fault wire code')
    return [rd,prev,cmp,guard,reason] + check_word(g,rd,'0x78')


def power(g):
    rd = unique(g,'mov',r'\w+,DWORD PTR \[\w+\+0xec4\]')
    ack = unique(g,'mov','edx,0x130044')
    mask = unique(g,'and',r'\w+,0x8001')
    cmp = g.next[mask]
    need(g.rows[cmp][:2] == ('cmp',g.rows[mask][1].split(',')[0]+',0x1'), 'ACK == 1')
    guard = g.guard(cmp,'je',rd)
    final = unique(g,'mov',r'BYTE PTR \[\w+\+0x14\],0x1')
    g.dominate(g.first,rd,ack,mask,guard)
    g.dominate(g.first,final,rd)
    write = call(g,F+'writeRegister')
    need(g.path(final,write,local=True), 'missing release after terminal sample')
    return [ack,mask,cmp,guard,rd,final,write] + check_word(g,rd,'0x8')


def release(g):
    close,release,drop = [call(g,s) for s in (G+'closeDevice', F+'release', G+'dropGt')]
    g.dominate(g.first,drop,close,release)
    path = g.path(release,drop,local=True)
    test = one(g.find('test','eax,eax',path),'forcewake status')
    return [close,release,test,g.guard(test,'je',drop),drop]


def posted(g):
    checks = g.calls(G+'gtClean')
    need(len(checks)==2,'posting checks')
    first,second = sorted(checks, key=lambda x: not g.path(x,next(p for p in checks if p!=x)))
    live = one((p for p in g.calls(G+'live') if g.path(first,p,local=True)
                and g.path(p,second,local=True)), 'live between posting checks')
    g.dominate(g.first,second,first,live)
    return [first,g.checked(first,live),live,g.checked(live,second),second]


def verdict(g):
    # GCC selects 0x7fe06 for warm, adds 0x1f8 for Legacy.
    base = unique(g,'add',r'\w+,0x7fe06')
    extra = g.prev[base]
    need(g.rows[extra][:2] == ('and',g.rows[base][1].split(',')[0]+',0x1f8'), 'cold stages')
    pcs = [extra,base]
    checks = [('cmp','BYTE','0x0','je'),('cmp','DWORD','0x1','jne'),
              ('cmp','DWORD','0x12','jne'),('test','BYTE','0x1','jne')]
    cur = g.next[base]
    refs,failures=[],[]
    for op,size,value,branch in checks:
        code,args,rip = g.rows[cur]
        need(code==op and args.startswith(size+' PTR [rip') and args.endswith('],'+value),
             ('terminal field',g.rows[cur]))
        refs.append(rip)
        nxt = g.next[cur]
        need(g.rows[nxt][0]==branch,'terminal polarity')
        failures.append(g.edges[nxt][0])
        pcs.extend((cur,nxt))
        cur=g.next[nxt]
    op,args,rip=g.rows[cur]
    need(op=='mov' and rip and [x-refs[1] for x in refs+[rip]]==[20,0,4,8,12],
         'terminal GT struct offsets')
    mask,seen=g.rows[base][1].split(',')[0],args.split(',')[0]
    for code,operand in [('mov',args),('and',seen+','+mask),('cmp',mask+','+seen)]:
        need(g.rows[cur][:2]==(code,operand), 'phase coverage mask')
        pcs.append(cur)
        cur=g.next[cur]
    need(g.rows[cur][0]=='jne' and len(set(failures+[g.edges[cur][0]]))==1, 'terminal refusal')
    return pcs+[cur]


class VerdictWindow(Flow):
    # launch also has unrelated jump tables. Decode only the contiguous
    # compare sequence for the terminal check and its direct reject edges.
    def __init__(self,m,name):
        self.fn=m.function(name)
        self.rows=m.code[m.function(name)]
        self.pcs=list(self.rows)
        self.next=dict(zip(self.pcs,self.pcs[1:]))
        self.prev=dict(zip(self.pcs[1:],self.pcs))
        self.edges={p:[int(args.split()[0],16)] for p,(op,args,_) in self.rows.items()
                    if op in ('je','jne')}


def verify(m,name,check):
    graph=VerdictWindow if check is verdict else Flow
    g=graph(m,name)
    sites=check(g)
    need(len(set(sites))==len(sites),name)
    for pc in sites:
        saved=g.rows[pc]
        try:
            g.rows[pc]=('nop','',None)
            try:
                check(graph(m,name))
            except ValueError:
                continue
            raise ValueError(('accepted missing instruction',hex(pc),saved))
        finally:
            g.rows[pc]=saved
    print('GT',name, 'removed and rejected',len(sites), 'sites',*map(hex,sites))
    return len(sites)


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('readers',type=Path)
    parser.add_argument('folder',type=Path)
    parser.add_argument('--fixture',action='store_true')
    a=parser.parse_args()
    module=runpy.run_path(str(a.readers/'linkage.py'))['Module']
    p,m=(module(a.folder/filename) for filename in ('n150_platform_46d4_contract','n150_offscreen_review'))
    for elf in (p,m):
        need((b'KERNEL_BASE\0' in elf.raw)!=a.fixture,'native vs fixture mode')
        print('SHA256',hashlib.sha256(elf.raw).hexdigest())
    count=0
    for elf,name,test in ((p,P+'powerState',park),(m,G+'gtClean',sample),
                          (m,F+'step',power),(m,S+'stop',release),
                          (m,G+'reg',posted),(m,'(anonymous namespace)::launch',verdict)):
        count+=verify(elf,name,test)
    for name,n in [('sampleEngine',3),('firmwareIdle',1),('markRetired',2),('returnProof',1),
                   ('publicationIntact',1),('closeDevice',1),('releaseReady',1)]:
        calls=Flow(m,G+name).calls(G+'gtClean')
        need(len(calls)==n,(name,calls))
        print('GT_CALL',name,*map(hex,calls))
    print('GT14_STATIC=PASS','HOST_FIXTURE' if a.fixture else 'NATIVE_ELF',
          'mutations='+str(count),'NO_TARGET_EXECUTION NO_HARDWARE')

if __name__=='__main__':
    main()
