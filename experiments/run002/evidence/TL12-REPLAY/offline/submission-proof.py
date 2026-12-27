#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reachable TL12 code in the actual driver. Never a device result."""
from pathlib import Path
import hashlib, re, runpy, sys

base = Path(__file__).parent
api = runpy.run_path(str(base/'linkage.py'))
require = api['require']
stack = api['stack']
P = 'n150_copy::'
M = P+'NativeGpuMmio::'

def walk(code, start, end, drop=()):
    # A local path inside this symbol without calls between the specified
    # sites. The ELF checker has already restricted code to executable PCs.
    seen, work = set(drop), [(start,[])]
    adj = dict(zip(code, list(code)[1:]))
    while work:
        pc, path = work.pop()
        if pc in seen or pc not in code:
            continue
        seen.add(pc)
        if pc == end:
            return path+[pc]
        op, args, _ = code[pc]
        if pc != start and op in ('call','callq','ret','retq','ud2'):
            continue
        if op.startswith('j'):
            dest = args.split()[0]
            if re.fullmatch('[a-f0-9]+',dest):
                work.append((int(dest,16),path+[pc]))
            if op == 'jmp':
                continue
        work.append((adj.get(pc),path+[pc]))
    return []

def inspect(path, fixture=False):
    m = api['Module'](path)
    sizes = stack['chain_sizes'](m.funcs)
    print(path.name,hashlib.sha256(path.read_bytes()).hexdigest())
    sites = {}
    def name(short):
        if '::' in short: return P+short
        return M+short
    def resolve(short):
        if short=='preimageBody':
            target=stack['symbol'](m.funcs,name('preimage'))+' [clone .part.0]'
            require(target in m.funcs,'missing native preimage body')
            return target
        return stack['symbol'](m.funcs,name(short))
    def observe(label, pc, source):
        require(pc in m.code[source], 'unreachable '+label)
        m.data(pc,1,5)
        sites[pc]=source
        print(label,hex(pc))
        return pc
    def edge(caller, target, count=1):
        a,b = resolve(caller),resolve(target)
        hits = sorted(pc for pc,t,*_ in m.funcs[a]['calls'] if t == b)
        require(len(hits)>=count, 'missing '+caller+' -> '+target)
        for pc in hits: observe(caller+' -> '+target,pc,a)
        return hits[0]
    def indirect(caller, offset):
        a=resolve(caller)
        pc,=[pc for pc,_,tail,arg in m.funcs[a]['indirect'] if not tail
              and arg.endswith('+0x%x]'%offset)]
        return observe(caller+' slot %#x'%offset,pc,a)
    for short in ('reg','prepareEngine','checkSubmission','saveSq','restoreSq',
                  'parkWithdrawal','withdraw','confirmPark','returnStopped','checkBinding'):
        fn=resolve(short)
        n=m.funcs[fn]['frame']
        sz=sizes[fn][0]
        stack['check_limit'](fn,n,stack['FRAME_LIMIT'])
        stack['check_limit'](fn,sz)
        print('STACK',short,n,sz)
    # GCC for Haiku inlines firmwareIdle and sampleClock, and emits two
    # stores. Keep a separate host-fixture layout, not an optional check.
    native = 'system_time@KERNEL_BASE' in m.funcs[resolve('reg')]['external']
    require(native!=fixture,'mismatched fixture/native ELF')
    extra={}
    def exact(short, first, expected):
        source=resolve(short)
        seq=m.code[source]
        pcs=list(seq)
        for pc,syntax in zip(pcs[pcs.index(first):],expected,strict=False):
            op,args,_=seq[pc]
            require(op+' '+args.split(' <')[0]==syntax,
                    f'{short} {pc:#x} expected {syntax}, got {op} {args}')
            observe(short+' '+syntax,pc,source)
        require(len(pcs)-pcs.index(first)>=len(expected),'truncated '+short)
    if native:
        # Keep each reviewed offset relative to its own symbol. Local jumps
        # are encoded as +offset, direct calls as @callee. A different layout
        # or compiler still needs a fresh review.
        def at(short,offset):
            return m.address(resolve(short))+offset
        def reviewed(short,offset,expected):
            syntax=[]
            for row in expected:
                op,_,arg=row.partition(' ')
                if op.startswith('j') and arg.startswith('+'):
                    arg=f'{at(short,int(arg,0)):x}'
                elif op=='call' and arg.startswith('@'):
                    arg=f'{at(arg[1:],0):x}'
                syntax.append(op+' '+arg)
            exact(short,at(short,offset),syntax)
        # Both UC reads are mandatory. All-ones, non-reset MIA and
        # active START_DMA each converge on Trace::Engine.
        reviewed('checkSubmission',0xe1,[
            'mov rax,QWORD PTR [rbx+0x4e0]','test rax,rax','je +0x1c8',
            'mov edx,DWORD PTR [rax]','mov eax,DWORD PTR [rax+0x314]','cmp edx,0xffffffff',
            'je +0x1c8','cmp eax,0xffffffff','je +0x1c8','and edx,0x1','je +0x1c8',
            'test al,0x1','jne +0x1c8'])
        reviewed('reg',0x153,[
            'call rax','test al,al','je +0x1ac','cmp BYTE PTR [rbx+0x370],0x0',
            'mov r15,QWORD PTR [rbx+0x250]','jne +0x268'])
        reviewed('reg',0x268,[
            'xor edx,edx','mov esi,r14d','mov rdi,rbx','call @checkSubmission',
            'test al,al','je +0x19c','cmp QWORD PTR [rbx+0x10],0x0','jne +0x38f'])
        reviewed('reg',0x3ad,[
            'mov rdx,QWORD PTR [rbx+0x10]','test rdx,rdx','je +0x3c4',
            'cmp rax,QWORD PTR [rbx+0x8]','jae +0x3e7',
            'mov QWORD PTR [rbx+0x8],0xffffffffffffffff'])
        reviewed('reg',0x3e7,[
            'mov QWORD PTR [rbx+0x8],rax','cmp rax,rdx','jb +0x288','jmp +0x3c4'])
        reviewed('reg',0x288,[
            'lea eax,[r13-0x22000]','mov BYTE PTR [rbx+0x3c2],0x1','shr eax,0x2',
            'lea eax,[rax*4+0x0]','add rax,r15','cmp r13d,0x22550','jne +0x34b',
            'mov BYTE PTR [rbx+0x4f3],0x1','mov DWORD PTR [rbx+0x428],0x1',
            'mov DWORD PTR [rax],r12d'])
        reviewed('reg',0x2ec,[
            'mov eax,DWORD PTR [r15+0x9c]','add eax,0x1','je +0x19c'])
        extra.update(guc_status=at('checkSubmission',0xf1),
                     guc_dma=at('checkSubmission',0xf3),
                     guc_branch=at('checkSubmission',0x116))
        extra.update(managed_branch=at('reg',0x167),
                     clock_branch=at('reg',0x282),
                     descriptor=at('reg',0x34b),
                     readback=at('reg',0x2ec))
        # The optimized native binary shares the internal body between the
        # public preimage wrapper and its callers. Check both direct targets
        # and the inlined epoch, HWS, CSB and SQ comparisons in that body.
        image='preimageBody'
        edge('preimage',image)
        reviewed('preimageBody',0x0,[
            'mov rax,QWORD PTR [rdi]','mov edx,esi','test rax,rax','je +0x48',
            'mov r8,QWORD PTR [rdi+0x250]','test r8,r8','je +0x48',
            'mov rcx,QWORD PTR [rax]','cmp QWORD PTR [rdi+0x278],rcx','sete sil',
            'mov r9d,DWORD PTR [rax+0x6c]','test rcx,rcx','setne cl','and sil,cl',
            'mov edi,esi','jne +0x50','test r9d,r9d','jne +0x48','lea edx,[rdx+rdx*4]',
            'lea edx,[rdx+rdx*1+0x1]','mov DWORD PTR [rax+0x6c],edx'])
        reviewed('preimageBody',0x48,[
            'xor edi,edi','mov eax,edi','ret','test r9d,r9d','jne +0x48',
            'mov ecx,DWORD PTR [r8+0x80]','cmp ecx,DWORD PTR [rax+0x8]','je +0x70',
            'lea edx,[rdx+rdx*4]','lea edx,[rdx+rdx*1+0x2]','mov DWORD PTR [rax+0x6c],edx',
            'jmp +0x48','mov ecx,DWORD PTR [r8+0x3a0]','movzx ecx,cx',
            'cmp ecx,DWORD PTR [rax+0xc]','je +0x90','lea edx,[rdx+rdx*4]',
            'lea edx,[rdx+rdx*1+0x3]','mov DWORD PTR [rax+0x6c],edx','jmp +0x48',
            'lea rsi,[rax+0x10]','mov r9d,0x510','lea r10,[rax+0x50]','sub r9d,esi',
            'jmp +0xb1','add rsi,0x4','cmp r10,rsi','je +0x4a','lea rcx,[rsi+r9*1]',
            'and ecx,0xfffffffc','add rcx,r8','mov ecx,DWORD PTR [rcx]',
            'cmp ecx,DWORD PTR [rsi]','je +0xa8','lea edx,[rdx+rdx*4]',
            'lea edx,[rdx+rdx*1+0x4]','mov DWORD PTR [rax+0x6c],edx','jmp +0x48'])
        reviewed('saveSq',0x40,[
            'mov edx,DWORD PTR [rsi]','mov ecx,eax','cmp edx,0xffffffff','je +0x98',
            'test al,0x1','jne +0x52','test dl,0x1','jne +0x98','mov rdi,QWORD PTR [rbx]',
            'test rdi,rdi','je +0xa2','cmp DWORD PTR [rdi+rcx*4+0x10],edx','jne +0xb8',
            'mov DWORD PTR [rbx+rax*4+0x498],edx','add rsi,0x4',
            'mov DWORD PTR [rbx+rax*4+0x458],edx','add rax,0x1','cmp rax,0x10','jne +0x40',
            'mov BYTE PTR [rbx+0x4f0],0x1'])
        reviewed('saveSq',0xb8,[
            'mov eax,DWORD PTR [rdi+0x6c]','test eax,eax','jne +0xa2',
            'mov DWORD PTR [rdi+0x6c],0x18','jmp +0xa2'])
        reviewed('NativeTranslatedDma::restoreMapping',0x2e,[
            'mov r12,QWORD PTR [rdi+0x1408]','mov rsi,r12','mov rdi,rbx',
            'call @NativeTranslatedDma::returnHeld','test al,al','je +0xec','xor ecx,ecx',
            'mov rdi,QWORD PTR [rbx+0x40]','mov edx,0x4','mov rsi,r12',
            'call QWORD PTR [rbx+0x60]','test al,al','je +0x70','mov rsi,r12',
            'mov rdi,rbx','call @NativeTranslatedDma::returnHeld','test al,al',
            'jne +0x116','mov r9d,DWORD PTR [rbx+0x1198]','mov BYTE PTR [rbx+0x426b],0x1',
            'test r9d,r9d','jne +0xc4','movabs rax,0x1100000037',
            'mov DWORD PTR [rbx+0x11a0],0x8000000e','mov QWORD PTR [rbx+0x1198],rax'])
        extra.update(sq_original=at('saveSq',0x5a),
                     sq_match_branch=at('saveSq',0x5e),
                     sq_count=at('saveSq',0x76))
        extra.update(epoch_branch=at('preimageBody',0x33),
                     hws=at('preimageBody',0x55),
                     csb=at('preimageBody',0x70),
                     sq_read=at('preimageBody',0xbb),
                     sq_read_branch=at('preimageBody',0xbf),
                     sq_loop_branch=at('preimageBody',0xaf))
        extra.update(seal_purpose=at('NativeTranslatedDma::restoreMapping',0x4e),
                     seal_call=at('NativeTranslatedDma::restoreMapping',0x56),
                     seal_branch=at('NativeTranslatedDma::restoreMapping',0x5b),
                     seal_loss=at('NativeTranslatedDma::restoreMapping',0x77),
                     seal_after_branch=at('NativeTranslatedDma::restoreMapping',0x6a))
    else:
        image='preimage'
        edge('checkSubmission','firmwareIdle')
        exact('saveSq',0xa5c7,[
            'mov rsi,QWORD PTR [rbx]','test rsi,rsi','je a616',
            'cmp DWORD PTR [rsi+rdi*4+0x10],ecx','je a5e4',
            'cmp DWORD PTR [rsi+0x6c],0x0','jne a616','mov DWORD PTR [rsi+0x6c],0x18',
            'jmp a616','mov DWORD PTR [rbx+rax*4+0x498],ecx','add rdx,0x4',
            'mov DWORD PTR [rbx+rax*4+0x458],ecx','inc rax','cmp rax,0x10','jne a599',
            'mov BYTE PTR [rbx+0x4f0],0x1'])
        exact('preimage',0x8ebf,['mov rsi,QWORD PTR [rdi+0x278]','mov rdi,r12','mov edx,ebx'])
        edge('preimage','BcsOriginal::sameEpoch')
        exact('preimage',0x8ed0,['test al,al','je 8ef5','mov eax,DWORD PTR [r13+0x80]',
                                'cmp eax,DWORD PTR [r12+0x8]','je 8ef9'])
        exact('preimage',0x8ef9,['mov eax,DWORD PTR [r13+0x3a0]','movzx eax,ax',
                                'cmp eax,DWORD PTR [r12+0xc]','je 8f1a'])
        exact('preimage',0x8f1a,['xor eax,eax','mov edx,eax','shr edx,0x2','add edx,0x144',
                                'lea rdx,[r13+rdx*4+0x0]','mov edx,DWORD PTR [rdx]',
                                'cmp DWORD PTR [r12+rax*1+0x10],edx','je 8f45'])
        exact('preimage',0x8f45,['add rax,0x4','cmp rax,0x40','jne 8f1c','mov al,0x1'])
        exact('NativeTranslatedDma::restoreMapping',0xf67d,[
            'test al,al','je f6bf','xor ecx,ecx','mov rdi,QWORD PTR [rbx+0x40]',
            'mov edx,0x4','mov rsi,r12','call QWORD PTR [rbx+0x60]','test al,al',
            'jne f6c6','mov esi,0x11','mov rdi,rbx','or ecx,0xffffffff','mov edx,0x37',
            'mov BYTE PTR [rbx+0x426b],0x1'])
        exact('NativeTranslatedDma::restoreMapping',0xf6d1,['test al,al','je f696'])
        extra.update(sq_original=0xa5cf,sq_match_branch=0xa5d3,sq_count=0xa5f9,
                     epoch_branch=0x8ed2,hws=0x8ed4,csb=0x8ef9,sq_read=0x8f2c,
                     sq_read_branch=0x8f33,sq_loop_branch=0x8f4d,
                     seal_purpose=0xf687,seal_call=0xf68f,seal_branch=0xf694,
                     seal_loss=0xf6a6,seal_after_branch=0xf6d3)
    extra.update(admit_image=edge('prepareEngine',image),
                 final_image=edge('releaseReady',image),
                 detached_image=edge('returnStopped',image),
                 pte_image=edge('pteReady',image),
                 install_recheck=edge('ioWrite','pteReady',2),
                 tlb_recheck=edge('ioInvalidate','pteReady'),
                 seal_pre=edge('NativeTranslatedDma::restoreMapping','NativeTranslatedDma::returnHeld',2))
    pte='shadowIntact' if native else 'stagedIntact'
    for a,b in (('prepareEngine','saveSq'),('saveSq','checkSq'),
                ('checkSubmission','checkBinding'),
                ('checkSubmission',pte),('checkSubmission','sampleEngine'),
                ('checkSubmission','checkEngine'),('checkEngine','checkRing'),
                ('withdraw','checkSubmission'),('parkWithdrawal','withdraw'),
                ('NativeCopyController::restore','parkWithdrawal'),
                ('NativeCopyController::restore','detachEngine'),
                ('confirmPark','restoreSq'),('restoreSq','returnStopped'),
                ('restoreSq','checkBinding'),('restoreSq',pte)):
        edge(a,b)
    edge('checkSubmission','checkSq',2)
    edge('restoreSq','checkSq',2)
    before=edge('parkWithdrawal','checkSubmission')
    park=indirect('parkWithdrawal',0xb0)
    held=indirect('parkWithdrawal',0xb8)
    confirm=edge('parkWithdrawal','confirmPark')
    seq=[before,park,held,confirm]
    require(seq==sorted(seq),'park, held, confirmation order')
    start=edge('reg','checkSubmission')
    if native:
        fn=resolve('reg')
        clock,=[pc for pc,(op,args,_) in m.code[fn].items()
                if op=='call' and '<system_time@plt>' in args]
        require(clock==at('reg',0x38f),'unexpected system_time site')
        observe('inline system_time',clock,fn)
    else:
        clock=edge('reg','sampleClock')
    late=edge('reg','checkSq')
    fn=resolve('reg')
    code=m.code[fn]
    stores=[pc for pc,(op,args,_) in code.items() if op=='mov'
            and re.fullmatch(r'DWORD PTR \[r[a-z0-9]+\],(?:e[a-z]+|r\d+d)',args)]
    require(stores==[at('reg',0x2c1),at('reg',0x34b)] if native else len(stores)==1,'review possible register stores '+str(stores))
    store=observe('MMIO store',stores[0],fn)
    descriptor=stores[-1]
    first,second = walk(code,start,clock),walk(code,clock,store)
    require(first and second and walk(code,descriptor,late), 'no guard-to-clock-to-store path')
    def require_test(part):
        events=[(pc,*code[pc][:2]) for pc in part]
        for pc,op,args in events: print('GUARD',hex(pc),op,args.split(' <')[0])
        return events
    g=require_test(first)
    h=require_test(second)
    require(any(op=='test' and args=='al,al' for _,op,args in g),'guard result unused')
    require(any(op in ('jb','ja','jbe','jae') for _,op,args in h),'deadline branch')
    require(any(op=='cmp' and '0x22550' in args for _,op,args in h),'no LOAD selector')
    # One branch enters the LOAD path, which sets the attempt flags
    # before the common store. A descriptor path may omit both stores.
    force=[pc for pc,(op,args,_) in code.items() if op=='mov' and
        args.startswith('BYTE PTR [') and args.endswith(',0x1') and
        walk(code,clock,pc) and walk(code,pc,store)]
    require(len(force)>=2,'missing actual-attempt latch')
    require(any(walk(code,clock,descriptor,[pc]) for pc in force),'no distinct descriptor branch')
    require(any(not walk(code,clock,store,[pc]) for pc in force),'missing common write marker')
    for pc in force: observe('STORE ATTEMPT',pc,fn)
    # Review the tested branch polarity too. A guard call left in place but
    # followed by an inverted or missing branch must not count as a pass.
    adj=dict(zip(code,list(code)[1:]))
    def split(pc,true_ops,false_ops):
        op,args,_=code[pc]
        require(op in true_ops+false_ops,'invalid conditional '+hex(pc))
        yes,no=int(args.split()[0],16),adj[pc]
        return (yes,no) if op in true_ops else (no,yes)
    test,=[pc for pc,op,args in g if op=='test' and args=='al,al']
    limit,=[pc for pc,op,args in h if op=='cmp' and (args=='rax,rdx' if native else args.startswith('rax,QWORD PTR'))]
    selector,=[pc for pc,op,args in h if op=='cmp' and '0x22550' in args]
    good,bad=split(adj[test],('jne',),('je',))
    require(walk(code,good,clock) and not walk(code,bad,clock)
            and not walk(code,bad,store) and not walk(code,bad,descriptor),'guard rejection may reach MMIO')
    good,bad=split(adj[limit],('jb',),('jae',))
    require(walk(code,good,store) and not walk(code,bad,store) and not walk(code,bad,descriptor),'clock rejection may reach MMIO')
    load,desc=split(adj[selector],('je',),('jne',))
    latch,=[pc for pc in force if walk(code,clock,descriptor,[pc])]
    require(walk(code,load,latch) and not walk(code,load,store,[latch])
            and walk(code,desc,descriptor,[latch]) and not walk(code,desc,latch),
            'incorrect LOAD attempt branch')
    for label,pc in [('guard reject',adj[test]),('expiry',adj[limit]),('LOAD flag',adj[selector])]:
        observe(label,pc,fn)
    return_sites={'preflight':start,'clock':clock,'postread':late,'store':store,
                  'admission_branch':adj[test],'deadline_branch':adj[limit],
                  'attempt_branch':adj[selector],'attempt':latch,'park':park,'held':held,
                  'confirm':confirm,'withdrawal':before}
    return_sites.update(extra)
    for caller in ('reg','withdraw','parkWithdrawal','restoreSq','checkSubmission','checkEngine','checkBinding'):
        print('FUNCTION',caller)
        for pc,(op,args,_) in m.code[resolve(caller)].items():
            print(hex(pc),op,args)
    print(f'TL12_PUBLICATION_STATIC=PASS reachable_sites={len(sites)} paths=managed_with_deadline')
    print('Excludes external callee stack, asynchronous hardware behavior, and runtime identity of indirect targets.')

    return m,return_sites

if __name__=='__main__':
    if sys.argv[1]=='--fixture': inspect(Path(sys.argv[2])/'n150_offscreen_review',fixture=True)
    else: api['verify_zip'](inspect,sys.argv[1])
