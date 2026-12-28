#!/usr/bin/env python3
"""Count function invocations in a host-only test. No native driver binaries."""
from pathlib import Path
import tempfile, subprocess, os, shutil, re, sys
if not __debug__: raise SystemExit('Python assertions required')
root=Path.cwd()
out=Path(__file__).resolve().parent
def change(s,a,b):
    if s.count(a)!=1: raise ValueError(f'not a unique source anchor: {a}')
    return s.replace(a,b)
labels=['entry','dispatch_start','visibility','publish']
for op in ['port1_low','port1_high','port0_low','port0_high','load']:
    labels.extend([op+'_before',op+'_write',op+'_after'])
labels+=['exit']
metrics={
'NativeGpuMmio':'live cfg shadowIntact checkSubmission publicationIntact reg',
'NativeCopySession':'live',
'NativeCachePolicy':'live read32',
'NativeForcewake':'held readRegister',
'NativeTranslatedDma':'verify enter leave',
'NativeEnginePark':'read held',
'Platform46d4':'raw',
'CandidateVendorProfile':'holdsWindow neighbours'}
names=[]
cproto='extern "C" void tl16mark(int);\nextern "C" void tl16call(int);\n'
def run():
  with tempfile.TemporaryDirectory() as t:
    t=Path(t)
    for d in ('tests','headers','src','experiments/run002'):
        shutil.copytree(root/d,t/d,ignore=shutil.ignore_patterns('evidence','__pycache__'))
    k=t/'experiments/run002/kernel'
    for name,lst in metrics.items():
        p=k/(name+'.cpp')
        s=p.read_text()
        for m in lst.split():
            f=(name+'::' if name.startswith('Native') and m!='cfg' else '')+m
            a,=re.findall(r'^[a-zA-Z0-9_]+ '+re.escape(f)+r'\([^;\n]*\)(?: const)?\n\{',s,re.M)
            s=change(s,a,a+'\n    tl16call('+str(len(names))+');')
            names.append(name+'.'+m)
        p.write_text(cproto+s)
    p=k/'CandidateBootExercise.cpp'
    a='r=owner.submit(client,start+90000,start);'
    p.write_text(cproto+change(p.read_text(),a,'tl16mark(0);\n    '+a+'\n    tl16mark(-1);'))
    p=k.parent/'BcsDispatch.cpp'
    s=change(p.read_text(),'const uint64_t start = broker.nowUs','tl16mark(1);\n    const uint64_t start = broker.nowUs')
    s=change(s,'!broker.makeVisible(broker.cookie) || !allowed()', '!(tl16mark(2),broker.makeVisible(broker.cookie)) || !(tl16mark(3),allowed())')
    a='if (!allowed())\n\t\t\tbreak;'
    assert s.count(a)==2
    s=s.replace(a,'tl16mark(4+i*3);\n\t\t'+a,1)
    a='if (!broker.write32(broker.cookie, registers[i], values[i])) break;'
    s=change(s,a,'tl16mark(5+i*3);\n\t\t'+a+'\n\t\ttl16mark(6+i*3);')
    s=change(s,'result.state = BcsDispatchState::Published;', 'tl16mark(19);\n            result.state = BcsDispatchState::Published;')
    p.write_text(cproto+s)
    p=t/'tests/run002-vtd-native/flow.cpp'
    extra=r"""
static int tl16stage=-1;
static unsigned tl16calls[20][N_METRICS],tl16entries[20];
extern "C" void tl16mark(int id) {
    assert(id>=-1 && id<20);
    if(id>=0) { assert(id==tl16stage+1); ++tl16entries[id]; }
    tl16stage=id;
}
extern "C" void tl16call(int id) {
    if(tl16stage>=0) ++tl16calls[tl16stage][id];
}
""".replace('N_METRICS',str(len(names)))
    a='static unsigned resetRounds;'
    s=change(p.read_text(),a,extra+a)
    a='if (getenv("TL14_GT")) {'
    s=change(s,a,'''if (getenv("TL16_COUNT")) {
            owner107=true;entryCursor=0x7007;
            for (auto v:{LegacyValid,InitialStop,LegacyCleared,InitialStopCleared})
                one(v,SwitchNormal,nullptr,0);
            assert(count==4);
            return 0;
        }
        '''+a)
    a='const bool revoked=transition==RevokeStop || transition==RevokeClock;'
    s=change(s,a,r'''if (getenv("TL16_COUNT")) {
            assert(!rc && ledger.outcome==N150_HARDWARE_PASSED && ledger.submitted==3 && ledger.verified==3);
            assert(loads==1 && words==4 && ggttSet==7 && ggttClear==7 && f.released && !f.dataLive && !f.slLive);
            assert(resetRounds==2 && switchWrites==1 && tl16stage==-1);
            for (unsigned j=0;j<20;++j) {
                assert(tl16entries[j]==1);
                printf("COUNT16 %u %u",unsigned(trial),j);
                for (auto q:tl16calls[j]) printf(" %u",q);
                printf("\n");
            }
        }
        '''+a)
    p.write_text(s)
    body=(t/'tests/run002-vtd-native/check.sh').read_text().split('unset TL13_OWNER105')[0]
    body+='build_flow production\nTL16_COUNT=1 TL13_OWNER105=1 "$tmp/flow" >results.log\n'
    env={k:v for k,v in os.environ.items() if not k.startswith('TL')}
    proc=subprocess.run(['bash','-c',body],cwd=t,env=env)
    file=t/'results.log'
    if proc.returncode:
        if file.exists(): print(file.read_text()[-1150:],file=sys.stderr)
        raise SystemExit(proc.returncode)
    lines=file.read_text().splitlines()
    cases={}
    for line in lines:
        if not line.startswith('COUNT16 '): continue
        case,i,*values=map(int,line.split()[1:])
        assert len(values)==len(names) and i==len(cases.setdefault(case,[]))
        cases[case].append(values)
    assert len(cases)==4 and all(len(c)==20 for c in cases.values())
    output=['trial,phase,'+','.join(names)]
    for case,rows in cases.items():
        sums=dict(zip(names,map(sum,zip(*rows))))
        assert sums['NativeGpuMmio.reg']==5 and sums['NativeCachePolicy.read32']==12*sums['NativeCachePolicy.live']
        print('HOST ONLY',case,*(f'{k}={v}' for k,v in sums.items()))
        for label,values in zip(labels,rows): output.append(f'{case},{label},'+','.join(map(str,values)))
    (out/'counts.csv').write_text('\n'.join(output)+'\n')
    print('PASS 4 joined Linux model sessions. 20 phase bins per session. No device timing.')
run()
