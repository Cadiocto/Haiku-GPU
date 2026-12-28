#!/usr/bin/env python3
"""Read the actual capture script from the unbooted ISO. Use synthetic sessions only."""
import collections,hashlib,mmap,runpy,subprocess,sys,types
from pathlib import Path
assert __debug__
image,host=map(Path,sys.argv[1:])
build="1c27f76876d6bebe95b9ebdfbf89f17232224695"
assert subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()==build
sys.path.insert(0,"experiments/run002/boot")
reader=runpy.run_path("experiments/run002/boot/check-live-closure.py")
with image.open('rb') as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as raw:
    assert hashlib.sha256(raw).hexdigest()=="3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e"
    bfs=reader['BFS'](raw)
    active,script=reader['inspect_bfs'](bfs)
    capture=script[script.index(b'# CP37D_BCS0_CAPTURE_BEGIN'):]
    assert capture==Path("experiments/run002/kernel/live-capture-bcs0.sh").read_bytes()
    print('capture_hash',hashlib.sha256(capture).hexdigest())
    paths=set()
    for ino in active.values():
        p=reader["Package"](bfs.stream(ino))
        paths.update(p.entries)
        p.chunk.cache_clear()
    assert {'bin/cp','bin/mkdir','bin/finddir','bin/bash','bin/sh','apps/Terminal'}<=paths
ctx=runpy.run_path('tests/run002-probe-stack/test-route-tl10.py')
g=ctx['model_session'].__globals__
g['observer']=capture.decode()
def bash(cmd,**kw):
    assert cmd==['/bin/sh']
    kw['input']=kw['input']+'\n'+kw['input']
    return subprocess.run(['/bin/bash','--posix'],**kw)
g['subprocess']=types.SimpleNamespace(run=bash)
stats=collections.Counter()
validate=ctx['parser']['validate_session_bundle']
for f in ('TL14','CTL'):
    for index,case in enumerate((host/f).read_text().split('TL13_CASE ')[1:]):
        case=case.replace('0123456789abcdef0123456789abcdef01234567',build)
        verify=ctx['model_session'](case)
        _,raw,main,early,route=verify.data
        state=validate(main,early,route,raw,expected_build=build)
        assert 'capture=complete' in main and 'route_capture=complete' in route
        assert 'candidate_execution='+state in main
        stats[state]+=1
        if f=='TL14' and index==0:
            nofinal=''.join(x for x in raw.splitlines(True) if 'n150_final ' not in x)
            lost=''.join(x for x in early.splitlines(True) if not x.startswith('candidate_early='))
            different=early.replace('0102030405060708090a0b0c0d0e0f10','1102030405060708090a0b0c0d0e0f10')
            assert different!=early and lost!=early and nofinal!=raw
            for name,e,r,b in [('wrong_build',early,raw,'1'*40),('no_final',early,nofinal,build),('wrong_sid',different,raw,build),('no_early',lost,raw,build)]:
                try: validate(main,e,route,r,expected_build=b)
                except ValueError as exc: print('PASS rejected',name,str(exc))
                else: raise AssertionError(name)
assert stats==dict(HARDWARE_PASSED=29,QUARANTINED=164,FAILED=10,BLOCKED=6),stats
print('PASS 209 Linux synthetic sessions, Bash --posix twice per session. No target execution.',stats)
