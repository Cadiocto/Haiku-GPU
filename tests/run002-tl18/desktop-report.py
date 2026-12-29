# SPDX-License-Identifier: MIT
"""Desktop gets a read-only M2 ledger. Only the publisher can start its canary."""
from pathlib import Path
import os
import runpy
import subprocess
import sys
import tempfile

root = Path('experiments/run002/kernel')
source = (root/'live-capture-bcs0.sh').read_text()
pci = runpy.run_path(str(root/'classify-candidate.py'))['EXACT']
client = Path(sys.argv[1]).resolve()
sid = bytes(range(1, 17)).hex()
build = '0123456789abcdef0123456789abcdef01234567'
stages = 'owner_module pci_reserve n150_open attach desktop_start desktop_bind'.split()
rows = [f'KERN: n150_sid={sid} n150_route stage={name} status=0 end' for name in stages]


def capture(records, fault=0, shell='/bin/sh', history=None):
    with tempfile.TemporaryDirectory() as work:
        d=Path(work)
        for name, body in [('n150-report', f"echo '{pci}'"), ('finddir', 'pwd'),
                           ('n150_desktop_run', 'exit 103')]:
            path=d/name
            path.write_text('#!/bin/sh\n'+body+'\n')
            path.chmod(0o700)
        (d/'n150-candidate-report').symlink_to(client)
        if history is not None:
            (d/'syslog.1').write_text('\n'.join(history)+'\n')
        (d/'syslog').write_text('private filename\n'+'\n'.join(records)+'\n')
        script=source.replace('/boot/home/Desktop', work).replace('/system/bin/', work+'/')
        env=dict(os.environ, N150_FAULT=str(fault))
        subprocess.run([shell],cwd=work,input='sleep(){ :; }\n'+script+'\nwait\n',
                       text=True,env=env,check=True,timeout=10)
        early, final, route = [d/f'RENKU-N150-{n}.txt' for n in ('EARLY','RUN002','ROUTE')]
        result=final.read_text()
        if fault:
            assert not route.exists() and 'capture=failed' in result and 'capture=complete' not in result
            return
        assert 'candidate_early=NOT_RUN\n' in early.read_text()
        assert f'candidate_m2_v3=NOT_RUN build={build}\n' in result
        assert f'desktop_profile_v1=active build={build} sid={sid}\n' in result
        assert 'candidate_execution=NOT_RUN\n' in result and 'capture=complete\n' in result
        assert 'HARDWARE_PASSED' not in result and 'candidate_wait=' not in result
        detail=route.read_text()
        assert 'private filename' not in detail and detail.endswith('route_context=end\n')
        assert detail.startswith('format=renku_desktop_1\n')
        return detail


for shell in ('/bin/sh','/bin/bash'):
    good=capture(rows, shell=shell)
    assert 'route_capture=complete\n' in good
    assert [r for r in good.splitlines() if r.startswith('route=')]==[f'route={s} status=0' for s in stages]
    assert capture(rows + rows[-1:], shell=shell)==good
    for stamp in ('', '2026-12-29 12:00:00 '):
        split = [stamp+line[:21]+stamp+'KERN: '+line[21:] for line in rows]
        assert capture(split, shell=shell) == good
        split[1] = split[1].replace('status=0', 'status=-7')
        assert 'route_capture=incomplete' in capture(split, shell=shell)
    assert capture(rows[3:], shell=shell, history=rows[:3]) == good
    assert 'route_capture=incomplete' in capture(rows[3:], shell=shell, history=rows[:4])
    assert capture([rows[0].replace(sid, 'ff'*16)]+rows, shell=shell)==good
for n in range(1,10):
    capture(rows, n)
for i in range(len(rows)):
    for bad in ([], [rows[i].replace('status=0','status=-1')], [rows[i].replace(sid, 'ff'*16)],
                [rows[i]+' extra'], [rows[i].replace('status=0','status=-0')]):
        assert 'route_capture=incomplete' in capture(rows[:i]+bad+rows[i+1:])
for bad in (rows[::-1], rows[:3]+rows, rows+rows[:1], rows+[rows[-1].replace('status=0','status=-6')]):
    assert 'route_capture=incomplete' in capture(bad)
print('PASS read-only desktop CLI+shell, 6 valid observations, 9 session/ledger and 34 route faults, no M2 poll, GPU=NOT_RUN')
