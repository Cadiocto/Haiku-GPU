#!/usr/bin/env python3
"""Supplement the runner checks with source and step/receipt consistency."""
from pathlib import Path
import json,sys,hashlib,zipfile
from datetime import datetime
root=Path(__file__).resolve().parents[1]
assert __debug__
run=json.loads(Path(sys.argv[1]).read_bytes())
arts=json.loads(Path(sys.argv[2]).read_bytes())
head=json.loads((root/'logs/remote-build.json').read_bytes())
assert run['head_sha']==head['sha'] and run['status']=='completed' and run['conclusion']=='success'
assert run['run_attempt']>=1 and run["event"]=="push"
assert run['path']=='.github/workflows/n150-offline-pipeline.yml'
callee,=run['referenced_workflows']
assert callee['sha']==head['sha'] and callee['ref']=='refs/heads/fix/intel-extreme-n150'
assert callee['path']=='Cadiocto/Haiku-GPU/.github/workflows/n150-live.yml@'+head['sha']
jobs={j['name']:j for j in run['jobs']}
assert len(jobs)==len(run['jobs'])==2
manual=jobs["live / bcs0-live"]
assert manual['conclusion']=='skipped' and not manual['steps']
job=jobs["live / offline-bcs0"]
assert job['status']=='completed' and job['conclusion']=='success'
assert all(j['run_id']==run['id'] and j['head_sha']==head['sha'] and
           j['run_attempt']==run['run_attempt'] for j in jobs.values())
steps=job['steps']
assert len(steps)==16 and all(s['status']=='completed' and s['conclusion']=='success' for s in steps)
assert [i['number'] for i in steps]==list(range(1,14))+[25,26,27]
for i in range(7):
    assert len([s for s in steps if s['name'].startswith('Stage '+str(i)+' ')])==1
assert len(arts['artifacts'])==arts['total_count']==2
assert len({a['id'] for a in arts['artifacts']})==2
for i in arts['artifacts']:
    assert i['workflow_run']['id']==run['id']
    assert i['workflow_run']['head_sha']==head['sha']
    assert i['name'] in ('RenkuOS-N150-BCS0-Live-'+str(run['run_number']),
        'CP37D-BCS0-offline-evidence-'+str(run['run_number']))
    assert not i['expired'] and i['digest'].startswith('sha256:') and len(i['digest'])==71
    assert datetime.fromisoformat(run['run_started_at'])<=datetime.fromisoformat(i['created_at'])<=datetime.fromisoformat(run['updated_at'])
