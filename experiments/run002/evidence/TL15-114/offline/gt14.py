#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Disassembly checks specific to the TL15 GT and RESET_CTL changes. Never load a target DSO."""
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

C='n150_copy::NativeCachePolicy::'


def matches(g,op,pattern,scope=None):
    rows=g.find(op,pattern,scope)
    need(rows,(g.fn,op,pattern))
    return rows


def word(g,rd,base):
    # Current and inherited errors can share an epilogue or have separate paths.
    slots=lambda off:rf'DWORD PTR \[\w+\+{hex(base+off)}\]'
    raw=matches(g,'mov',slots(8)+r',\w+')
    seen=unique(g,'or',slots(12)+r',\w+')
    good=unique(g,'mov',slots(0)+',0x1')
    bad=unique(g,'mov',slots(0)+',0x4')
    sites=[rd,seen,good,bad]+raw
    for save in raw:
        g.dominate(g.first,save,rd)
        reg=g.rows[save][1].split(',')[1]
        low={'eax':'al','edx':'dl','ecx':'cl'}.get(reg,reg[:-1]+'b')
        until=g.step(save,seen)
        minus=one(g.find('cmp',reg+',0xffffffff',until),'GT unreadable')
        valid=one([q for q in until if g.rows[q][0] in ('and','test') and
                   g.rows[q][1] in (reg+',0x1',low+',0x1')],'GT valid')
        flag=valid
        while g.rows[g.next[flag]][0]=='mov': flag=g.next[flag]
        sites+=[minus,g.guard(minus,'jne',seen),valid,flag,g.guard(flag,'je',seen)]
        need(g.path(g.edges[g.next[minus]][0],bad),'unknown store')
    phases=matches(g,'mov',slots(4)+r',.+')
    split=b'KERNEL_BASE\0' not in g.m.raw and not g.fn.startswith(F)
    need(len(phases)==len(raw)==(2 if split else 1),'GT raw paths')
    sites+=phases+[unique(g,'mov',slots(0)+r',[a-z]\w*')]
    prev=unique(g,'mov',r'\w+,'+slots(0))
    reg=g.rows[prev][1].split(',')[0]
    cmp=one(g.find('cmp',reg+',0x1',g.step(prev,raw[0])),'first GT failure')
    return sites+[prev,cmp,g.guard(cmp,'jbe',seen)]


def reset(g):
    # Confirm the sample function shared by both GDRST completions.
    # Choose the emitted read helper, and follow its value to all exits.
    addr=unique(g,'mov','esi,0x220d0')
    domain=unique(g,'mov','esi,0x941c')
    rd,dr=g.calls(P+'read')
    g.dominate(g.first,dr,rd,addr,domain)
    slots=lambda k: unique(g,'mov',rf'DWORD PTR \[r8\+0x228\],{hex(k)}')
    clean,cat,foreign,unknown,unstable,conflict=map(slots,(1,2,3,4,6,7))
    minus=unique(g,'cmp','eax,0xffffffff')
    error=unique(g,'test','al,0x4')
    sticky=unique(g,'cmp','ecx,0x1')
    s=[rd,dr,addr,domain,clean,cat,foreign,unknown,unstable,conflict,
       sticky,g.guard(sticky,'jbe',clean),minus,g.guard(minus,'jne',clean),
       error,g.guard(error,'je',clean)]
    need(g.edges[g.next[minus]][0]==unknown and g.edges[g.next[error]][0]==cat,
         'wrong unreadable or CAT classification')
    inv=unique(g,'not','esi')
    bit=unique(g,'and','esi,0x1')
    if b'KERNEL_BASE\0' in g.m.raw:
        owner=unique(g,'movzx',r'r10d,BYTE PTR \[r8\+0x39b\]')
        gate=unique(g,'or','r10b,sil')
    else:
        owner=unique(g,'mov','r10d,esi')
        gate=unique(g,'or',r'r10b,BYTE PTR \[r8\+0x39b\]')
    need(g.edges[g.next[gate]][0]==foreign,'foreign REQUEST')
    seen=unique(g,'or',r'DWORD PTR \[r8\+0x234\],edx')
    s.extend([inv,bit,owner,gate,g.guard(gate,'jne',clean),seen])
    g.dominate(g.first,dr,inv,bit,owner,gate,clean,seen)
    for off in ('39b','39c','39d'):
        controls=matches(g,'mov',rf'BYTE PTR \[r8\+0x{off}\],0x0')
        need(len(controls)==(2 if off=='39d' and b'KERNEL_BASE\0' in g.m.raw else 1),'reset controls')
        s+=controls
    for off in ('39d','39e'):
        watch=unique(g,'cmp',rf'BYTE PTR \[r8\+0x{off}\],0x0')
        s.extend([watch,g.guard(watch,'je',unstable)])
    flag=unique(g,'cmp',r'BYTE PTR \[r8\+0x39c\],0x0')
    local=unique(g,'cmp','eax,0x4')
    test=g.next[dr]
    need(g.rows[test][:2]==('test','eax,eax'),'pending GDRST')
    s.extend([test,g.guard(test,'jne',conflict),flag,g.guard(flag,'jne',local),local,
              g.guard(local,'jne',conflict)])
    for k,n in ((0x22c,6),(0x230,5)):
        words=matches(g,'mov',rf'DWORD PTR \[r8\+{hex(k)}\],.+')
        need(len(words)==n,'CTL raw and phase')
        s+=words
    return s


