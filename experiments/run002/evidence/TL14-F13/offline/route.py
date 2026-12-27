#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL14 x86-64 ELF evidence. Analysis only, never load or run guest objects."""
import re, runpy, sys
from pathlib import Path

A = '(anonymous namespace)::'
P = 'n150_copy::NativeEnginePark::'
D = 'n150_copy::NativeTranslatedDma::'
G = 'n150_copy::NativeGpuMmio::'
PLATFORM = b'generic/n150_platform_46d4_contract/v8\0'
PROFILE = b'generic/n150_offscreen_review/candidate_46d4_profile/v7\0'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def one(items, name):
    hits = list(items)
    require(len(hits) == 1, (name,hits))
    return hits[0]


def reachable(rows, src, dst, omit=()):
    pcs = list(rows)
    nxt = dict(zip(pcs, pcs[1:]))
    pending, seen = [src], set(omit)
    while pending:
        p = pending.pop()
        if p in seen or p not in rows:
            continue
        if p == dst:
            return True
        seen.add(p)
        op, args, _ = rows[p]
        if op.startswith('j'):
            require(re.fullmatch('[a-f0-9]+', args.split()[0]), 'indirect jump')
            pending.append(int(args.split()[0],16))
        if p in nxt and op not in ('jmp', 'ret', 'retq', 'ud2', 'int3','hlt'):
            pending.append(nxt[p])
    return False


def mode(rows):
    # Pin a reachable store and posting read of the very same operand.
    pcs = list(rows)
    write = one((p for p,(op,args,_) in rows.items() if op=='mov' and
                 re.fullmatch(r'DWORD PTR \[[^]]+\],0x80008',args)), 'masked EXECLISTS_ENABLE')
    operand = rows[write][1].split(',')[0]
    i = pcs.index(write)
    read = pcs[i+1]
    require(rows[read][0]=='mov' and rows[read][1].endswith(','+operand), 'posting read')
    post = pcs[i+2:i+10]
    require(any(rows[p][0]=='cmp' and rows[p][1].endswith(',0xffffffff') for p in post)
            and any(rows[p][0]=='test' and rows[p][1].endswith(',0x8') for p in post)
            and sum(rows[p][0] in ('je','jne') for p in post)>=2, 'posting read checks')
    first = pcs[0]
    for reg in ('0x22234','0x2229c'):
        refs = {p for p,(_,args,_) in rows.items() if args.endswith(','+reg)}
        require(any(reachable(rows,read,p) for p in refs) and not reachable(rows,first,write,refs),
                reg+' pre/post read sites')
    require(reachable(rows,first,write), 'unreachable store')
    mask = one((p for p,(op,args,_) in rows.items() if op=='mov' and
                re.fullmatch(r'DWORD PTR \[([^]]+)\],0xffffffff',args)), 'BCS_HWSTAM mask')
    require(reachable(rows,mask,write), 'masked HWSP route')
    return mask,write,read


def custody(rows):
    call = one((p for p,(op,args,_) in rows.items() if op=='call' and args.endswith('+0x70]')),
               'screen opcode callback')
    arg = one((p for p,(op,args,_) in rows.items() if op=='mov' and args=='esi,0x6'),
              'N150_SCREEN_KEEP_PCI')
    require(reachable(rows,arg,call) and not reachable(rows,next(iter(rows)),call,[arg]),
            'KEEP_PCI argument guard')
    return arg,call


def screen(rows,flag):
    change = one((p for p,(op,args,ref) in rows.items() if op=='mov' and ref==flag
                  and args.startswith('BYTE PTR [') and args.endswith(',0x1')), 'resident PCI store')
    require(any(op=='cmp' and ref==flag and args.endswith(',0x0') for op,args,ref in rows.values()),
            'resident PCI check')
    return (change,)


def registration(rows, target):
    pcs = list(rows)
    lea = one((p for p,(op,_,rip) in rows.items() if op=='lea' and rip==target), 'requestLegacy LEA')
    reg = rows[lea][1].split(',')[0]
    for p in pcs[pcs.index(lea)+1:]:
        op,args,_ = rows[p]
        if op=='mov' and args=='QWORD PTR [rdi+0x80],'+reg:
            return lea,p
        require(op not in ('call','ret') and not op.startswith('j') and
                args.split(',')[0] not in ('rdi',reg), 'callback pointer no longer live')
    raise ValueError('missing requestLegacy callback publication')


