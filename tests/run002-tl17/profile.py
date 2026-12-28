#!/usr/bin/env python3
"""Measure model calls between the same logical clock samples as Live #115."""
from pathlib import Path
import tempfile, shutil, subprocess, os, sys
if not __debug__: raise SystemExit('Python assertions required')
root=Path.cwd()
here=Path(__file__).resolve().parent
def edit(path,old,new):
    s=path.read_text()
    if s.count(old)!=1: raise RuntimeError(f'{path.name}: anchor count {s.count(old)}')
    path.write_text(s.replace(old,new))
decl='extern "C" void tl17count(int);\nextern "C" void tl17mark(int,unsigned long long);\n'
def declare(p):p.write_text(decl+p.read_text())
with tempfile.TemporaryDirectory() as work:
    t=Path(work)
    for d in ['tests','src','headers','experiments/run002']:
        shutil.copytree(root/d,t/d,ignore=shutil.ignore_patterns('evidence','__pycache__'))
    base=t/'experiments/run002'
    k=base/'kernel'
    panel=t/'tests/run002-panel/panel.cpp'
    m=t/'tests/run002-m2-live'
    edit(panel,'pciLease.check=[](uint64_t e){','pciLease.check=[](uint64_t e){\n        tl17count(0);')
    edit(panel,'status_t get_area_info(area_id id,area_info* out)\n{','status_t get_area_info(area_id id,area_info* out)\n{\n    tl17count(1);')
    panel.write_text('extern "C" __attribute__((visibility("default"))) void tl17count(int);\n'+panel.read_text())
    owner=base/'owner/NativeDisplayOwner.cpp'
    edit(owner,'bool check(uint64_t lease)\n{','bool check(uint64_t lease)\n{\n    tl17count(2);')
    edit(owner,'int32_t screenLocked(uint64_t e,n150_screen_op op,bool recovery)\n{',
         'int32_t screenLocked(uint64_t e,n150_screen_op op,bool recovery)\n{\n    if (op==N150_SCREEN_AUDIT) { tl17count(2); tl17count(3); tl17count(4); }\n    if (op==N150_SCREEN_CHECK) tl17count(recovery ? 3:4);')
    owner.write_text('extern "C" __attribute__((visibility("default"))) void tl17count(int);\n'+owner.read_text())
    p=k/'Platform46d4.cpp'
    declare(p)
    edit(p,'bool raw(uint64_t e)\n{','bool raw(uint64_t e)\n{\n    tl17count(5);')
    p=k/'NativeGpuMmio.cpp'
    declare(p)
    edit(p,'uint32_t cfg(void* v,unsigned off,unsigned size)\n{','uint32_t cfg(void* v,unsigned off,unsigned size)\n{\n    tl17count(6);')
    a='const auto now=uint64_t(system_time());'
    edit(p,'uint64_t NativeGpuMmio::sampleClock()\n{\n\t'+a,'uint64_t NativeGpuMmio::sampleClock()\n{\n\t'+a+' tl17mark(99,now);')
    for j,key in ((2,'d.fVisibleAt=d.fWriteClock;'),(4,'fLoadAt=fWriteClock;')):
        edit(p,key,key+' tl17mark('+str(j)+','+key.split('=')[0]+');')
    a='if (!fWriteStep) fDescriptorAt=fWriteClock;'
    edit(p,a,'if (!fWriteStep) { fDescriptorAt=fWriteClock; tl17mark(3,fDescriptorAt); }')
    p=k/'RenderTransaction.h'
    declare(p)
    for trigger,index in [('if (times) times->prepare=clock.last();',0),('if (times) times->submit=start;',1),('if (times && !i) times->poll=entry;',5)]:
        edit(p,trigger,trigger+'\n    '+('if (!i) ' if index==5 else '')+'tl17mark('+str(index)+',clock.last());')
    p=base/'CopyJob.cpp'
    declare(p)
    a='const auto proved=fPlatform.broker.nowUs(fPlatform.broker.cookie);'
    edit(p,a,a+' tl17mark(6,proved);')
    p=k/'CandidateBootExercise.cpp'
    declare(p)
    a='j.readback=uint64_t(system_time());'
    edit(p,a,a+' tl17mark(7,j.readback);')
    p=t/'tests/run002-vtd-native/flow.cpp'
    code=r"""
struct TL17Stats { unsigned long long counters[7]; };
static TL17Stats total17, sample17, prev17;
static unsigned long long tick17;
static int job17,phase17=-1;
extern "C" void tl17count(int kind) {
    assert(kind>=0 && kind<7);
    ++total17.counters[kind];
}
extern "C" void tl17mark(int tag,unsigned long long tick) {
    if (tag==99) { sample17=total17; tick17=tick; return; }
    assert(tag==phase17+1);
    const bool saved=tag>=2 && tag<=4;
    if (saved) assert(tick==tick17);
    const auto now=saved ? sample17:total17;
    if (!tag) ++job17;
    else {
        printf("TL17_COUNT %d %d",job17,tag);
        for (int i=0;i<7;++i) {
            assert(now.counters[i]>=prev17.counters[i]);
            printf(" %llu",now.counters[i]-prev17.counters[i]);
        }
        puts("");
    }
    prev17=now;
    phase17=tag==7 ? -1:tag;
}
"""
    a='static unsigned resetRounds;'
    edit(p,a,code+a)
    script=m/'check.sh'
    edit(script,'-Wl,--wrap=open,','-Wl,--export-dynamic-symbol=tl17count,--wrap=open,')
    env={k:v for k,v in os.environ.items() if not k.startswith('TL')}
    proc=subprocess.run(['bash','tests/run002-m2-live/check.sh'],cwd=t,env=env,
        stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    if proc.returncode: raise SystemExit(proc.stdout[-1700:])
    cases=proc.stdout.split('M2_LIVE_MODEL ')[1:]
    assert len(cases)==7
    series=[]
    for case in cases[:4]:
        assert case.split()[1]=='fault=0'
        rows=[tuple(map(int,r.split()[1:])) for r in case.splitlines() if r.startswith('TL17_COUNT ')]
        assert [(x[0],x[1]) for x in rows]==[(j,p) for j in (1,2,3) for p in range(1,8)]
        series.append(rows)

    assert len(series)==4
    print('Four profiles on successful Linux jobs. Calls per phase, not time.')
    print('job phase                 PCI.check areaInfo display.check recovery.check normal.check raw cfg')
    names='prepare submit visible descriptor load poll proof readback'.split()
    def bounds(values):
        lo,hi=min(values),max(values)
        return str(lo) if lo==hi else f'{lo}..{hi}'
    for j in range(1,4):
        rows=[[r[2:] for r in state if r[0]==j] for state in series]
        def show(span,values):
            print(f'{j}   {span:21}',*(bounds(x) for x in zip(*values)))
        for i in range(7):
            show(names[i]+'-'+names[i+1],[r[i] for r in rows])
        sums=[[sum(s) for s in zip(*r[1:5])] for r in rows]
        show('submit-poll',sums)
        for r,summed in zip(rows,sums):
            # TL17-A counted 1642 between descriptor and load, 1937 from
            # submit to poll. Keep exact counts, including config reads.
            assert r[3][0]==1218 and r[3][0]<1642,r[3]
            assert summed==[1441,1405,1405,1065,1083,1065,336],summed
    print('PASS 4 x 3 x 7 intervals, 3 negative controls, stock boot and capture checks.')