def park(g):
    addr=unique(g,'mov','esi,0xcec4')
    rd=one((p for p in g.calls(P+'read') if g.path(addr,p,local=True)), 'park GT read')
    ack=unique(g,'mov','esi,0x130044')
    render=unique(g,'mov','esi,0xd84')
    phase=unique(g,'mov',r'\w+,DWORD PTR \[\w+\+0x220\]')
    g.dominate(g.first,rd,addr,ack,render)
    calls=g.calls(P+'resetState')
    need(len(calls)==2,'power samples RESET_CTL even on GT failure')
    guc=unique(g,'mov','esi,0xc000')
    check=one((s for s in calls if g.path(s,guc)),'successful reset sample')
    return [ack,render,addr,phase,guc,g.checked(check,guc)]+calls+word(g,rd,0x210)


def control(g,close):
    gt=unique(g,'mov',r'\w+,DWORD PTR \[\w+\+0xec4\]')
    ctl=unique(g,'mov',r'\w+,DWORD PTR \[\w+\+0xd0\]')
    domain=unique(g,'mov',r'\w+,DWORD PTR \[\w+\+0x41c\]')
    seen=unique(g,'or',r'DWORD PTR \[\w+\+0x94\],\w+')
    kind=lambda k: unique(g,'mov',r'DWORD PTR \[\w+\+0x88\],'+hex(k))
    p=[kind(i) for i in (1,2,3,4)]
    g.dominate(g.first,domain,gt,ctl,seen,p[0])
    path=g.step(ctl,domain)
    reg=g.rows[ctl][1].split(',')[0]
    low='al' if reg=='eax' else 'bl' if reg=='ebx' else reg[:-1]+'b'
    minus=one(g.find('cmp',reg+',0xffffffff',path),'CTL unreadable')
    cat=one(g.find('test',low+',0x4',path),'CAT')
    foreign=one(g.find('test',low+',0x1',path),'REQUEST')
    checks=[minus,g.guard(minus,'jne',domain),cat,g.guard(cat,'je',domain),
            foreign,g.guard(foreign,'je',domain)]
    for test,dst in ((minus,p[3]),(cat,p[1]),(foreign,p[2])):
        need(g.path(test,dst) and not g.path(dst,domain),'CTL fault exit')
    suffix=([unique(g,'movabs',r'\w+,0x1200000007')]+
            matches(g,'movabs',r'\w+,0x1200000005') if close else [kind(5),kind(7)])
    need(len(suffix)==(3 if close and b'KERNEL_BASE\0' not in g.m.raw else 2),'domain and unavailable flags')
    test=g.next[domain]
    reg=g.rows[domain][1].split(',')[0]
    need(g.rows[test][:2]==('test',reg+','+reg),'GDRST must be zero')
    g.guard(test,'jne',suffix[0] if close else suffix[1])
    raw=matches(g,'mov',r'DWORD PTR \[\w+\+0x90\],.+')
    phases=matches(g,'mov',r'DWORD PTR \[\w+\+0x8c\],.+')
    need(len(raw)==(7 if close and b'KERNEL_BASE\0' not in g.m.raw else 6),'CTL raw paths')
    need(len(phases)==(4 if close else 6),'CTL phases')
    sites=[ctl,domain,seen,test,g.next[test]]+checks+p+suffix+raw+phases+word(g,gt,0x70)
    if not close:
        for off in (0x520,0x510,0x278):
            at=unique(g,'mov',rf'\w+,QWORD PTR \[\w+\+{hex(off)}\]')
            g.dominate(g.first,ctl,at)
            sites.append(at)
        reasons=matches(g,'mov',r'\w+,0x21')
        need(len(reasons)==5,'GT reasons')
        sites+=reasons
        sites+=matches(g,'sbb','edx,edx')+matches(g,'add','edx,0x16')
        sites+=matches(g,'mov',r'DWORD PTR \[\w+\+0x448\],edx')
    else:
        ack=unique(g,'mov','edx,0x130044')
        render=unique(g,'mov','edx,0xd84')
        masks=matches(g,'and',r'\w+,0x8001')
        need(len(masks)==2,'ACK masks')
        g.dominate(g.first,gt,ack,render,*masks)
        for mask in masks:
            cmp=g.next[mask]
            need(g.rows[cmp][0]=='cmp' and g.rows[cmp][1].endswith(',0x1' if mask==masks[0] else ',r12d'),'expected ACK')
            sites.extend([cmp,g.guard(cmp,'je',gt)])
        marks=[unique(g,'mov',rf'BYTE PTR \[\w+\+{k}\],0x1') for k in ('0x84','0x98')]
        g.dominate(g.first,marks[1],domain,marks[0])
        write=call(g,F+'writeRegister')
        release=unique(g,'mov','ecx,0x10000')
        g.step(marks[1],release)
        g.step(release,write)
        sites+=masks+marks+[ack,render,write,release]
    return sites