def handoff(rows):
    pcs = list(rows)
    def slot(offset):
        return one((p for p,(op,args,_) in rows.items()
                    if op=='call' and args.endswith(f'+0x{offset:x}]')), 'handoff '+hex(offset))
    request, activate = slot(0xc8),slot(0x68)
    i = pcs.index(request)
    test, guard = pcs[i+1:i+3]
    require(rows[test][:2] == ('test','al,al') and rows[guard][0] in ('je','jne'), 'request guard')
    yes, no = pcs[i+3], int(rows[guard][1].split()[0],16)
    if rows[guard][0]=='jne':
        yes,no = no,yes
    require(reachable(rows,yes,activate) and not reachable(rows,no,activate), 'rejected request reaches park')
    require(any(rows[p][:2]==('mov','edx,0x1') for p in pcs[pcs.index(activate)-10:pcs.index(activate)]),
            'ParkPurpose::Activate')
    return request,guard,activate


def negatives(check, rows, pcs):
    for pc in pcs:
        copy = dict(rows)
        copy[pc] = ('nop','',None)
        try:
            check(copy)
        except ValueError:
            print('REJECT decoded mutation',check.__name__,hex(pc))
        else:
            raise ValueError(('accepted missing instruction',hex(pc)))


def resident(p,o):
    o.edge(A+'screen',A+'screenLocked')
    addr = o.address(A+'sPanel',48)+45
    closed = o.code[o.function(A+'screenLocked')]
    caller = p.code[p.function(A+'requestLegacy')]
    sites = screen(closed,addr)
    transfer = custody(caller)
    print('RESIDENT_PCI',*(hex(i) for i in (*transfer,*sites)))
    negatives(custody,caller,transfer)
    negatives(lambda rows:screen(rows,addr),closed,sites)


def retired(rows,outlined=False):
    # The RenkuOS build inlines stagedIntact and checkSq in markRetired.
    # Require the guards as well as both inner calls. Field offsets are
    # specific to the x86-64 TL14 NativeGpuMmio layout.
    pcs = list(rows)
    def exact(op,args):
        return one((p for p in pcs if rows[p][:2]==(op,args)),op+' '+args)
    def direct(name):
        return one((p for p in pcs if rows[p][0]=='call' and
                    ('<'+G+name+'(') in rows[p][1]),'retirement '+name)
    def after(pc,n=1):
        i=pcs.index(pc)+n
        require(0<=i<len(pcs),'retirement instruction missing')
        return pcs[i]
    def guard(pc,success,dst):
        j=after(pc)
        op,arg,_=rows[j]
        require(op in ('je','jne') and re.fullmatch('[a-f0-9]+',arg.split()[0]),'retirement branch')
        a,b=int(arg.split()[0],16),after(j)
        good,bad = (a,b) if op==success else (b,a)
        require(reachable(rows,good,dst) and not reachable(rows,bad,dst),
                'retirement guard polarity at '+hex(j))
        return j
    shadow,binding = [direct(k) for k in ('shadowIntact','checkBinding')]
    sq=direct('checkSq' if outlined else 'compareSq')
    entered = exact('cmp','BYTE PTR [rbx+0x3e9],0x0')
    retiring = exact('cmp','BYTE PTR [rbx+0x3eb],0x0')
    stage = after(shadow,-3)
    require(rows[stage][:2]==('mov','edx,0x1'),'PteState::Installed')
    cursor=one((p for p in pcs if rows[p][0]=='mov' and
                re.fullmatch(r'eax,DWORD PTR \[r\w+\+0x3a0\]',rows[p][1])), 'MMIO cursor')
    mask = exact('and','eax,0xffff')
    save = exact('mov','DWORD PTR [rbx+0x520],eax')
    idle=direct('firmwareIdle')
    finish = exact('mov','BYTE PTR [rbx+0x3ec],0x1')
    # The managed path must reach the CSB, SQ and submission checks.
    # The separate unmanaged case can skip them after the PTE test.
    sites=[entered,guard(entered,'jne',shadow),retiring,guard(retiring,'je',shadow),
           stage,shadow,idle,cursor,mask,save,binding,sq]
    checked=[shadow,idle,binding,sq]
    if not outlined:
        saved=exact('cmp','BYTE PTR [rbx+0x518],0x0')
        live=direct('live')
        sites.extend([saved,guard(saved,'jne',live),live])
        checked.append(live)
        require(not reachable(rows,binding,sq,[live]),'missing inlined live guard')
    for pc in checked:
        t=after(pc)
        require(rows[t][:2]==('test','al,al'),'retirement result ignored '+hex(pc))
        sites.extend([t,guard(t,'jne',finish)])
    for src,dst,guard_pc in ((pcs[0],finish,shadow),(shadow,sq,binding),(shadow,cursor,idle),
                             (cursor,save,mask),(mask,binding,save),(binding,finish,sq)):
        require(reachable(rows,src,dst) and not reachable(rows,src,dst,[guard_pc]),
                'retirement bypass '+hex(guard_pc))
    require(reachable(rows,pcs[0],finish) and reachable(rows,pcs[0],sq),'unreachable retirement')
    # With GT guards GCC places the managed CSB path *after* compareSq
    # in the file. Require every managed precondition before this call
    # and both result checks on the way from it to fObservedRetired.
    after_sq={after(sq),after(sq,2)}
    for pc in sites:
        require(reachable(rows,pcs[0],pc) and reachable(rows,pc,finish),'disconnected retirement site')
        require(not reachable(rows,sq,finish,[pc]) if pc in after_sq else not reachable(rows,pcs[0],sq,[pc]),
                'retirement guard bypass '+hex(pc))
    return tuple(sites+[finish])


