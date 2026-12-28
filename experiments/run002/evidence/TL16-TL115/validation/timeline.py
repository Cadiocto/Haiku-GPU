#!/usr/bin/env python3
"""From Live #115 checkout. Arguments are stock Linux host log, TL16-J classifier path."""
from pathlib import Path
import runpy, sys, re, collections
if not __debug__: raise RuntimeError('Assertions required')
latest=runpy.run_path(sys.argv[2])
stock=runpy.run_path('tests/run002-m2-live/capture.py')
build=stock['build']
def verify(bundle):
    return latest['validate_session_bundle'](*bundle,m2=True,expected_build=build)
def set_field(line,name,value):
    updated,n=re.subn(r'(?<= )'+name+r'=[^ \n]+',name+'='+str(value),line)
    assert n==1 and updated!=line
    return updated
def rejected(fn,*a):
    try:
        fn(*a)
    except ValueError:
        return True
    return False
def parse(x):return dict(q.split('=',1) for q in x.split())
checks=collections.Counter()
controls=0
for case in stock['cases']:
    good=' fault=0' in case.splitlines()[0]
    bundle=stock['capture'](case)
    report,early,route,log=bundle
    assert verify(bundle)==('HARDWARE_PASSED' if good else 'FAILED')
    if not good: continue
    controls+=1
    rows=[line for line in report.splitlines(True) if line.startswith(('candidate_m2_v1=','m2_job='))]
    assert len(rows)==4
    def check(i,field,value,key,compare=False):
        changed=set_field(rows[i],field,value)
        other=(report.replace(rows[i],changed),early,route,log)
        if compare: assert stock['validate'](other)=='HARDWARE_PASSED'
        assert rejected(verify,other), (i,field,value,key)
        checks[key]+=1
    for name in ('attempted','submitted','proved','verified','pixels'):
        for bad in (0,1,2,4): check(0,name,bad,'counters')
    for i in [1,2,3]:
        for tag in (0,1,2,3,4,2046,2047):
            if tag!=i: check(i,'tag',tag,'tags',i==3 and tag in (4,2046))
        for status in range(14):
            if status!=8: check(i,'status',status,'status')
        data=parse(rows[i])
        keys='start_us prepare_us submit_us visible_us descriptor_us load_us poll_us proof_us readback_us return_us'.split()
        for a,b in zip(keys,keys[1:]):
            check(i,b,int(data[a])-1,'time_reversal')
        check(i,'return_us',1<<63,'time_max')
        if i>1: check(i,'start_us',int(parse(rows[i-1])['return_us'])-1,'overlap')
    check(3,'prepare_us',parse(rows[3])['start_us'],'prepare_mismatch',True)
    check(3,'submit_us',parse(rows[3])['prepare_us'],'submit_mismatch')
    check(3,'poll_us',parse(rows[3])['load_us'],'poll_mismatch')
    check(3,'proof_us',parse(rows[3])['poll_us'],'proof_mismatch')
    for src,dst in [('restored=7','restored=6'),('load=3 restored','load=4 restored')]:
        assert src in route and src in log
        for r,l in [(route.replace(src,dst),log),(route,log.replace(src,dst)),(route.replace(src,dst),log.replace(src,dst))]:
            assert rejected(verify,(report,early,r,l))
            checks['route_or_log']+=1
    for i in [1,2,3]:
        for duration in [0,1,89999,90000,90001]:
            # Exercise the receipt parser alone with a synthetic monotone clock.
            # No production records, projected timing or real session data.
            synthetic=[rows[0].strip()]
            for j in [1,2,3]:
                t=200000*j
                delta=duration if i==j else 5
                stamps=[t,t+1,t+2,t+2,t+2,t+2,t+2,t+2+delta,t+3+delta,t+4+delta]
                fields=parse(rows[j]); fields.update(dict(zip(keys,stamps)))
                synthetic.append(' '.join(f'{k}={v}' for k,v in fields.items()))
            sid=parse(rows[0])['sid']
            assert rejected(latest['_read_m2'],synthetic,build,sid)==(duration in (0,90000,90001))
            checks['boundary_reject' if duration in (0,90000,90001) else 'boundary_valid']+=1
assert controls==4
print('PASS TL16-J 4 successful, 3 failed samples. All Linux model only.')
print('PASS additional full-bundle refusals',sum(v for k,v in checks.items() if not k.startswith('boundary')))
print('PASS synthetic receipt boundary checks: 0/90000/90001 rejected and 1/89999 accepted (us)')
print(' '.join(f'{k}={v}' for k,v in sorted(checks.items())))
print('Use TL16-E or later: TL16-B accepted third tag 4 or 2046 and earlier prepare. TL16-J rejected all three across four controls.')
