#!/usr/bin/env python3
"""Aggregate the host observer's counters. No device time estimates."""
from pathlib import Path
import csv
if not __debug__: raise SystemExit('Python assertions required')
with Path(__file__).with_name('counts.csv').open() as f:
    rows=list(csv.DictReader(f))
assert len(rows)==80
groups={}
for r in rows:
    trial=r.pop('trial')
    phase=r.pop('phase')
    group=groups.setdefault(trial,{})
    assert phase not in group
    group[phase]={name:int(n) for name,n in r.items()}
    assert min(group[phase].values())>=0
sample=next(iter(groups.values()))
assert len(groups)==4 and len(sample)==20 and all(sample==s for s in groups.values())
writes=[p for p in sample if p.endswith('_write')]
assert writes==['port1_low_write','port1_high_write','port0_low_write','port0_high_write','load_write']
assert all((m['NativeGpuMmio.reg']==int(p in writes)) for p,m in sample.items())
print('Host model. Four equal profiles, 20 phases each. Per one submit. Unit = calls.')
print(f'{"function":37} {"ports":>6} {"LOAD":>6} {"other":>6} {"total":>6}')
for metric in next(iter(sample.values())):
    ports=sum(sample[p][metric] for p in writes[:-1])
    load=sample[writes[-1]][metric]
    total=sum(d[metric] for d in sample.values())
    print(f'{metric:37} {ports:6} {load:6} {total-ports-load:6} {total:6}')
print('PASS. Calls can be nested. No hardware timing.')
