#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Linux userspace cost of five guarded callbacks. Never clock target MMIO."""
from pathlib import Path
import tempfile,statistics,subprocess,re,sys,shutil,os
assert __debug__
source=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as work:
    root=Path(work)/'source'
    shutil.copytree(source,root,ignore=shutil.ignore_patterns('.git'))
    model=root/'tests/run002-vtd-native'
    p=model/'tl11-submission.inc'
    s=p.read_text()
    k='const bool ok=source->write32(cookie,offset,data);'
    assert s.count(k)==1
    s=s.replace(k,'''struct timespec t0{}, t1{};
	assert(clock_gettime(CLOCK_MONOTONIC,&t0)==0);
	'''+k+'''
	assert(clock_gettime(CLOCK_MONOTONIC,&t1)==0);
	printf("COST_NS %u %ld\\n",attempts,
		1000000000L*(t1.tv_sec-t0.tv_sec)+t1.tv_nsec-t0.tv_nsec);''')
    a=s.index('for (auto route:{vaTest::Inherited')
    b=s.index('printf("PASS TL11',a)
    p.write_text('#include <time.h>\n'+s[:a]+'''(void)faults;
	(void)legacy;
	for (unsigned rep=0;rep<4;++rep)
		for (auto route:{vaTest::Inherited,vaTest::Mixed})
			for (auto mode:{Valid,Cleared,InitialStop,InitialStopCleared})
				one(route,mode,4,control);
	'''+s[b:])
    p=model/'check.sh'
    s=p.read_text().replace('-fsanitize=undefined -fno-sanitize-recover=all','-fstack-usage')
    p.write_text(s[:s.index('unset TL11_SUBMIT')]+'''build_flow production
TL11_SUBMIT=1 "$tmp/flow"
grep -E 'NativeGpuMmio::(reg|checkSq|checkEngine|checkBinding|checkSubmission|parkWithdrawal|withdraw|restoreSq)\\(' "$tmp"/*NativeGpuMmio*.su
''')
    out=subprocess.check_output(['bash',p],cwd=root,text=True)
    records=[(int(i),int(ns)) for i,ns in re.findall(r'^COST_NS (\d+) (\d+)$',out,re.M)]
    assert len(records)==160 and [x for x,_ in records]==list(range(1,6))*32
    assert out.count("TL11_END words=4 loads=1 submitted=3 verified=3 pte=7/7 active=0 released=1 panel=1")==32
    print('Linux model wall ns, includes hooks, RAM-backed registers, final guard includes control assertions')
    a=[t for _,t in records]
    for i in range(32):
        print('five_ns',i,*a[i*5:i*5+5])
    def stats(label,values):
        print(label,'p50_ns',statistics.median(values),'p95_ns',sorted(values)[30],'max_ns',max(values))
    for j in range(5): stats('step '+str(j),a[j::5])
    stats('sum per job',[sum(a[5*i:5*i+5]) for i in range(32)])
    print('Host GCC stack bytes, one function at a time')
    for line in out.splitlines():
        if 'NativeGpuMmio::' in line:print(line[line.index('NativeGpuMmio::'):])
