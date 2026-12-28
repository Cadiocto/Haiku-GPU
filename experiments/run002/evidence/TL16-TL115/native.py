#!/usr/bin/env python3
"""Offline review of extracted artifacts from the exact Live #115 and RC2 control."""
import hashlib,sys,subprocess,re
from pathlib import Path
if not __debug__: raise RuntimeError('Assertions required')
src=Path(sys.argv[1])
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
for name,expected in [
    ('intel_extreme.accelerant','6ba2e02dde047ccac5dee55b73acf85a7b796a5b412feba6409b74a4f2d095f7'),
    ('intel_extreme_n150.accelerant','6f279a1acce635da39331988c823aee0a705e9792f02d3ee63207db784820ef4')]:
    assert sha(src/name)==expected
    if len(sys.argv)>2: assert (Path(sys.argv[2])/name).read_bytes()==(src/name).read_bytes()
    print(name,expected)
f=src/'n150_offscreen_review'
assert sha(f)=='6d5578ab06fe8265a4fabe566765d51214f58197c40876db3ddd594e56db6a58'
print(f.name,sha(f))
symbols=subprocess.check_output(['nm','-C','-S',f],text=True).splitlines()
def symbol(end):
    row,=[r for r in symbols if r.endswith(end)]
    start,size=row.split(maxsplit=2)[:2]
    print(end, start, int(size,16))
    return int(start,16),int(size,16)
a,n=symbol('::launch()')
buf=[symbol('::'+name) for name in ['sExpected','sSurface']]
assert all(s==2*8192 for x,s in buf) and abs(buf[0][0]-buf[1][0])>=2*8192
for name in ['NativeGpuMmio::rearm(unsigned long, unsigned int)','NativeGpuMmio::retainResult(unsigned long, unsigned int)']:
    symbol(name)
code=subprocess.check_output(['objdump','-dC','--no-show-raw-insn','--start-address='+hex(a),'--stop-address='+hex(a+n),f],text=True)
calls=[s for s in code.splitlines() if re.search(r'\bcall\s',s)]
for target in ['CopyJob::beginSeries(', 'CandidateEngineOwner::prepareBlt(', 'CandidateEngineOwner::submit(', 'CandidateEngineOwner::poll(', 'CandidateEngineOwner::close(', 'n150_seal_m2(', '<memcmp@plt>']:
    sites=[s.split(':')[0].strip() for s in calls if target in s]
    assert sites and (target!='<memcmp@plt>' or len(sites)>=2)
    print('CALL',target,','.join(sites))
assert not any('CandidateEngineOwner::prepare(' in r for r in calls)
assert re.search(r'mov\s+\$0x3,%esi\n\s*\w+:\s*call\s+\w+ <n150_copy::CopyJob::beginSeries',code)
for x in ['0xff932414','0xff03a8e1','0x120','0x260','0x2000','0x15f90']:
    assert re.search(r'\b'+x+r'\b',code),x
assert len(re.findall(r'mov\s+\$0x2000,%edx',code))>=2
print('PASS ELF #115 launch, beginSeries(3), both colors, offsets, buffer and budget constants. Static evidence only.')
