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
assert __debug__
final,=[r for r in case.splitlines() if ' n150_final ' in r and r.startswith('n150_sid=')]
sid=final.split()[0].split('=')[1]
assert re.fullmatch('[0-9a-f]{32}',sid)
other=('1' if sid[0]!='1' else '2')+sid[1:]
probe=('RENKU-N150 RUN002 read-only report v5\n'+f['EXACT']+'\nprobe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6\n')
terminal='\n'.join(row(prefix) for prefix in ['submission_v1=', 'platform_v1','platform_v2','platform_v3','cache_policy_v4','scanout_detail_v1','candidate_execution='])+'\n'
body=''.join('KERN: '+r+'\n' for r in case.splitlines() if r.startswith('n150_sid='))
pre=f'KERN: n150_sid={sid} n150_route stage=exercise_enter end\nKERN: n150_sid={sid} n150_route stage=exercise_return status=0 end\n'
tag=row('candidate_telemetry=')+f'\ncandidate_session_v1={sid}\n'
obs='candidate_observation=bounded first=HARDWARE_PASSED samples=1 saw_running=0 last=HARDWARE_PASSED end=terminal submission=v1\n'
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
        expected=label in ('baseline','mixed','guard_valid')
        assert ('route_capture=complete' in t) == matched == expected, label
        return r,e,t
orig=pre+body
# Additional clock probes change the simulated time. Mutations must
# still test an actual contradiction, never silently reuse the baseline.
def value(text,key):
    result,=re.findall(rf'(?<!\S){key}=(\d+)(?!\S)',text)
    return int(result)
def change(text,key,new,count=1):
    changed,n=re.subn(rf'(?<!\S){key}=\d+(?!\S)',f'{key}={new}',text)
    assert n==count and changed!=text,(key,n)
    return changed
r,e,t=render('baseline',orig)
idx=value(orig,'selected')
assert idx>=8 and value(orig,'first')==idx
after_end=value(orig,'start_us')+value(final,'elapsed_us')+1
assert after_end<1<<63
unsupported=change(change(change(orig,'first',1),'selected',1),'index',1,2)
denied=change(orig,'selected','none').replace('skip=none reserve=released','skip=denied reserve=denied')
assert 'skip=denied reserve=denied' in denied
render('old_session_and_current_enter_only',orig.replace(sid,other)+pre.splitlines()[0]+'\n')
render('mixed',orig.replace(sid,other)+orig)
render('contradictory_unsupported_window',unsupported)
render('contradictory_timing_over_ledger',change(orig,'return_us',after_end))
render('contradictory_no_selected_window',denied)
render('contradictory_panel_failure',orig.replace('stage=exercise_enter','stage=attach status=-3 end\nKERN: n150_sid='+sid+' n150_route stage=exercise_enter'))
for label,rf,tf in (
    ('changed_after_copy_missing_return',r,t.replace('reserve=released','reserve=retained')),
    ('changed_after_copy_bad_verdict',r.replace('copy_status=8','copy_status=9'),t.replace('copy=8/0','copy=9/0')),
    ('changed_after_copy_wrong_index',r,change(t,'index',idx-1,2)),
    ('changed_after_copy_bad_timing',r,change(t,'submit_us',0)),
    ('changed_after_copy_different_sid',r,t.replace(sid,other)),
    ('changed_after_copy_bad_restore',r.replace('domain_restored=1','domain_restored=0'),t),
):
    assert rf != r or tf != t, label
    try:
        f['validate_session_bundle'](rf,e,tf)
        raise AssertionError(label+' accepted')
    except ValueError as exc:
        print(label, 'parser_rejected:',str(exc))
print('PASS TL07 7 route captures and 6 post-copy mutations')


# 8 preceding pages can contribute at most 8 * 384 eligible PTEs.
# If the ninth supplies all 511 zeroes, its guard must be occupied.
for accepted, count, peak in ((True,511,511),(False,511,510),(True,510,510),(False,511,255)):
    # Exercise the historical schema separately from v4's independent audit.
    legacy=re.sub(r'^.* n150_scan4 .*\n','',orig,flags=re.M).replace(' v=4 end',' end')
    sample=legacy.replace('inventory=4608 eligible=7', f'inventory=4608 eligible={3072+count}').replace(
        'zero=7 occupied=505','zero=511 occupied=1').replace(
        'longest=7 metadata=505',f'longest={peak} metadata=1')
    assert sample!=legacy and sample.count(f'longest={peak} metadata=1')==2
    render('guard_valid' if accepted else 'guard_contradiction',sample)
print('PASS TL09 occupied guard and legacy zero-run boundary, shell + Python')

if len(sys.argv)>2:
    cold=Path(sys.argv[2]).read_text().split('TL09_CASE ')[1:]
    for mode,saved in ((1,7),(2,6)):
        case,=[x for x in cold if x.startswith(f'{mode} 0\n')]
        cli='\n'.join(row(prefix) for prefix in ['submission_v1=', 'platform_v1','platform_v2','platform_v3',
            'cache_policy_v4','scanout_detail_v1','candidate_execution='])+'\n'
        leased=pre+''.join('KERN: '+r+'\n' for r in case.splitlines() if r.startswith('n150_sid='))
        assert ' ggtt=leased ' in leased and value(leased,'saved')==saved
        render('baseline',leased,cli)
        for key,new in [('saved',0),('span',3),('guard',0),('free',6),('last',2),('deny',0)]:
            render('cold_'+key,change(leased,key,new),cli)
        render('missing_scan',re.sub(r'^.* n150_scan4 .*\n','',leased,flags=re.M),cli)
        render('downgrade',leased.replace(' v=4 end',' end'),cli)
    print('PASS TL09 leased sessions with nonzero and mixed slots plus 16 damaged captures')