def sample(g):
    return control(g,False)


def power(g):
    return control(g,True)


def posted(g):
    checks=g.calls(G+'gtClean')
    need(len(checks)==3,'posting checks')
    first,second,third=sorted(checks,key=lambda x: sum(bool(g.path(p,x)) for p in checks if x!=p))
    live=one((p for p in g.calls(G+'live') if g.path(first,p,local=True)
              and g.path(p,second,local=True)), 'live between posting checks')
    leave=one(g.find('call',r'QWORD PTR \[\w+\+0x60\]',g.path(second,third)), 'leave')
    again=one((p for p in g.calls(G+'live') if g.path(leave,p,local=True)
               and g.path(p,third,local=True)), 'live after leave')
    g.dominate(g.first,second,first,live)
    g.dominate(second,third,leave,again)
    saved=one(g.find('mov',r'\w+,eax',g.step(second,leave)),'saved posting result')
    reg=g.rows[saved][1].split(',')[0]
    low=reg[:-1]+'b' if reg.startswith('r') else {'ebx':'bl','edi':'dil','esi':'sil'}[reg]
    test=one(g.find('test',low+','+low,g.step(leave,again)),'posting result after leave')
    ok=unique(g,'mov',r'DWORD PTR \[\w+\+0x454\],0x1')
    g.dominate(second,third,saved,test)
    return [first,g.checked(first,live),live,g.checked(live,second),second,saved,leave,
            test,g.guard(test,'jne',again),again,g.checked(again,third),third,g.checked(third,ok),ok]


