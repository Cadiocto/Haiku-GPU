#!/usr/bin/env python3
"""Exercise only observer and parser on sanitized model output. Usage: python3 -B test-route-tl07.py <TL06_CASE trace>"""
from pathlib import Path
import tempfile, subprocess as sp,sys,runpy,shlex,re
root=Path(__file__).resolve().parents[2]
k=root/'experiments/run002/kernel'
f=runpy.run_path(str(k/'classify-candidate.py'))
s=(k/'live-capture-bcs0.sh').read_text()
case=Path(sys.argv[1]).read_text().split('TL06_CASE ')[1]
def row(prefix):
    line,=[r for r in case.splitlines() if r.startswith(prefix)]
    return line
sid=row('n150_sid=0102030405060708090a0b0c0d0e0f10 n150_final').split()[0].split('=')[1]
probe=('RENKU-N150 RUN002 read-only report v5\n'+f['EXACT']+'\nprobe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6\n')
terminal='\n'.join(row(prefix) for prefix in ['platform_v1','platform_v2','platform_v3','cache_policy_v4','scanout_detail_v1','candidate_execution='])+'\n'
body=''.join('KERN: '+r+'\n' for r in case.splitlines() if r.startswith('n150_sid='))
pre=f'KERN: n150_sid={sid} n150_route stage=exercise_enter end\nKERN: n150_sid={sid} n150_route stage=exercise_return status=0 end\n'
tag=f'candidate_session_v1={sid}\n'
obs='candidate_observation=bounded first=HARDWARE_PASSED samples=1 saw_running=0 last=HARDWARE_PASSED end=terminal\n'
def render(label,lines,cli=terminal):
    with tempfile.TemporaryDirectory() as td:
        d=Path(td)
        def script(n,code):
            p=d/n
            p.write_text('#!/bin/sh\ncd '+shlex.quote(td)+'\n'+code+'\n')
            p.chmod(0o700)
        (d/'probe').write_text(probe)
        (d/'early').write_text(tag+'candidate_early=terminal\n')
        (d/'ledger').write_text(tag+obs+cli)
        (d/'syslog').write_text(lines)
        script('n150-report','echo probe >>calls; cat probe')
        script('n150-candidate-report','echo candidate >>calls; test "$N150_CAPTURE_SESSION" = 1 || exit 2; cat early >&3; cat ledger')
        script('finddir','pwd')
        changed=s.replace('/boot/home/Desktop',td).replace('/system/bin/',td+'/')
        sp.run(['/bin/sh'],input='sleep(){ :; }\n'+changed+'\nwait\n',text=True,check=True)
        assert (d/'calls').read_text()=='probe\ncandidate\n'
        r,e,t=[(d/('RENKU-N150-'+n+'.txt')).read_text() for n in ('RUN002','EARLY','ROUTE')]
        matched=False
        try: f['validate_session_bundle'](r,e,t,lines); matched=True
        except ValueError: pass
        print(label, 'route_capture=complete' in t, matched)
        expected=label in ('baseline','mixed')
        assert ('route_capture=complete' in t) == matched == expected, label
        return r,e,t
orig=pre+body
r,e,t=render('baseline',orig)
render('old_session_and_current_enter_only',orig.replace(sid,sid[::-1])+pre.splitlines()[0]+'\n')
render('mixed',orig.replace(sid,sid[::-1])+orig)
render('contradictory_unsupported_window',orig.replace('first=16 selected=16','first=1 selected=1').replace('index=16','index=1'))
render('contradictory_timing_over_ledger',orig.replace('return_us=312','return_us=9123456'))
render('contradictory_no_selected_window',orig.replace('selected=16 skip=none reserve=released','selected=none skip=denied reserve=denied'))
render('contradictory_panel_failure',orig.replace('stage=exercise_enter','stage=attach status=-3 end\nKERN: n150_sid='+sid+' n150_route stage=exercise_enter'))
for label,rf,tf in (
    ('changed_after_copy_missing_return',r,t.replace('reserve=released','reserve=retained')),
    ('changed_after_copy_bad_verdict',r.replace('copy_status=8','copy_status=9'),t.replace('copy=8/0','copy=9/0')),
    ('changed_after_copy_wrong_index',r,t.replace('index=16','index=15')),
    ('changed_after_copy_bad_timing',r,t.replace('submit_us=235','submit_us=0')),
    ('changed_after_copy_different_sid',r,t.replace(sid,sid[::-1])),
    ('changed_after_copy_bad_restore',r.replace('domain_restored=1','domain_restored=0'),t),
):
    assert rf != r or tf != t, label
    try:
        f['validate_session_bundle'](rf,e,tf)
        raise AssertionError(label+' accepted')
    except ValueError as exc:
        print(label, 'parser_rejected:',str(exc))
print('PASS TL07 7 route captures and 6 post-copy mutations')
