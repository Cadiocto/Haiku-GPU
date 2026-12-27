#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reachable TL11 code in the actual driver. Never a device result."""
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

def inspect(path):
    m = api['Module'](path)
    sizes = stack['chain_sizes'](m.funcs)
    print(path.name,hashlib.sha256(path.read_bytes()).hexdigest())
    sites = {}
    def name(short):
        if '::' in short: return P+short
        return M+short
    def resolve(short):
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
        # Both UC reads are mandatory. All-ones, non-reset MIA and
        # active START_DMA each converge on Trace::Engine.
        exact('checkSubmission',0x10121,[
            'mov rax,QWORD PTR [rbx+0x4d8]','test rax,rax','je 10208',
            'mov edx,DWORD PTR [rax]','mov eax,DWORD PTR [rax+0x314]',
            'cmp edx,0xffffffff','je 10208','cmp eax,0xffffffff','je 10208',
            'and edx,0x1','je 10208','test al,0x1','jne 10208'])
        exact('reg',0x12263,['call rax','test al,al','je 122bc',
            'cmp BYTE PTR [rbx+0x368],0x0','mov r15,QWORD PTR [rbx+0x248]','jne 12378'])
        exact('reg',0x12378,['xor edx,edx','mov esi,r14d','mov rdi,rbx','call 10040',
            'test al,al','je 122ac','cmp QWORD PTR [rbx+0x8],0x0','jne 1249f'])
        exact('reg',0x124bd,['mov rdx,QWORD PTR [rbx+0x8]','test rdx,rdx','je 124d2',
            'cmp rax,QWORD PTR [rbx]','jae 124f5','mov QWORD PTR [rbx],0xffffffffffffffff'])
        exact('reg',0x124f5,['mov QWORD PTR [rbx],rax','cmp rax,rdx','jb 12398','jmp 124d2'])
        exact('reg',0x12398,['lea eax,[r13-0x22000]','mov BYTE PTR [rbx+0x3ba],0x1',
            'shr eax,0x2','lea eax,[rax*4+0x0]','add rax,r15','cmp r13d,0x22550','jne 1245b',
            'mov BYTE PTR [rbx+0x4eb],0x1','mov DWORD PTR [rbx+0x420],0x1',
            'mov DWORD PTR [rax],r12d'])
        exact('reg',0x123fc,['mov eax,DWORD PTR [r15+0x9c]','add eax,0x1','je 122ac'])
        extra.update(guc_status=0x10131,guc_dma=0x10133,guc_branch=0x10156,
                     managed_branch=0x12277,clock_branch=0x12392,descriptor=0x1245b,
                     readback=0x123fc)
    else:
        edge('checkSubmission','firmwareIdle')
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
        require(clock==0x1249f,'unexpected system_time site')
        observe('inline system_time',clock,fn)
    else:
        clock=edge('reg','sampleClock')
    late=edge('reg','checkSq')
    fn=resolve('reg')
    code=m.code[fn]
    stores=[pc for pc,(op,args,_) in code.items() if op=='mov'
            and re.fullmatch(r'DWORD PTR \[r[a-z0-9]+\],(?:e[a-z]+|r\d+d)',args)]
    require(stores==[0x123d1,0x1245b] if native else len(stores)==1,'review possible register stores '+str(stores))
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
    print(f'TL11_PUBLICATION_STATIC=PASS reachable_sites={len(sites)} paths=managed_with_deadline')
    print('Excludes external callee stack, asynchronous hardware behavior, and runtime identity of indirect targets.')

    return m,return_sites

if __name__=='__main__':
    if sys.argv[1]=='--fixture': inspect(Path(sys.argv[2])/'n150_offscreen_review')
    else: api['verify_zip'](inspect,sys.argv[1])