def release(g):
    client,wake,drop=[call(g,k) for k in (G+'closeDevice',F+'release',G+'dropGt')]
    cache=unique(g,'call',r'.+NativeCachePolicy::close.+')
    closed=unique(g,'cmp',r'BYTE PTR \[\w+\+0x6223\],0x0')
    latched=unique(g,'sete',r'BYTE PTR \[\w+\+0x6223\]')
    g.dominate(g.first,drop,closed,cache,wake)
    g.dominate(client,cache,latched)
    sites=[client,cache,wake,drop,closed,latched,g.guard(closed,'je',client)]
    for src,dst in ((client,cache),(cache,wake),(wake,drop)):
        test=one(g.find('test','eax,eax',g.step(src,dst)),'close status')
        j=g.prev[one(g.find('jne',r'.+',g.step(test,dst)),'close branch')]
        sites.extend([test,g.guard(j,'je',dst)])
    for off in (0x4c8,0x6218,0x9d0,0x9d8,0x9e8):
        pc=one(g.find('mov',rf'\w+,QWORD PTR \[\w+\+{hex(off)}\]',g.path(g.first if off==0x4c8 else cache,wake)),
               ('image, epoch, BCS, domain, GT',hex(off)))
        g.dominate(g.first,wake,pc)
        sites.append(pc)
    return sites


def wake_order(g):
    calls=g.calls(F+'step')
    need(len(calls)==2,'power releases')
    a,b=calls
    if not g.path(a,b): a,b=b,a
    ack=one((pc for pc in g.calls(F+'ack') if g.path(b,pc,local=True)),'after second release')
    g.dominate(g.first,ack,a,b)
    sites=[a,b,ack]
    for start,pc,dst in ((g.first,a,b),(a,b,ack)):
        path=g.step(start,pc) if start!=g.first else g.path(start,pc)[-12:]
        sites.append(one(g.find('xor','edx,edx',path),'release bit'))
        sites.append(one(g.find('mov' if pc==a else 'xor','esi,0x1' if pc==a else 'esi,esi',path),'release index'))
        test=one(g.find('test','al,al',g.step(pc,dst)),'step result')
        sites.extend([test,g.guard(test,'jne',dst)])
    return sites


def close(g):
    p=unique(g,'lea',r'r9,\[\w+\+0x508\]')
    target=unique(g,'lea',r'rsi,\[\w+\+0x22000\]')
    ro=unique(g,'mov','r8d,0x10')
    mapcall=one((s for s in g.pcs if g.rows[s][0]=='call' and 'map_physical_memory' in g.rows[s][1]),'BCS0 watch')
    g.dominate(g.first,mapcall,target,p,ro)
    at=unique(g,'mov',r'DWORD PTR \[\w+\+0x518\],eax')
    ptr=unique(g,'cmp',r'QWORD PTR \[\w+\+0x508\],0x0')
    checks=g.calls(G+'gtClean')
    need(len(checks)==2,'close guards')
    guard=one((p for p in checks if g.path(ptr,p)), 'watch guard')
    done=one((p for p in g.find('mov',r'BYTE PTR \[\w+\+0x3c0\],0x1') if g.path(guard,p,local=True)),'client closed')
    g.dominate(g.first,guard,ptr,mapcall,at)
    marks=matches(g,'mov','esi,0x12')
    need(len(marks)==2,'two close phases')
    return [p,target,ro,mapcall,at,ptr,done,g.checked(guard,done)]+marks+checks


def drop(g):
    sites=[]
    for area,ptr in ((0x518,0x508),(0x51c,0x510),(0x528,0x520)):
        reset=unique(g,'mov',rf'DWORD PTR \[\w+\+{hex(area)}\],0xffffffff')
        clear=unique(g,'mov',rf'QWORD PTR \[\w+\+{hex(ptr)}\],0x0')
        access=unique(g,'mov',rf'edi,DWORD PTR \[\w+\+{hex(area)}\]')
        g.dominate(g.first,clear,access,reset)
        sites.extend([reset,access,clear])
    need(len([p for p in g.pcs if g.rows[p][0]=='call' and 'delete_area' in g.rows[p][1]])==3,
         'three read-only mappings')
    return sites


def cache_recovery(g):
    q=call(g,C+'quiesce')
    r=call(g,C+'restoreTables')
    held=unique(g,'mov',r'rax,QWORD PTR \[\w+\+0x88\]')
    resume=unique(g,'mov',r'rax,QWORD PTR \[\w+\+0x90\]')
    check=one(g.find('call','rax',g.step(held,r) if g.path(held,r,local=True) else g.path(held,r)),
              'park held')
    end=unique(g,'mov',r'WORD PTR \[\w+\+0x2ad\],ax')
    release=one(g.find('call','rax',g.path(resume,end)),'resume')
    g.dominate(q,r,held,check)
    return [q,r,held,check,resume,release,end,g.checked(q,held),g.checked(check,r),
            g.checked(r,resume),g.checked(release,end)]


