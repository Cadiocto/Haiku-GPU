#!/usr/bin/env python3
"""Count function invocations in a host-only test. No native driver binaries."""
from pathlib import Path
import tempfile, subprocess, os, shutil, re, sys
if not __debug__: raise SystemExit('Python assertions required')
root=Path.cwd()
import csv
out=Path(sys.argv[1]).absolute()
out.mkdir()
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
def run(kind):
  names.clear()
  with tempfile.TemporaryDirectory() as t:
    t=Path(t)
    for d in ('tests','headers','src','experiments/run002'):
        shutil.copytree(root/d,t/d,ignore=shutil.ignore_patterns('evidence','__pycache__'))
    k=t/'experiments/run002/kernel'
    if kind=='prior':
        path='experiments/run002/kernel/NativeGpuMmio.cpp'
        (t/path).write_bytes(subprocess.check_output(['git','show','7b3cef385cb3f4df93056a2829816c3d52894f9f:'+path]))
    for name,lst in metrics.items():
        p=k/(name+'.cpp')
        s=p.read_text()
        for m in lst.split():
            f=(name+'::' if name.startswith('Native') and m!='cfg' else '')+m
            a,=re.findall(r'^[a-zA-Z0-9_]+ '+re.escape(f)+r'\([^;\n]*\)(?: const)?\n\{',s,re.M)
            s=change(s,a,a+'\n    tl16call('+str(len(names))+');')
            names.append(name+'.'+m)
        p.write_text(cproto+s)
    p=k/'RenderTransaction.h'
    a='const auto submitted=owner.submit(client,deadline,start);'
    p.write_text(cproto+change(p.read_text(),a,'tl16mark(0); '+a+' tl16mark(-1);'))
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
    else {
        static unsigned job=0;
        ++job;
        assert(tl16stage==19 && job<=3);
        for (unsigned j=0;j<20;++j) {
            assert(tl16entries[j]==1);
            printf("COUNT16 %u %u",job,j);
            for (auto q:tl16calls[j]) printf(" %u",q);
            puts("");
        }
        memset(tl16calls,0,sizeof(tl16calls)); memset(tl16entries,0,sizeof(tl16entries));
    }
    tl16stage=id;
}
extern "C" void tl16call(int id) {
    if(tl16stage>=0) ++tl16calls[tl16stage][id];
}
""".replace('N_METRICS',str(len(names)))
    a='static unsigned resetRounds;'
    s=change(p.read_text(),a,extra+a)
    p.write_text(s)
    log=out/(kind+'.log')
    with log.open('w') as stream:
        rc=subprocess.run(['bash','tests/run002-m2-live/check.sh'],cwd=t,stdout=stream,stderr=subprocess.STDOUT).returncode
    if rc: raise SystemExit(log.read_text()[-1200:])
    cases=log.read_text().split('M2_LIVE_MODEL ')[1:]
    assert len(cases)==7
    rows=[]
    for case in cases[:4]:
        mode=int(case.split()[0].split('=')[1])
        assert case.split()[1]=='fault=0'
        samples=[list(map(int,x.split()[1:])) for x in case.splitlines() if x.startswith('COUNT16 ')]
        assert len(samples)==60 and len(samples[0])==len(names)+2
        for n,(job,j,*fields) in enumerate(samples):
            assert (job,j)==(1+n//20,n%20)
            rows.append([mode,job,labels[j],*fields])
    with (out/(kind+'.csv')).open('w') as stream:
        writer=csv.writer(stream,lineterminator='\n')
        writer.writerow(['mode','job','span',*names])
        writer.writerows(rows)
    totals={}
    for job in range(1,4):
        for i,name in enumerate(names):
            bymode=[sum(row[3+i] for row in rows if row[:2]==[mode,job]) for mode in sorted(set(r[0] for r in rows))]
            assert len(bymode)==4
            totals[job,name]=(min(bymode),max(bymode))
    return totals

a,b=run('prior'),run('live')
for job in range(1,4):
    print('M2 job',job,'min..max across four boot fixtures')
    for name in names:
        lo,hi=a[job,name]
        x,y=b[job,name]
        if name in ('NativeTranslatedDma.enter','NativeTranslatedDma.leave'):
            assert (lo,hi)==(x,y) and lo>0
        if name=='Platform46d4.raw': assert y<lo
        print(f'{name:39} {lo}..{hi} -> {x}..{y}')
print('PASS 2 x 240 rows, same three boot jobs. Calls can nest. No timing or physical GPU.')
