"""TL12 independent host-only return matrix. Run at the TL13 candidate tree with --fixed."""
from pathlib import Path
import tempfile, shutil, subprocess as sp, sys, re, collections
if not __debug__ or sys.argv[1:] not in [['--baseline'], ['--fixed']]:
    raise SystemExit('python3 -B return-matrix.py --baseline|--fixed with assertions on')
fixed=sys.argv[1]=='--fixed'
def change(s,a,b):
    if s.count(a)!=1: raise RuntimeError(a)
    return s.replace(a,b)
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    for sub in ('experiments','tests','src','headers'):
        shutil.copytree(sub,root/sub)
    d=root/'tests/run002-vtd-native'
    p=d/'flow.cpp'
    s=change(p.read_text(),'static void checkReturnOrder()',r'''
static unsigned channel=0,point=0;
static bool seen=false;
static void checkBindingReturn() {
    using namespace ringTest;
    if (seen || !point || !ggttClear) return;
    if (point<=7 && ggttClear!=point) return;
    if (point==8 && !(f.active && contexts==2 && drains==2 && f.get<uint32_t>(24)==UINT32_MAX)) return;
    if (point==9 && !(f.active && contexts==2 && !f.get<uint32_t>(24))) return;
    if (point==10 && !(!f.active && drains==3)) return;
    assert(ggttClear==(point<7 ? point:7) && (reg(0x2209c)&0x300)==0x300);
    assert(reg(0x22080)==0x24000 && (reg(0x223a0)&65535)==0x303 && reg(0x22510)==0x100000);
    seen=true;
    switch (channel) {
        case 0: break;
        case 1: reg(0x22080)=windows::address(1); break;
        case 2: reg(0x223a0)=0xb0b; break;
        case 3: reg(0x22510)=1; break;
        case 4: reg(0x2254c)^=0x100; break;
        default: assert(false);
    }
}
static void checkReturnOrder()''')
    s=change(s,'\t\tcheckReturnOrder();','\t\tcheckBindingReturn();\n\t\tcheckReturnOrder();')
    s=change(s,'if (guard11::sample) guard11::verify(rc,proof);',r'''
        if (point) {
            assert(seen && ggttSet==7 && words==4 && loads==publications);
            printf("RETURN12 point=%u channel=%u route=%u initial_stop=%u load=%u pte=%u stopped=%u released=%u result=%u held=%u data=%u sl=%u active=%u panel=%u cleanup=%d first=%s\n",
                point,channel,unsigned(vaTest::path),unsigned(ringTest::initialStop()),loads,ggttClear,
                (reg(0x2209c)>>8)&1,unsigned(f.released),ledger.outcome,unsigned(ledger.outcome==N150_QUARANTINED),
                unsigned(f.dataLive),unsigned(f.slLive),unsigned(f.active),unsigned(panelReturned()),proof.cleanupStatus,n150_failure_name(proof.firstFailure));
            fflush(stdout);
            if (!channel) guard11::verify(rc,proof);
        } else if (guard11::sample) guard11::verify(rc,proof);''')
    p.write_text(s)
    p=d/'tl11-submission.inc'
    s=p.read_text()
    p.write_text(s[:s.index('for (auto route:{vaTest::Inherited')]+'''
    for (point=1;point<=10;++point) for (channel=0;channel<5;++channel)
        for (auto route:{vaTest::Inherited,vaTest::Mixed}) for (auto mode:{Valid,InitialStop}) {
            one(route,mode,4,control);
            for (const auto& fault:faults) if (fault.kind==Deadline) one(route,mode,4,fault);
        }
    '''+s[s.index('printf("PASS TL11'):])
    p=d/'check.sh'
    s=p.read_text()
    p.write_text(s[:s.index('unset TL13_OWNER105')]+'''build_flow production
ulimit -c 0
TL11_SUBMIT=1 "$tmp/flow" > matrix.log 2>&1 || { tail -18 matrix.log; exit 1; }
''')
    sp.run(['bash','tests/run002-vtd-native/check.sh'],cwd=root,check=True)
    records={}; counts=collections.Counter(); bad=[]
    for line in (root/'matrix.log').read_text().splitlines():
        if not line.startswith('RETURN12 '): continue
        print(line)
        o={k:int(v) for k,v in re.findall(r'(\w+)=(\d+)',line)}
        p,c,r,i,l=(o[k] for k in ('point','channel','route','initial_stop','load'))
        key=(p,c,r,i,l)
        assert key not in records and r in (1,2) and l in (0,1) and i in (0,1)
        records[key]=line
        retained=o['held'] and o['stopped'] and not o['released'] and o['sl'] and o['data'] and not o['panel'] and o['result']!=3
        released=not o['held'] and o['released'] and o['stopped']==i and o['panel'] and o['pte']==7 and not o['data'] and not o['sl'] and ((o['result']==3)==bool(l))
        label=('control' if not c else 'retained' if retained else 'false_pass' if released and l else 'unsafe_cancel' if released else 'other')
        counts[label]+=1
        if not c:
            ok=released
        elif fixed:
            ok=retained and o['pte']==min(7,p)
        else:
            ok=retained if (p<=7 and c in (3,4)) else released
        if not ok: bad.append(line)
    print('TOTAL',len(records),dict(counts),'unexpected',len(bad))
    if bad: print(*bad[:4],sep='\n')
    assert len(records)==400 and not bad
