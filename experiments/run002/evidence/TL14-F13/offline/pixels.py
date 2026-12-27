#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Paired data, completion and release sites in the Haiku BCS0 candidate.
This is a compiler-specific static check. No instruction is executed.
"""
from pathlib import Path
import hashlib, re, runpy, sys

csb=runpy.run_path(str(Path(__file__).with_name('csb14.py')))
Flow, one, need=(csb[k] for k in ('Flow','one','need'))
J='n150_copy::CopyJob::'
CHECK='n150_copy::checkPinnedCopy'


class Sites(Flow):
    def __init__(self, module, name):
        super().__init__(module, name)
        self.sites=set()

    def exact(self, asm, path=None):
        op, operand=asm.split(' ',1)
        pc=one(self.find(op,re.escape(operand),path),asm)
        self.sites.add(pc)
        return pc

    def run(self, start, *ops):
        pc=start
        for item in ops:
            need(pc in self.rows and ' '.join(self.rows[pc][:2])==item,
                 (self.fn,pc,item,self.rows.get(pc)))
            self.sites.add(pc)
            last,pc=pc,self.next.get(pc)
        return last

    def branch(self, test, op):
        pc=self.next[test]
        need(self.rows[pc][0]==op and len(self.edges[pc])==2,(hex(pc),op))
        self.sites.add(pc)
        return self.edges[pc]

    def once(self, target):
        pc=one(self.calls(target),target)
        self.sites.add(pc)
        return pc


def paired(g):
    # Source and destination at 0x8000 and 0xa000. RSI is i-32. The
    # comparisons are unsigned, so the first 32 bytes are also protected.
    pair=g.exact('movzx ecx,BYTE PTR [rsi+0x195]')
    mode=g.exact('test cl,cl')
    other,body=g.branch(mode,'je')
    first=g.exact('movzx ecx,BYTE PTR [rdi+rsi*1+0x8020]')
    g.dominate(g.first,first,pair,mode,body)
    need(not g.path(other,first),'paired selector')
    g.run(body,'mov QWORD PTR [rbp-0x58],rax','mov r11d,0x9e3779b9',
          'xor r15d,r15d','xor r14d,r14d','mov rsi,0xffffffffffffffe0',
          'mov r12d,0x1040','xor ebx,ebx')
    for asm in ('cmp esi,DWORD PTR [rdx+0x4]','cmp r8d,DWORD PTR [rdx+0x8]',
                'cmp DWORD PTR [rdx+0xc],esi','cmp BYTE PTR [rdx+0x11],0x0'):
        check=g.exact(asm)
        g.sites.add(g.guard(check,'jne' if 'BYTE' in asm else 'je',first))
        g.dominate(g.first,first,check)
    copy=g.run(first,'movzx ecx,BYTE PTR [rdi+rsi*1+0x8020]','lea r10,[rsi+0x20]',
               'cmp rsi,0x7bf')
    copied,guard=g.branch(copy,'jbe')
    g.run(copied,'lea edx,[r11+0x3910c8e0]','xor edx,r8d')
    src=g.exact('cmp al,cl',g.step(copied,g.exact('mov edx,0x5')))
    dst,changed=g.branch(src,'je')
    g.run(changed,'mov rax,QWORD PTR [rbp-0x58]','mov edx,0x5')
    guard_test=g.exact('cmp al,cl',g.step(guard,g.exact('lea rdx,[rsi-0x820]')))
    guard_error,offset=g.branch(guard_test,'jne')
    g.run(guard_error,'mov rax,QWORD PTR [rbp-0x58]','mov edx,0x4')
    fill=g.run(offset,'lea rdx,[rsi-0x820]','cmp rdx,0x7bf')
    solid,_=g.branch(fill,'jbe')
    value=g.run(solid,'mov rcx,r10','mov eax,r9d','and ecx,0x3','shl rcx,0x3',
                'shr eax,cl','mov ecx,eax')
    need(g.next[value]==dst,'separate copy and solid reference')
    g.run(dst,'cmp BYTE PTR [rdi+rsi*1+0xa020],cl')
    _,wrong=g.branch(dst,'je')
    # Result::WrongDestination (6) updates exactly one of the two fields.
    g.run(wrong,'test rbx,rbx','mov ecx,0x6','lea rdx,[rbx+0x1]','cmovne r10,r12',
          'cmp rsi,0x7bf','cmovbe r14d,ecx','cmova r15d,ecx')
    guard_dst=g.exact('cmp cl,BYTE PTR [rdi+rsi*1+0xa020]')
    inc,corrupt=g.branch(guard_dst,'je')
    g.run(corrupt,'xor esi,esi','mov QWORD PTR [rbp-0x40],r10','mov rax,QWORD PTR [rbp-0x58]',
          'mov DWORD PTR [rbp-0x50],0x4','mov QWORD PTR [rbp-0x48],rsi',
          'mov DWORD PTR [rbp-0x38],0x4')
    limit=g.run(inc,'add rsi,0x1','cmp rsi,0x1020')
    done,_=g.branch(limit,'je')
    g.run(done,'mov DWORD PTR [rbp-0x50],r14d','mov rax,QWORD PTR [rbp-0x58]',
          'mov QWORD PTR [rbp-0x48],rbx','mov QWORD PTR [rbp-0x40],r12',
          'mov DWORD PTR [rbp-0x38],r15d')
    # Check padding and the separate scratch page even on payload mismatch.
    padding=g.exact('cmp BYTE PTR [rdi+rsi*1+0xa000],cl')
    padfail,_=g.branch(padding,'jne')
    g.run(padfail,'mov DWORD PTR [rax],0x4','mov QWORD PTR [rax+0x8],0x0',
          'mov QWORD PTR [rax+0x10],rsi','mov DWORD PTR [rax+0x18],0x4')
    g.exact('cmp BYTE PTR [rdi+rsi*1+0x8000],bl')
    scratch=g.exact('lea rdx,[rdi+0x7000]')
    g.run(scratch,'lea rdx,[rdi+0x7000]','add rdi,0x8000')
    g.dominate(done,scratch,g.exact('cmp rsi,0x2000'))
    test=g.exact('cmp BYTE PTR [rdx],0x0')
    _,scratchfail=g.branch(test,'je')
    g.run(scratchfail,'mov DWORD PTR [rax],0x4','mov QWORD PTR [rax+0x8],0x0',
          'mov QWORD PTR [rax+0x10],0x2000','mov DWORD PTR [rax+0x18],0x4')


def wrapper(g):
    test=g.exact('cmp BYTE PTR [rsi+0xc0],0x0')
    g.sites.add(g.guard(test,'je',g.once(CHECK)))
    g.guard(test,'jne',g.once('n150_copy::checkPinnedBlt'))


def poll(g):
    helper=[p for p,t,*_ in g.m.funcs[g.fn]['calls'] if t.startswith(J+'poll(')
            and 'lambda()#2' in t and g.rows[p][0]=='call']
    csb=g.calls('n150_copy::BcsCsb::observe')
    need(len(helper)==2 and len(csb)==4,'observation multiplicity')
    g.sites.update(helper+csb)
    first,second=sorted(helper)
    c1,c2,c3,c4=sorted(csb)
    freeze=g.once(CHECK)
    cleanup=g.once(J+'cleanup')
    park=g.exact('mov rax,QWORD PTR [r14+0xa8]')
    ordered=[c1,first,c2,second,c3,park,freeze,c4]
    g.dominate(g.first,c4,*ordered[:-2])
    need(all(g.path(s,t) for s,t in zip(ordered,ordered[1:])), 'observation order')
    switch=g.run(g.next[c1],'cmp eax,0x2')
    refuse,accepted=g.branch(switch,'je')
    need(not g.path(refuse,first),'unsafe first CSB')
    g.run(accepted,'cmp eax,0x1')
    g.sites.add(g.guard(accepted,'je',first))
    for op,polarity in (('cmp esi,ecx','je'),('cmp eax,DWORD PTR [r14+0xd4]','je'),
                        ('cmp edx,eax','je')):
        compare=g.exact(op,g.step(c1,first))
        g.dominate(g.first,first,compare)
        g.sites.add(g.guard(compare,polarity,first))
    g.run(g.prev[compare],'not eax')
    for pc in (c2,c3,c4):
        test=g.run(g.next[pc],'sub eax,0x1')
        g.sites.add(g.guard(test,'je',cleanup))
    # Sequence and nonce after noteRetirement and again after parkRetired.
    for start,end in ((second,c3),(freeze,c4)):
        path=g.step(start,end)
        checks=g.find('cmp','.*',path)
        need(len(checks)==7,'pair, mismatches, first mismatch, completion')
        for pc in checks:
            g.sites.update((pc,g.guard(pc,'je',cleanup)))
        expected=(['DWORD PTR [rbp-0x70],eax','DWORD PTR [rbp-0x58],eax',
                   'QWORD PTR [rbp-0x68],rax','QWORD PTR [rbp-0x60],rax'] if start==second else
                  ['eax,DWORD PTR [rbp-0x50]','eax,DWORD PTR [rbp-0x38]',
                   'rax,QWORD PTR [rbp-0x48]','rax,QWORD PTR [rbp-0x40]'])
        need([g.rows[pc][1] for pc in checks[:4]]==expected,'separate copy and fill checks')
        need([g.rows[pc][1] for pc in checks[-3:]]==[
            'eax,DWORD PTR [rbp-0xac]','eax,DWORD PTR [rbp-0xa8]','eax,DWORD PTR [rbp-0xa4]'],
            'receipt layout')
        for i,op in enumerate(('mov eax,DWORD PTR [rax+0x100]','mov eax,DWORD PTR [r12]',
                               'mov eax,DWORD PTR [r12+0x4]')):
            g.run(g.prev[checks[i+4]],op)
    # Loss of the parked proof is sticky and must preclude cleanup.
    sticky=g.exact('mov BYTE PTR [r14+0xc2],0x1')
    need(g.path(park,sticky) and not g.path(sticky,cleanup),'park failure releases')
    # The generic API also has a null-callback path. Check each non-null
    # edge, its result and the veto, without inferring the runtime target.
    for slot,dst in ((0xa0,second),(0xb0,park),(0xa8,freeze)):
        ptr=g.exact('mov rax,QWORD PTR [r14+'+hex(slot)+']')
        test=g.next[ptr]
        if slot==0xa8:
            test=g.next[g.run(test,'mov BYTE PTR [r14+0xbb],0x1')]
        g.run(test,'test rax,rax')
        skipped,invoke=g.branch(test,'je')
        arg=('mov QWORD PTR [rbp-0x100],rdx' if slot==0xb0 else
             'mov rsi,QWORD PTR [r14+0x108]')
        site=g.run(invoke,arg,'mov rdi,QWORD PTR [r14]','call rax')
        g.dominate(invoke,dst,site)
        need(not g.path(skipped,site),'null callback')
        result=g.next[site]
        if slot==0xb0:
            result=g.next[g.run(result,'mov rdx,QWORD PTR [rbp-0x100]')]
        g.run(result,'test al,al')
        refusal,_=g.branch(result,'je')
        need(not g.path(refusal,cleanup) and g.path(skipped,cleanup),'callback result')
        if slot==0xa8:
            need(g.path(refusal,sticky) and not g.path(skipped,freeze),
                 'park veto or skip path')
    late=g.exact('movzx eax,BYTE PTR [r14+0x3d5]')
    saved=g.exact('mov BYTE PTR [rbp-0xf1],al')
    g.dominate(g.first,cleanup,late,saved,c3)
    status=g.run(g.next[cleanup],'test eax,eax')
    pending,copy=g.branch(status,'jne')
    g.run(pending,'mov eax,0xb')
    g.run(copy,'cmp DWORD PTR [r15],0x0')
    bad,paired=g.branch(copy,'jne')
    g.run(bad,'mov eax,0x9')
    g.run(paired,'cmp BYTE PTR [rbp-0xf1],0x0')
    single,fill=g.branch(paired,'je')
    g.run(single,'mov eax,0x8')
    g.run(fill,'cmp DWORD PTR [r15+0x18],0x1','sbb eax,eax','add eax,0x9')


def release(g):
    retired=g.once('n150_copy::releaseRetiredCopy')
    fresh=g.once('n150_copy::releaseUnpublishedCopy')
    lost=g.exact('cmp BYTE PTR [rdi+0xc2],0x0')
    bad,normal=g.branch(g.next[lost],'jne')
    g.run(g.next[lost],'mov eax,0xa')
    need(not g.path(bad,retired) and not g.path(bad,fresh),'lost release')
    ggtt=g.exact('call QWORD PTR [rbx+0x80]')
    ok=g.run(g.next[ggtt],'test al,al')
    failed,success=g.branch(ok,'je')
    for target in (fresh,retired):
        need(g.path(normal,target) and g.path(success,target) and not g.path(failed,target),
             'GGTT veto')
    latch=g.exact('mov BYTE PTR [rbx+0xc2],0x1')
    safe=g.run(failed,'cmp BYTE PTR [rbx+0xbb],0x0')
    g.sites.add(g.guard(safe,'jne',latch))
    managed=g.run(g.next[g.next[safe]],'cmp QWORD PTR [rbx+0xa8],0x0')
    g.sites.add(g.guard(managed,'jne',latch))
    need(g.path(latch,g.exact('mov eax,0xb')), 'managed release failure not held')
    # The callback can clobber memory, hence GCC reloads fEverPublished
    # after releasing GGTT. Check both decision sites. A bare CFG cannot
    # infer equality of the two loads across an indirect callback.
    published=g.exact('cmp BYTE PTR [rdi+0xba],0x0')
    before,after=g.branch(published,'je')
    safe=g.run(after,'cmp BYTE PTR [rdi+0xbb],0x0')
    g.sites.add(g.guard(safe,'jne',retired))
    mark=g.run(success,'cmp BYTE PTR [rbx+0xba],0x0','mov BYTE PTR [rbx+0xb9],0x0')
    again,past=g.branch(mark,'je')
    need(g.path(again,fresh) and not g.path(again,retired) and
         g.path(past,retired) and not g.path(past,fresh), 'published reload')
    for origin in (before,g.next[g.next[safe]]):
        test=g.run(origin,'cmp BYTE PTR [rdi+0xb9],0x0')
        g.sites.add(g.guard(test,'jne',ggtt))
        need(not g.path(origin,retired,[test]) and not g.path(origin,fresh,[test]),
             'missing reservation test')


def main(readers,folder):
    m=runpy.run_path(str(readers/'linkage.py'))['Module'](folder/'n150_offscreen_review')
    need(b'KERNEL_BASE\0' in m.raw,'Haiku ELF required')
    print('SHA256',hashlib.sha256(m.raw).hexdigest())
    helper,=[n for n in m.code if n.startswith(J+'poll(') and 'lambda()#2' in n]
    total=0
    for name,check in ((CHECK,paired),(helper,wrapper),(J+'poll',poll),(J+'cleanup',release)):
        g=Sites(m,name)
        check(g)
        for pc in sorted(g.sites):
            saved=g.rows[pc]
            try:
                g.rows[pc]=('nop','',None)
                try:
                    check(Sites(m,name))
                except ValueError:
                    continue
                raise ValueError(('accepted removal',hex(pc),saved))
            finally:
                g.rows[pc]=saved
        total+=len(g.sites)
        print(name,len(g.sites),'rejected removals',*map(hex,sorted(g.sites)))
    print('TL14_PAIR_STATIC=PASS mutations='+str(total),'STATIC_SITES_ONLY NO_TARGET_EXECUTION')

if __name__=='__main__':
    main(*map(Path,sys.argv[1:]))