with zipfile.ZipFile(sys.argv[3]) as evidence:
    integrity=evidence.read('REPOSITORY-INTEGRITY.txt').decode().splitlines()
    for key,sha in [('CANDIDATE_SHA',head['sha']),('CANDIDATE_PARENT',head['parent']),
                    ('HEAD',head['sha']),('PARENT',head['parent'])]:
        assert integrity.count(key+'='+sha)==1,key
    for log in ('BCS0-host-tests.log','FULL-PROJECT-host-tests.log'):
        rows=evidence.read(log).decode().splitlines()
        for marker in ('PASS TL12 8 refused samples, 24 active', 'PASS TL12 624 linked sessions, 28 clean, 592 retained on drift, 4 lost LOAD receipts',
                       'PASS TL12 624 joined CLI/EARLY/RUN002/ROUTE/syslog sessions',
                       'PASS native provider case 63 (simulated platform)', 'PASS native provider case 64 (simulated platform)',
                       'PASS TL11 812 model sessions, five guarded stores',
                       'PASS TL11 5 guarded boundaries and 10 damaged copies',
                       'PASS TL11 812 semantic MMIO captures and matching SID',
                       'PASS TL11 cases 7..12 distinct in CLI/syslog/ROUTE and 33 mutations rejected',
                       'PASS TL10 8 returns at CTL=1/0', 'PASS TL10 27 refusals, ownership',
                       'PASS TL10 96 placements, 12 returns with CTL=1 and 84 partial rollbacks',
                       'PASS TL10 all 133 return sessions', 'PASS TL10 scan4 shell + Python, 20 controls, 25 contradictions',
                       'PASS TL09 signed AML clock', 'PASS TL09 cold transfer', 'PASS TL09 leased sessions', 'PASS TL07 10/10 phase-driven proof','TL07 candidate clock 32/32',
                       'PASS TL07 owner-to-broker rollback','PASS TL07 14/14 invalid',
                       'PASS TL07 21 receipt checks', 'PASS TL08 reentrant Busy clock after dispatch and Pending, 1 LOAD',
                       'PASS TL08 90 wait checks: GT/render, media, STOP, VT-d, clock boundaries, freezes, interruptions, release and handoff',
                       'PASS TL08 4/4 shifted deadlines and invalid remainders refused before PTE mapping',
                       'PASS TL08 10 grant boundaries, exact remainder, signed limit, one return without attach',
                       'PASS TL08 kernel receipt 24/24 missing or contradictory fields refused',
                       'PASS TL08 v2/v3/v4 GGTT boot items, mismatched versions and sizes refused',
                       'PASS TL08 17 GGTT clock trials, inventory close, no late writable view or LOAD',
                       'PASS TL08 4 inventory changes between grant and discovery, guard, return, picture and rotation',
                       'PASS TL08 11 first-fit, raised floor, guard and run-count checks',
                       'PASS TL08 1153 contradictory records rejected across 46 va sessions',
                       'PASS TL08 131 contradictory records rejected across 8 recovery sessions',
                       'PASS TL08 622 contradictory records rejected across 21 grant sessions',
                       'PASS TL06 121 session checks','PASS TL07 7 route captures','PASS TL-POLICY GGTT revoke 7/7',
                       'PASS TL06 46/46 host routes','PASS TL06 recovery 8/8',
                       'PASS TL06 direct grant','GOP_HANDOFF_HOST=PASS','GOP ggtt-managed PASS',
                       'PASS TL05 26 joined synthetic GGTT sessions','PASS TL05 MMIO 18/18',
                       'PASS TL05 13 synthetic selection checks','PASS TL04 deadlines 8/8','PASS TL04 PTE continuity 168/168',
                       'PASS TL04 8/8 joined host traces','PASS 26 final capture Linux host cases',
                       'PAIR simulated device 19/19','PASS TL03 lower layouts and unwind 9/9'):
            expected = 2 if (log=='BCS0-host-tests.log' and marker.startswith(('PASS TL07 21 receipt checks','PASS TL08 11 first-fit','PASS TL06 121 session checks'))) else 1
            assert sum(s.startswith(marker) for s in rows)==expected,(log,marker)
        assert sum(s.startswith('PASS TL04 MMIO 18 phases x 7 words') for s in rows)==2
        pairs=[dict(s.split('=',1) for s in r.split()[2:]) for r in rows if r.startswith('PAIR PASS case=')]
        assert len(pairs)==20 and len({d['case'] for d in pairs})==19
        for d in pairs:
            case=d['case']
            if case=='busy-other-owner':
                assert d['foreignOwner']=='1'
                continue
            assert d['LOAD'] in ('0','1')
            if case in ('success','bad-copy','bad-fill','confirmed-load'):
                assert all(d[k]=='1' for k in ('LOAD','copy','fill','retired','release'))
                assert d['GGTT']=='7/7' and d['DMA']=='1/1' and d['descriptors']=='4'
            if case in ('before-load','inside-load','after-load'):
                assert d['LOAD']==str(int(case!='before-load')) and d['resident']=='1' and d['release']=='0'
        for case,copy,fill in [('bad-copy',6,0),('bad-fill',0,6)]:
            assert rows.count(f'PAIR proof case={case} actual=9 expected=9 copy={copy} fill={fill}')==1
        print('HOST_LOG',log,'GGTT deadlines capture PASS')
print('RUN',run['id'],'ATTEMPT',run['run_attempt'],'STEPS',len(steps),'ARTIFACTS',len(arts['artifacts']),'SOURCE',head['sha'],'PASS')
