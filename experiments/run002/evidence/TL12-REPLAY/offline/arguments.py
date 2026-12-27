#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Recheck the reviewed register transfers on the pinned Haiku x86-64 ELF.
The table specifies reviewed operands at executable, reachable PCs. A new
binary layout requires a fresh review. Mutations touch only decoded text.
"""
from pathlib import Path
import runpy,sys,hashlib,subprocess as sp,re
if not __debug__: raise RuntimeError("Python optimizations disable checks")
here=Path(__file__).resolve().parent
link=runpy.run_path(str(here/'linkage.py'))
abi=runpy.run_path(str(here/'abi07.py'))
names={'launch':'(anonymous namespace)::launch()'}
for prefix, group in [('submit',abi['SUBMIT']),('poll',abi['POLL'])]:
    for level,name in zip(('owner','session','job'),group):names[level+'.'+prefix]=name
# Derived from CandidateEngineOwner, NativeCopySession and NativeGpuMmio.
# Cross-check this build's offsets in the actual native code below.
SESSION, CONTROLLER, QUEUE = 0x4948, 0x9d8, 0x1d40
LAST, TIMELINE, FLOOR, DEADLINE = 0x848, 0x890, 0x4d0, 0x4d8
EPOCH, READY, RELEASED = 0x6148, 0x6151, 0x6152

def review(m,table,code,verbose=True):
    """Check selected flow, ABI registers, spills and member addressing."""
    tags={tag:(role,pc) for tag,role,pc,_ in table}
    sites={role:sorted(m.code[name]) for role,name in names.items()}
    checked={}
    def at(tag,n=0):
        role,pc=tags[tag]
        index=sites[role].index(pc)+n
        assert 0<=index<len(sites[role]),tag
        p=sites[role][index]
        m.data(p,1,5)
        checked[p]=(role,code[p])
        return p
    def expect(tag,n,text):
        pc=at(tag,n)
        assert code[pc]==text,(tag,n,text,code[pc])
    def target(tag,n,op):
        pc=at(tag,n)
        hit=re.fullmatch(op+r' ([0-9a-f]+) <.+>',code[pc])
        assert hit,(tag,n,code[pc])
        dest=int(hit[1],16)
        assert dest in sites[tags[tag][0]],(tag,n,op,hex(dest))
        return dest
    def trace(tag,n,offset):
        role=tags[tag][0]
        p=at(tag,n)
        assert m.code[names[role]][p][2]==m.address(link['anon']+'sTrace')+offset,tag
    # Reserve distinct ranges inside the live frame. The same slot may be
    # reused by the compiler after its last read, outside these lifetimes.
    def local(group,width=8):
        result=set()
        for tag in group:
            pc=at(tag)
            match=re.search(r'-(0x[0-9a-f]+)\(%rbp\)',code[pc])
            assert match,tag
            distance=int(match[1],16)
            depth=m.funcs[names[tags[tag][0]]]['depths'][pc]
            assert distance%8==0 and distance>=width and distance+8<=depth,(tag,distance,depth)
            result.add(distance)
        assert len(result)==1,(group,result)
        distance=result.pop()
        if verbose: print('ABI_LOCAL',','.join(group),f'rbp-{distance:#x}',f'bytes={width}')
        return set(range(distance-width,distance))
    def distinct(groups):
        taken=set()
        for slots in groups:
            assert not taken.intersection(slots),'overlapping active stack ranges'
            taken.update(slots)
    distinct((local(['spillFloor','reloadFloor']),local(['spillDeadline','deadlineReload']),
              local(['floorSpillToPoll','floorRestore']),local(['pollAddress','pollEntry','pollReload','retryCompare']),
              local(['pollSpill','pollPointer']),local(['pollThis']),local(['evidenceAddress'],32)))
    distinct((local(['keepFloor','reloadStart']),local(['observerAddress'],24)))

    # launch: prepare -> first time sample -> shutdown -> submit. Neither
    # clock regression nor overflow may bypass the reject/cancel arm.
    assert code[at('timeOrigin',-4)].endswith('<n150_copy::CandidateEngineOwner::prepare(unsigned long, n150_copy::Pattern)@plt>')
    expect('timeOrigin',-7,'mov $0x1,%esi')
    expect('timeOrigin',-6,'mov %r9,%rdi')
    expect('timeOrigin',-5,'mov %r9,-0x228(%rbp)')
    expect('timeOrigin',2,'mov -0x228(%rbp),%r9')
    expect('timeOrigin',-2,'test %eax,%eax')
    target('timeOrigin',-1,'jne')
    trace('checkPrepare',0,8)
    trace('logSubmit',0,16)
    expect('maxStart',0,f'movabs ${(1<<63)-1-90000:#x},%rax')
    assert target('rejectRegression',0,'jb')==at('startBound',1)
    assert target('startBound',0,'jae')==at('shutdown',-4)
    assert code[at('shutdown',-4)].endswith('<gKernelShutdown@KERNEL_BASE>')
    expect('shutdown',-3,'movzbl (%rax),%eax')
    expect('shutdown',-1,'test %al,%al')
    assert target('shutdown',0,'je')==at('deadline')
    assert target('shutdown',3,'jmp')==at('startBound',3)
    for tag,n,reason in [('startBound',2,b'submit_clock\0'),('shutdown',2,b'shutdown\0')]:
        p=at(tag,n)
        addr=m.code[names['launch']][p][2]
        assert addr and m.data(addr,len(reason))==reason,(tag,reason)
    expect('startBound',3,f'lea {SESSION+CONTROLLER:#x}(%r9),%rdi')
    assert 'NativeCopyController::reject(' in code[at('startBound',6)]
    assert 'CandidateEngineOwner::cancel(' in code[at('startBound',9)]
    expect('deadline',0,f'lea {90000:#x}(%rcx),%rdx')
    expect('client',0,'mov $0x1,%esi')
    expect('submitThis',0,'mov %r9,%rdi')
    expect('pollThis',0,'mov -0x240(%rbp),%rdi')
    expect('pollEvidence',0,'mov %r13,%rsi')
    expect('pollEntry',0,'mov %rax,'+code[at('pollAddress')].split()[1].split(',')[0])
    expect('retryLimit',0,'cmp $0x3e7,%ebx')
    expect('delay',0,'mov $0x64,%edi')
    expect('submitOwner',3,'mov %eax,%r8d')
    expect('submitOwner',-2,'mov %r9,-0x258(%rbp)')
    expect('submitOwner',1,'mov -0x258(%rbp),%r9')
    expect('firstClock',-1,'mov %r9,-0x240(%rbp)')
    expect('evidenceAddress',0,'lea -0x1c0(%rbp),%rdx')
    expect('evidenceReload',0,'mov %rdx,%r13')
    expect('requireSubmit',0,'cmp $0x6,%r8d')
    end=target('requireSubmit',2,'jne')
    assert code[end].startswith('mov %r8d,-') and code[end].endswith('(%rbp)')
    trace('floorRestore',1,24)
    assert target('firstPoll',0,'jmp')==at('pollPointer')
    assert target('retryGate',0,'je')==at('retryLimit')
    assert target('retryStop',0,'je')==target('retryRollback',0,'jb')==at('quarantine',-2)
    assert target('quarantine',4,'jmp')==end
    expect('pending',1,'setne %dl')
    expect('busy',1,'setne %cl')
    expect('busy',2,'and %cl,%dl')
    target('busy',3,'jne')
    expect('retryGate',-1,'or %dl,%al')
    expect('quarantine',0,'mov $0xa,%r8d')

    # Owner wrappers forward every argument, adjusting only this. The
    # observer has an x86-64 hidden result pointer (rdi) before this (rsi).
    for kind in ('Submit','Poll'):
        expect('adjustThis'+kind,0,f'add ${SESSION:#x},%rdi')
        assert len(sites['owner.'+kind.lower()])==2
    expect('takeClient',5,f'movzbl {READY:#x}(%rdi),%eax')
    expect('compareSearch',0,f'cmp {LAST:#x}(%rdi),%rcx')
    expect('compareSearch',2,f'mov {TIMELINE:#x}(%rdi),%rax')
    assert target('compareSearch',1,'jb')==target('compareTimeline',1,'jb')
    expect('reloadStart',-5,'xor %edx,%edx')
    expect('reloadStart',-3,'call *%rax')
    expect('reloadStart',-2,'test %al,%al')
    target('reloadStart',-1,'je')
    expect('saveFloor',0,f'mov %rcx,{FLOOR:#x}(%rbx)')
    expect('saveDeadline',0,f'mov %r14,{DEADLINE:#x}(%rbx)')
    expect('observerAddress',1,f'lea {CONTROLLER:#x}(%rbx),%rsi')
    expect('observerAddress',2,'mov %r12,%rdi')
    expect('submitQueue',-1,f'lea {QUEUE:#x}(%rbx),%rdi')
    expect('pollQueue',-3,f'lea {QUEUE:#x}(%rbx),%rdi')
    expect('takeCheck',5,f'mov {EPOCH:#x}(%rdi),%rsi')
    expect('takeCheck',8,f'cmpb $0x0,{RELEASED:#x}(%rdi)')
    expect('readEntry',-3,f'mov {TIMELINE:#x}(%rdi),%rax')
    expect('pollQueue',-7,'mov $0x1,%edx')
    expect('pollQueue',-6,'call *%rax')
    expect('pollQueue',-5,'test %al,%al')
    blocked=target('pollQueue',-4,'je')
    assert blocked==target('compareEntry',1,'jb') and code[blocked]=='mov $0xa,%r13d'

    # CopyJob layout is unchanged. Check the busy path, clock callback
    # receiver, and both families of quarantine branches.
    expect('queueDeadline',0,'mov %rdx,%r13')
    expect('queueObserver',0,'mov %rcx,%r12')
    expect('checkClient',0,'cmp %rsi,0xd8(%rdi)')
    expect('queueFloor',0,'cmp 0xe0(%r15),%rax')
    expect('nowArgument',0,'mov 0x48(%rdi),%rdi')
    expect('sample',0,'call *0x50(%r15)')
    expect('resample',0,'call *0x50(%r15)')
    expect('installDeadline',0,'mov %r13,0xd0(%rbx)')
    expect('sample',-1,'mov %rsi,%r14')
    expect('resample',-2,'mov 0x48(%r15),%rdi')
    assert target('busyNull',0,'je')==at('noEntry')
    early={target(tag,0,op) for tag,op in [('earlySample','jb'),('latestLost','jb'),
        ('entryLate','jae'),('nowLate','jae')]}
    assert len(early)==1
    post=target('regressionLost',0,'jb')
    assert post==target('postLate',0,'jae') and post not in early
    for p in (post,early.pop()):
        assert code[p]=='cmpl $0x2,0x1e8(%r15)'
    return checked

def review_negative(m,table,code):
    # Test the independent operand and branch checks without consulting
    # the exact-operand comparison. All mutations stay in host memory.
    tags={tag:(role,pc) for tag,role,pc,_ in table}
    sites={role:sorted(m.code[name]) for role,name in names.items()}
    faults=[
        ('deadline',0,'0x15f90','0x15f91'),
        ('client',0,'$0x1','$0x2'),
        ('submitThis',0,'%r9','%r13'),
        ('pollThis',0,'-0x240','-0x248'),
        ('pollEvidence',0,'%r13','%r14'),
        ('pollEntry',0,'%rax','%rcx'),
        ('retryLimit',0,'0x3e7','0x3e8'),
        ('delay',0,'0x64','0x65'),
        ('pending',1,'setne','sete'),
        ('busy',2,'and','or'),
        ('requireSubmit',2,'jne','je'),
        ('retryStop',0,'je','jne'),
        ('retryGate',0,'je','jne'),
        ('shutdown',0,'je','jne'),
        ('adjustThisSubmit',0,hex(SESSION),hex(SESSION-16)),
        ('adjustThisPoll',0,hex(SESSION),hex(SESSION-16)),
        ('saveDeadline',0,hex(DEADLINE),hex(FLOOR)),
        ('saveFloor',0,hex(FLOOR),hex(DEADLINE)),
        ('submitQueue',-1,hex(QUEUE),hex(QUEUE-8)),
        ('pollQueue',-3,hex(QUEUE),hex(QUEUE-8)),
        ('pollQueue',-7,'$0x1','$0x0'),
        ('observerAddress',2,'%r12','%r13'),
        ('queueDeadline',0,'%rdx','%rcx'),
        ('checkClient',0,'0xd8','0xd0'),
        ('queueFloor',0,'0xe0','0xd0'),
        ('resample',0,'0x50','0x48'),
        ('entryLate',0,'jae','ja'),
        ('postLate',0,'jae','ja'),
    ]
    for tag,n,src,dst in faults:
        role,pc=tags[tag]
        seq=sites[role]
        p=seq[seq.index(pc)+n]
        previous=code[p]
        assert previous.count(src)==1,(tag,n,src,dst,previous)
        code[p]=previous.replace(src,dst)
        try:
            review(m,table,code,False)
        except AssertionError:
            pass
        else:
            raise ValueError('accepted changed operand '+tag)
        finally:
            code[p]=previous
    print('TL12_ABI_OPERAND_CONTROLS=PASS MUTATIONS=%d STATIC_ONLY'%len(faults))

def inspect(path):
    m=link['Module'](path)
    text=sp.check_output(['objdump','-dwC','--no-show-raw-insn',str(path)],text=True)
    bypc={int(a,16):' '.join(b.split()) for a,b in re.findall(r'^\s*([0-9a-f]+):\s+(.+)$',text,re.M)}
    seen=set()
    table=[]
    raw=(here/'arguments.tsv').read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4d4a8da7780bffc1379b2043c2fc9f70120a5b754e9cf23e82af2a9b4ddc2165'
    for row in raw.decode().splitlines():
        if not row or row.startswith('#'):continue
        tag,role,pc,ins=row.split('\t')
        pc=int(pc,16)
        assert tag not in seen and pc not in [r[2] for r in table] and ins!='nop'
        seen.add(tag)
        assert pc in m.code[names[role]],(role,tag,hex(pc))
        m.data(pc,1,5)
        table.append((tag,role,pc,ins))
    def check(code):
        for tag,role,pc,ins in table:
            if code.get(pc)!=ins:raise ValueError((tag,role,hex(pc),ins,code.get(pc)))
    check(bypc)
    assert len(table)==116
    checked=review(m,table,bypc)
    print('ABI_ADDITIONAL_SITES',len(set(checked)-{pc for _,_,pc,_ in table}))
    review_negative(m,table,bypc)
    assert {r[1] for r in table}==set(names)
    assert {'floor','deadline','saveFloor','saveDeadline','pollAddress','pollEntry',
            'queueFloor','queueBusy','submitQueue','pollQueue','queueDeadline',
            'retryClock','retryLimit','pollCheck','timeOrigin','observer'} <= seen
    tag_pc={tag:pc for tag,_,pc,_ in table}
    def route(source,destination,tail,tag):
        hits=[(pc,bool(is_tail),kind) for pc,target,_,is_tail,kind in m.funcs[names[source]]['calls']
              if target==names[destination]]
        assert hits==[(tag_pc[tag],tail,'plt')],(source,destination,hits)
        print('ABI_EDGE',source,destination,hex(hits[0][0]),'plt','tail' if tail else 'call')
    for k in ('submit','poll'):
        route('launch','owner.'+k,False,k+'Owner')
        route('owner.'+k,'session.'+k,True,k+'Session')
        route('session.'+k,'job.'+k,False,k+'Queue')
    for tag,role,pc,ins in table:
        previous=bypc[pc]
        bypc[pc]='nop'
        try:check(bypc)
        except ValueError as ex:assert ex.args[0][0]==tag
        else:raise ValueError('mutation accepted '+tag)
        finally:bypc[pc]=previous
        print(tag,role,hex(pc),ins)
    print('ELF_SHA256',hashlib.sha256(path.read_bytes()).hexdigest())
    print('TL12_ABI_ARGUMENTS=PASS REACHABLE_SITES=%d EDGES=6 NEGATIVE=%d STATIC_ONLY'%(len(table),len(table)))
if __name__=='__main__':link['verify_zip'](inspect,sys.argv[1])
