#!/usr/bin/env python3
"""RenkuOS N150 TL15. Run from repository root on Linux. Host model only.
observe records a baseline, strict checks the acceptance conditions.
Changes only a temporary copy of the test peripheral. No Haiku binary is run.
"""
import argparse, os, re, subprocess, tempfile
from pathlib import Path
if not __debug__: raise SystemExit("use Python without -O")
p = argparse.ArgumentParser()
p.add_argument('mode', choices=['observe','strict'])
p.add_argument('--log', type=Path)
opts = p.parse_args()
h = Path('tests/run002-vtd-native')
src = (h/'flow.cpp').read_text()
cases = [('normal', 0, 0), ('cat_persistent', 1, 7)]
for r in (1,2):
    for name,val in [('cat',7),('unreadable',0xffffffff)]:
        cases.append((f'{name}_ack{r}',1+r,val))
for pos,label in enumerate(['first_pte','sq0','sq1','sq2','sq3','load','posted'],4):
    for name,val in [('cat',4),('request',1),('unreadable',0xffffffff),('ready',2)]:
        cases.append((f'{name}_{label}',pos,val))
def add(needle, text):
    global src
    assert src.count(needle) == 1, needle
    src = src.replace(needle,text+'\n'+needle)
add('static unsigned resetRounds;', '''
struct TL15Case { const char* label; unsigned point, raw; };
static const TL15Case matrix[] = {
''' + ''.join('    {"%s",%u,0x%xu},\n'%x for x in cases) + '''
};
static TL15Case run15{};
static unsigned sampled15=0, atWords15=0, atLoad15=0, atPte15=0;
''')
add('int64_t system_time() {', 'static void sample15();')
add('guard11::tick();', 'sample15();')
add('#include "tl14-gt.inc"',r'''
static void sample15() {
    using namespace ringTest;
    const auto at=run15.point;
    if (!at) return;
    if (at<=3) {
        // Completion poll reads GDRST, asks the clock, then samples CTL.
        // On the next clock callback the transient reading is over.
        if (resetRounds!=(at==3 ? 2u:1u) || reg(0x941c) || sampled15>=2) return;
        if (++sampled15==1) {
            assert(reg(0x220d0)==3);
            reg(0x220d0)=run15.raw;
        } else if (at!=1) {
            assert(reg(0x220d0)==run15.raw);
            reg(0x220d0)=3;
        }
        return;
    }
    if (sampled15) return;
    if (at==4) {
        if (!f.active || (reg(0x2209c)&0x100)) return;
        assert(ggttSet==0);
    } else if (at==10) {
        if (!reg(0x22550)) return;
        assert(reg(0x22550)==1 && words==4);
    } else {
        if (!guard11::inside || guard11::port!=guard11::ports[at-5]) return;
        assert(ggttSet==7 && words==at-5 && !loads && !reg(0x22550));
    }
    assert(resetRounds==2 && !reg(0x220d0));
    atWords15=words; atLoad15=reg(0x22550); atPte15=ggttSet;
    reg(0x220d0)=run15.raw;
    ++sampled15;
}
''')
add('const bool revoked=transition==RevokeStop || transition==RevokeClock;',r'''
        if (getenv("TL15_RESET")) {
            printf("TL15 %s ctl=%08x final=%08x samples=%u at=%u/%u/%u rounds=%u mode=%u words=%u loads=%u verified=%u pte=%u/%u released=%u held=%u outcome=%u\n",
                run15.label,run15.raw,reg(0x220d0),sampled15,atPte15,atWords15,atLoad15,
                resetRounds,switchWrites,words,loads,ledger.verified,ggttSet,ggttClear,
                unsigned(f.released),unsigned(f.dataLive && f.slLive),ledger.outcome);
            assert(bool(sampled15)==bool(run15.point) && loads<=1 && publications<=loads);
            panelClose(ledger.outcome==N150_QUARANTINED);
            return true;
        }''')
add('if (getenv("TL14_OWNER107")) {','''
        if (getenv("TL15_RESET")) {
            owner107=true;entryCursor=0x7007;
            for (const auto& test15:matrix) {
                run15=test15;
                one(LegacyValid,SwitchNormal,nullptr,0);
            }
            return 0;
        }''')
run=(h/'check.sh').read_text().split('unset TL13_OWNER105')[0]
assert run.count('"$h/flow.cpp"')==1
run=run.replace('"$h/flow.cpp"','"$AUX/flow15.cpp"')
run+='build_flow production\nTL15_RESET=1 TL13_OWNER105=1 "$tmp/flow" >"$AUX/results.log"\n'
with tempfile.TemporaryDirectory() as t:
    temp=Path(t)
    (temp/'flow15.cpp').write_text(src)
    env={k:v for k,v in os.environ.items() if not re.match('^TL[0-9]',k)}
    proc=subprocess.run(['bash','-c',run],env=dict(env,AUX=t))
    log=temp/'results.log'
    if log.exists() and opts.log: opts.log.write_bytes(log.read_bytes())
    if proc.returncode:
        if log.exists(): print(log.read_text()[-2000:])
        raise SystemExit(proc.returncode)
    records=log.read_text().split('TL13_CASE ')[1:]
    assert len(records)==len(cases)
    bad=positives=0
    for (name,point,raw),rec in zip(cases,records):
        line,=[l for l in rec.splitlines() if l.startswith('TL15 ')]
        assert line.startswith('TL15 '+name+' ')
        x=dict(kv.split('=') for kv in line.split()[2:])
        state=re.search(r'candidate_execution=(\w+)',rec)[1]
        control=not point or raw==2
        if control:
            positives+=1
            ok=state=='HARDWARE_PASSED' and x['loads']=='1' and x['verified']=='3' and x['pte']=='7/7' and x['released']=='1'
        else:
            ok=state=='QUARANTINED' and x['released']=='0' and x['held']=='1' and x['verified']=='0'
            if point<=3:
                ok &= x['rounds']==('2' if point==3 else '1') and x['mode']=='0'
            if point<=4: ok &= x['pte']=='0/0'
            if point>=5: ok &= x['pte']=='7/0'
            ok &= int(x['words'])==max(0,min(point-5,4)) and int(x['loads'])==int(point==10)
        print('OK' if ok else 'FAIL',line,state,flush=True)
        bad+=int(not ok)
    print(f'HOST MODEL ONLY total={len(cases)} positive_controls={positives} negative={len(cases)-positives} failed={bad}')
    if opts.mode=='strict' and bad: raise SystemExit(1)
