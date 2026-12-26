#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check the extra joined session cases independently of the 39 standard traces."""
from pathlib import Path
import runpy,sys
assert __debug__
root=Path(__file__).resolve().parents[2]
trace=Path(sys.argv[1]).read_text()
validator=runpy.run_path(str(root/'experiments/run002/kernel/classify-candidate.py'))
phases=[
    ('pte_bind','NONE','APERTURE_UNAVAILABLE'),
    ('pte_owner','NONE','APERTURE_UNAVAILABLE'),
    ('pte_descriptor','UNCERTAIN','GPU_SUBMISSION_UNCERTAIN'),
    ('pte_owner','UNCERTAIN','GPU_SUBMISSION_UNCERTAIN'),
    ('pte_load','UNCERTAIN','GPU_SUBMISSION_UNCERTAIN'),
    ('pte_postload','UNCERTAIN','GPU_SUBMISSION_UNCERTAIN'),
    ('pte_retirement','PUBLISHED','GPU_RETIREMENT_UNCERTAIN'),
    ('pte_restore','RETIRED','CLEANUP_FAILED')]
mixed,*chunks=trace.split('TL04_START ')
assert [s for s in mixed.splitlines() if s.startswith('n150_windows ')]==[
    'n150_windows allowed=1 tried=1 first=127 selected=none skip=no_context reserve=none']
assert len(chunks)==len(phases)
for i,(chunk,expected) in enumerate(zip(chunks,phases),1):
    assert chunk.startswith(str(i)+'\n')
    lines=chunk.splitlines()
    def extract(prefix):
        lis=[line.split()[1:] for line in lines if line.startswith(prefix+' ')]
        assert len(lis)==1
        d=dict(x.split('=',1) for x in lis[0])
        assert len(d)==len(lis[0])
        return d
    assert extract('n150_windows')==dict(allowed='1',tried='1',first='127',selected='127',
                                         skip='none',reserve='retained')
    final=extract('n150_final')
    prep=extract('n150_prepare')
    fail=extract('n150_platform_final')
    execution=extract('n150_execution_final')
    clean=extract('n150_cleanup_final')
    timing=extract('n150_timing')
    assert list(timing)==['start_us','prepare_us','submit_us','poll_us','return_us','budget_us']
    assert all(v.isascii() and v.isdigit() for v in timing.values())
    start,prepare,submit,poll,end,budget=map(int,timing.values())
    assert budget==90000 and 0<start<=prepare<=end<=start+int(final['elapsed_us'])
    assert (prepare<=submit<=end if i>=2 else submit==0)
    assert (submit<=poll<=end if i>=7 else poll==0)
    assert extract('TL04_JOIN')==dict(phase=str(i),changed='1',merged='1',
        words=str(4*int(i>=4)),loads=str(int(i>=6)),pending=str(int(i==6)),
        received=str(int(i>=7)),held='1')
    assert (prep['reason'],execution['gpu'],fail['first'])==expected
    assert execution['merged']=='1' and execution['verification']=='NONE'
    assert (final['outcome'],final['verified'],fail['dma'])==('5','0','QUARANTINED')
    at=next(x for x,l in enumerate(lines) if l.startswith('platform_v1='))
    rows=lines[at:at+6]
    assert lines[at+6]=='candidate CLI rc=0'
    v1,v2,v3,v4,panel,job=validator['_joined'](rows)
    assert v2['first_failure']==fail['first'] and v2['gpu_submission']==execution['gpu']
    assert v2['dma_transition']==fail['dma'] and v2['verification']==execution['verification']
    assert int(prep['checked'])==int(prep['zero'])==int(prep['longest'])==512
    assert all(prep[k]=='0' for k in ('occupied','unstable','unavailable','metadata'))
    assert fail==dict(first=v2['first_failure'],stage=v2['failure_stage'],native=v2['native_status'],
                      phase=v1['phase'],dma='QUARANTINED',picture='1')
    assert v1['picture']=='equal' and panel['cause']=='none'
    assert extract('n150_scanout_final')==dict(cause='0')
    assert extract('n150_cache_final')==dict(v4='1',valid_flags=v4['valid_flags'],
                                            reason=v4['reason'],stage=v4['stage'])
    assert clean==dict(cleanupReported='1',status=v3['cleanup_native_status'])
    assert job['candidate_execution']=='QUARANTINED'
    assert job['submitted_mask']==final['submitted']==('3' if i>=7 else '0')
    assert job['verified_mask']==final['verified']
    for field in ('startup','teardown','elapsed_us'):
        assert job[field]==final[field]
    for field,key in (('copy','copy'),('fill','color_fill')):
        assert final[field]==job[key+'_status']+'/'+job[key+'_result']
    validator['validate_capture']([validator['EXACT'],'probe_only simulated=1',
        'candidate_observation=bounded first=QUARANTINED samples=1 saw_running=0 last=QUARANTINED end=terminal',
        *rows,'capture_stage=final early=recorded','n150_report_exit=0','candidate_report_exit=0','capture=complete'])
print('PASS TL04 8/8 joined host traces, CLI V1-V4 and synthetic capture. Hardware NOT RUN.')