def outlined_sq(rows):
    # Compilers that keep checkSq as its own function branch to compareSq.
    pcs=list(rows)
    def unique(op,args):
        return one((p for p in pcs if rows[p][0]==op and re.fullmatch(args,rows[p][1])),args)
    saved=unique('cmp',r'BYTE PTR \[r\w+\+0x518\],0x0')
    live=unique('call',r'.*<'+G+r'live\(.*')
    compare=unique('jmp',r'.*<'+G+r'compareSq\(.*')
    branch=one((p for p in pcs if saved<p<live and rows[p][0] in ('je','jne')
                and reachable(rows,pcs[0],p) and not reachable(rows,pcs[0],live,[p])), 'saved SQ')
    i=pcs.index(live)
    test,ok=pcs[i+1:i+3]
    require(rows[test][:2]==('test','al,al'),'missing live result')
    for j,dst in ((branch,live),(ok,compare)):
        op,args,_=rows[j]
        require(op in ('je','jne'),'saved or live result branch')
        a,b=int(args.split()[0],16),pcs[pcs.index(j)+1]
        good,bad=(a,b) if op=='jne' else (b,a)
        require(reachable(rows,good,dst) and not reachable(rows,bad,dst),'invalid SQ check')
    for p in (saved,branch,live,test,ok):
        require(not reachable(rows,pcs[0],compare,[p]),'bypassed SQ precondition')
    return saved,branch,live,test,ok,compare


def retire_checks(m):
    block=m.code[m.function(G+'markRetired')]
    outlined=any(op=='call' and '<'+G+'checkSq(' in args for op,args,_ in block.values())
    if outlined:
        m.edge(G+'markRetired',G+'checkSq')
        sq=m.code[m.function(G+'checkSq')]
        hits=outlined_sq(sq)
        print('RETIRE_SQ',*(hex(i) for i in hits))
        negatives(outlined_sq,sq,hits)
    for leaf in ('live','compareSq'):
        m.edge(G+('checkSq' if outlined else 'markRetired'),G+leaf)
    def check(rows):
        return retired(rows,outlined)
    retirement=check(block)
    print('RETIRE_PTE_CSB_SQ',*(hex(i) for i in retirement))
    negatives(check,block,retirement)


def transitions(m,p):
    p.edge(A+'requestLegacy',A+'admissible')
    for leaf in ('saveOriginal','sealReturn'):
        p.edge(A+'park',P+leaf)
    p.edge(P+'saveOriginal',P+'adopt')
    p.edge(P+'adopt',P+'resetCopy')
    p.edge(P+'adopt',P+'held')
    p.edge(P+'finish',P+'stop')
    p.edge(P+'finish',P+'quiescent')
    for u,v in (('reg','checkSubmission'),('checkSubmission','checkSq'),
                ('markRetired','shadowIntact'),('markRetired','firmwareIdle')):
        m.edge(G+u,G+v)
    retire_checks(m)
    target=p.address(p.function(A+'requestLegacy'))
    trans = p.code[p.function(A+'translation')]
    slots = registration(trans,target)
    calls = m.code[m.function(D+'seal')]
    gates = handoff(calls)
    rows = p.code[p.function(P+'adopt')]
    posts = mode(rows)
    for name in ('adopt','finish'):
        require(not any(op=='mov' and args.startswith('DWORD PTR [') and args.endswith(',0x80000')
                        for op,args,_ in p.code[p.function(P+name)].values()), 'unexpected mode reset')
    for title,sites in [('REQUEST_PUBLICATION',slots),('REQUEST_TO_ACTIVATE',gates),('MODE_POSTING',posts)]:
        print(title,*(hex(i) for i in sites))
    negatives(lambda rows:registration(rows,target),trans,slots)
    negatives(handoff,calls,gates)
    negatives(mode,rows,posts)