def cache_close(g):
    r=call(g,C+'recover')
    enter=one(g.find('call','rax',g.path(g.first,r)),'cache enter')
    leave=unique(g,'call',r'QWORD PTR \[\w+\+0xd8\]')
    test=unique(g,'and','eax,r12d')
    lost=unique(g,'mov',r'BYTE PTR \[\w+\+0x2b0\],al')
    g.dominate(g.first,lost,enter,r,leave,test)
    return [enter,g.checked(enter,r),r,leave,test,lost]


def verdict(g):
    base=unique(g,'add',r'\w+,0x7fe06')
    extra=g.prev[base]
    mask=g.rows[base][1].split(',')[0]
    need(g.rows[extra][:2]==('and',mask+',0x1f8'),'cold stages')
    cur=g.next[base]
    checks=[extra,base]
    failures=[]
    def take(op,pattern,address=None):
        nonlocal cur
        code,args,rip=g.rows[cur]
        need(code==op and re.fullmatch(pattern,args) and (address is None or rip==address),
             ('terminal field',hex(cur),op,pattern,g.rows[cur]))
        if op in ('je','jne'):
            failures.append(g.edges[cur][0])
        checks.append(cur)
        cur=g.next[cur]
        return args
    gt=g.rows[cur][2]
    need(gt is not None,'missing GT ACK')
    gt-=20
    def fields(at,ack):
        take('cmp',r'BYTE PTR \[rip.+\],0x0',at+ack)
        take('je',r'.+')
        take('cmp',r'DWORD PTR \[rip.+\],0x1',at)
        take('jne',r'.+')
        take('cmp',r'DWORD PTR \[rip.+\],0x12',at+4)
        take('jne',r'.+')
    def load(at):
        return take('mov',r'\w+,DWORD PTR \[rip.+\]',at).split(',')[0]
    def coverage(at):
        dst=load(at+12)
        take('and',dst+','+mask)
        take('cmp',mask+','+dst)
        take('jne',r'.+')
    fields(gt,20)
    coverage(gt)
    ctl=gt+24
    fields(ctl,16)
    a=load(gt+8)
    b=load(ctl+8)
    need(a!=b and mask not in (a,b),'register overlap')
    take('and',a+',0x1')
    take('and',b+',0x5')
    take('or',a+','+b)
    take('jne',r'.+')
    coverage(ctl)
    need(len(set(failures))==1,'common terminal refusal')
    return checks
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
    sites=sorted(set(check(g)))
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
    for elf,name,test in ((p,P+'resetState',reset),(p,P+'powerState',park),(m,G+'gtClean',sample),
                          (m,F+'step',power),(m,S+'stop',release),
                          (m,G+'reg',posted),(m,'(anonymous namespace)::launch',verdict)):
        count+=verify(elf,name,test)
    for name,test in ((F+'release',wake_order),(G+'closeDevice',close),(G+'dropGt',drop)):
        count+=verify(m,name,test)
    if not a.fixture:
        count+=verify(m,C+'recover',cache_recovery)
        count+=verify(m,C+'close',cache_close)
    for name,n in [('sampleEngine',3),('firmwareIdle',1),('markRetired',2),('returnProof',1),
                   ('publicationIntact',1),('closeDevice',2),('releaseReady',1),('ioWrite',2),('ioInvalidate',2),('bcsWrite',1),('reg',3)]:
        calls=Flow(m,G+name).calls(G+'gtClean')
        need(len(calls)==n,(name,calls))
        print('GT_CALL',name,*map(hex,calls))
    print('GT15_STATIC=PASS','HOST_FIXTURE' if a.fixture else 'NATIVE_ELF',
          'mutations='+str(count),'NO_TARGET_EXECUTION NO_HARDWARE')

if __name__=='__main__':
    main()
