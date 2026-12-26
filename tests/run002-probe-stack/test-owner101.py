#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay the three copies of CLI output from an owner capture, read-only."""
from pathlib import Path
import tempfile,sys,subprocess,runpy,shlex
assert __debug__
kernel=Path(sys.argv[1]).resolve()/'experiments/run002/kernel'
folder=Path(sys.argv[2]).resolve()
validate=runpy.run_path(str(kernel/'classify-candidate.py'))['validate_session_bundle']
def logs(path):
    return [ (path/f'RENKU-N150-{tag}.txt').read_text('ascii') for tag in ('RUN002','EARLY','ROUTE') ]
raw=(folder/'syslog').read_bytes()
report,early,route=logs(folder)
assert validate(report,early,route,raw.decode('latin1'))=='BLOCKED'
def cli(body):
    at=body.index('candidate_session_v1=')
    return body[:at],body[at:].split('capture_stage=')[0]
probe,ledger=cli(report)
first=cli(early)[1]
for shell in ('/bin/sh','/bin/bash'):
    with tempfile.TemporaryDirectory() as td:
        tmp=Path(td)
        for tag,body in [('probe',probe),('ledger',ledger),('first',first)]:
            (tmp/tag).write_text(body)
        for executable,stmt in [('n150-report','cat probe'),('finddir','pwd'),
                ('n150-candidate-report','cat first >&3; cat ledger')]:
            path=tmp/executable
            path.write_text('#!/bin/sh\ncd '+shlex.quote(td)+'\n'+stmt+'\n')
            path.chmod(0o700)
        (tmp/'syslog').write_bytes(raw)
        script=(kernel/'live-capture-bcs0.sh').read_text().replace('/system/bin/',td+'/').replace('/boot/home/Desktop',td)
        subprocess.run([shell],cwd=td,input='sleep(){ :; }\n'+script+'\nwait\n',timeout=10,check=True,text=True)
        a,b,c=logs(tmp)
        assert a==report and b==early
        assert validate(a,b,c,raw.decode('latin1'))=='BLOCKED'
        print(shell,'original EARLY/RUN002 bytes, reconstructed ROUTE and matching syslog. ISO 101 BLOCKED retained.')