def labels(elf):
    for field,tokens in [('Mode','unknown legacy execlists leg_init leg_exec leg_ok0 leg_ok1'),
                         ('Stage','none admission first_word descriptor before_load load posting retirement '
                          'park detach restore release'),
                         ('Reason','none legacy_unsupported owner clock ring_valid ring_start ring_head '
                          'ring_tail ring_control ring_mode hwsp csb queue active unreadable eir esr '
                          'mode_changed idle_lost stopped pte binding engine no_receipt retire_failed '
                          'park_failed detach_failed restore_failed release_failed sq_busy sq_changed content ring_endpoint gt_fault')]:
        names = tokens.split()
        base,size = elf.symbol('n150_copy::submission'+field+'Name(unsigned int)::names')
        require(size == len(names)*8,field+' table size')
        for index,text in enumerate(names):
            name = text.encode()+b'\0'
            require(elf.ptr(elf.relative(base+8*index),len(name))==name, (field,index,text))
        print('SUBMISSION_TABLE',elf.path.name,field,len(names),hex(base))


def verify(readers,folder):
    l = runpy.run_path(str(readers/'linkage.py'))
    b = runpy.run_path(str(readers/'boot-edges.py'))
    review = folder/'n150_offscreen_review'
    platform = folder/'n150_platform_46d4_contract'
    require(b['CONTRACT']==PLATFORM and b['PROFILE']==PROFILE, 'unpinned readers')
    l['stack']['private_versions'](review.read_bytes(),platform.read_bytes())
    for file in (review,folder/'n150-candidate-report'):
        labels(b['Elf'](file))
    ep = b['Elf'](platform)
    contract,size = ep.symbol(A+'sContract')
    mods,sz = ep.symbol('modules')
    require(size==96 and sz==32 and ep.relative(mods)==contract and
            ep.ptr(ep.relative(contract),len(PLATFORM))==PLATFORM and
            ep.ptr(contract+8,4)==b'\x01\0\0\0' and
            ep.relative(contract+16)==ep.function(A+'ops') and
            ep.relative(contract+56)==ep.function(A+'translation'), 'platform v8 and KEEP_LOADED')
    em = b['Elf'](review)
    base,size = em.symbol('gN150VendorProfile')
    require(size==32 and em.ptr(em.relative(base),len(PROFILE))==PROFILE and
            em.relative(base+24)==em.function(A+'qualified'), 'profile v7')
    one(em.lookups(em.dis(A+'qualified'),PLATFORM,'get_module'), 'platform v8 lookup')
    print('PRIVATE_PLATFORM=v8 KEEP_LOADED=1 PROFILE=v7')
    m,p = l['Module'](review),l['Module'](platform)
    require(any(not tail and arg.endswith('+0x38]') for _,_,tail,arg in
                m.funcs[m.function(A+'qualified')]['indirect']), 'translation slot')
    owner = folder/'n150_display_owner'
    display = b['Elf'](owner)
    info,n = display.symbol(A+'sOwner')
    dmods,nmods = display.symbol('modules')
    owner_id = b'generic/n150_display_owner/v7\0'
    require(n==120 and nmods==16 and display.relative(dmods)==info and
            display.ptr(display.relative(info),len(owner_id))==owner_id and
            display.ptr(info+8,4)==b'\x01\0\0\0' and
            display.relative(info+112)==display.function(A+'screen') and ep.has(owner_id),
            'resident display owner v7, screen slot')
    resident(p,l['Module'](owner))
    transitions(m,p)
    m.edge(D+'seal','VtdRegisterLease::activate')
    proof = runpy.run_path(str(readers/'return-proof.py'))['check'](m.funcs,p.funcs,False)
    for a,pc,z,k in proof:
        print('RETURN_EDGE',a,hex(pc),z,k)
    print('TL14_ELF_STATIC=PASS CALL_SITES_ONLY NO_RUNTIME_TARGET_IDENTITY NO_HARDWARE')


if __name__ == '__main__':
    verify(*map(Path,sys.argv[1:]))
