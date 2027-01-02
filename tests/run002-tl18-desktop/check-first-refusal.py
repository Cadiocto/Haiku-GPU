#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Exercise the exact failed-START and release function bodies with host doubles.

Does not load a driver, access a device, execute any GPU command or infer a
hardware diagnosis. --base optionally compares every result and call sequence
against a checked-out pre-patch tree. ASan+UBSan is enabled by SANITIZE=1.
"""
from pathlib import Path
import argparse, os, subprocess as sp, tempfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
# Expected first desktop decision (the guarded second call is checked separately).
START={
 'ok':None,'guard':'guard','claim':'shutdown_claim','board':'board','iris':'iris_reserve',
 'media':'media_reserve','measure_plan':'measurement','measure_drop':'measurement',
 'missing':'ensure_owner','profile':'ensure_owner','profile_put':'ensure_owner','allocate':'ensure_owner',
 'start':'ensure_owner','series':'ensure_owner','close_owner':'ensure_owner','sid_missing':'ensure_owner',
 'close1':'closing_before','close2':'closing_after','close3':'closing_present',
 'shutdown':'closing_present','pixels':'pixels','fill':'fill','both':'fill','present':'present',
 'live':'live','release':'fill','complete':'fill','iris_cleanup':'fill',
}
RELEASE={
 'ok':None,'revoked':'release_done','first':'release_done','sid_missing':'release_done',
 'guard':'release_guard','work':'release_guard','recovery':'release_guard',
 'parked':'release_guard','cycle':'release_guard','local':'release_guard','engine':'release_guard',
 'revalidate':'release_revalidate','frame':'release_frame','gate':'release_gate',
 'put':'release_put','cleanup':None,
}


def bodies(text, signatures):
 return '\n'.join(text[text.index(s):].split('\n}',1)[0]+'\n}\n' for s in signatures)


def run(root, current, kind, trace, work, include):
 src=root/'experiments/run002/kernel'
 if kind=='start':
  actual=(src/'NativeRenderService.cpp').read_text()
  extra=['void traceStart('] if current else []
  functions=bodies(actual,extra+['void dropProfile(', 'status_t ensureOwner(', 'status_t startDesktop('])
  template=(HERE/'first-refusal-start.cpp.in').read_text().replace('// OWNER_AND_DESKTOP',functions)
  cases=START
 else:
  actual=(src/'Platform46d4.cpp').read_text()
  extra=['void tracePlatform(', 'void latchPlatform('] if current else []
  functions=bodies(actual,extra+['bool gateResult(', 'status_t refuse(', 'void recordCleanup(', 'void cleanupRefusal(status_t status)\n{', 'void cleanup(void*', 'status_t release(uint64_t e)\n{'])
  template=(HERE/'first-refusal-platform.cpp.in').read_text().replace('// PLATFORM_FUNCTIONS',functions)
  cases=RELEASE
 p=work/(kind+('_current' if current else '_base')+('_trace' if trace else '_silent'))
 cpp=p.with_suffix('.cpp');cpp.write_text(template)
 cmd=['g++','-std=c++17','-Wall','-Wextra','-Werror','-Wformat=2','-O1','-fno-omit-frame-pointer','-I'+str(include)]
 if os.getenv('SANITIZE')=='1':cmd+=['-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie']
 if trace:cmd+=['-DTRACE_TEST']
 sp.run(cmd+[str(cpp),'-o',str(p)],check=True)
 results={}
 for case in cases:
  out=sp.check_output([str(p),case],text=True).splitlines()
  results[case]=([l for l in out if l.startswith('RESULT ')],[l for l in out if l.startswith('N150_BCS_FAILED ')])
  assert len(results[case][0])==1,(case,out)
 return results


def field(log,key):
 return next(v.split('=',1)[1] for v in log.split() if v.startswith(key+'='))


def check_start(results):
 for case,step in START.items():
  result=results[case][0][0];logs=results[case][1]
  assert all(field(l,'sid')==('unavailable' if case=='sid_missing' else '0102030405060708090a0b0c0d0e0f10') for l in logs),(case,logs)
  desk=[l for l in logs if field(l,'origin')=='desktop']
  assert field(desk[-1],'step')==('shutdown_claim' if case=='claim' else 'guard'),(case,logs)
  if case=='ok':
   assert len(logs)==1 and result.startswith('RESULT 0 '),(case,logs,result)
   continue
  assert len(desk)==2 and field(desk[0],'step')==step,(case,logs)
  first=desk[0]
  if case in ('pixels','both'):
   assert field(first,'pixels_ok')=='0'
  if case=='pixels':
   assert field(first,'rc')==str(-2147483632) and field(first,'job')=='8'
   assert result.startswith('RESULT -2147483633 ')
  if case=='both':
   assert field(first,'rc')==str(-2147483633) and field(first,'job')=='1'
  if case=='fill':assert field(first,'pixels_ok')=='1' and field(first,'job')=='1'
  if case in ('release','complete','iris_cleanup','close_owner','profile_put'):
   assert result.startswith('RESULT -2147483634 '),(case,result)
  owner=[l for l in logs if field(l,'origin')=='owner']
  expected={'missing':'profile_get','profile':'profile_qualify','profile_put':'profile_qualify',
            'allocate':'allocate','start':'start','sid_missing':'start','close_owner':'start','series':'series'}
  if case in expected:
   assert len(owner)==1 and field(owner[0],'step')==expected[case],(case,logs)
   assert logs.index(owner[0])<logs.index(first)
  else:assert not owner,(case,logs)
  cleanup=[l for l in logs if field(l,'origin')=='desktop_cleanup']
  if case in ('guard','claim'):assert not cleanup
  elif case in ('close_owner','profile_put'):
   assert [field(l,'step') for l in cleanup]==['already_quarantined']
  elif case=='iris_cleanup':assert [field(l,'step') for l in cleanup]==['iris_release']
  elif case=='release':assert [field(l,'step') for l in cleanup]==['owner_release'] and field(cleanup[0],'rc')!= '0'
  else:
   assert [field(l,'step') for l in cleanup]==['owner_release','early_complete'],(case,logs)
   assert field(cleanup[0],'rc')=='0' and (field(cleanup[1],'rc')!='0')==(case=='complete')


def check_release(results):
 for case,step in RELEASE.items():
  logs=results[case][1]
  steps=[field(l,'step') for l in logs]
  if not step and case!='cleanup':assert not logs,(case,logs);continue
  # Original authoritatitive first failure never changes across cleanup.
  assert 'first' in steps and steps.count('first')==1,(case,logs)
  if step:assert step in steps,(case,logs)
  assert steps[-1]=='cleanup_final',(case,logs)
  first=next(l for l in logs if field(l,'step')=='first')
  assert all(field(l,'first')==field(first,'first') and field(l,'native')==field(first,'native') for l in logs[logs.index(first):]),(case,logs)
  assert all(field(l,'sid')==('unavailable' if case=='sid_missing' else '0102030405060708090a0b0c0d0e0f10') for l in logs)
  if case=='gate':assert field(first,'gate_op')=='finish' and field(first,'gate_result')=='2'
  if case=='revoked':assert field(first,'gate_op')=='finish' and field(first,'gate_result')=='6'
  if case in ('first','sid_missing'):
   assert field(first,'stage')=='3' and field(first,'native')==str(-2147483633)
   assert field(logs[-1],'rc')=='0' and field(logs[-1],'cleanup')=='0' and field(logs[-1],'cleanup_reported')=='1'
   assert field(logs[-1],'dma')!=field(first,'dma')
  elif case=='put':
   put=next(l for l in logs if field(l,'step')=='release_put')
   assert field(put,'rc')==str(-2147483632)
  elif case=='cleanup':assert field(logs[-1],'rc')!= '0'


def main():
 assert __debug__
 ap=argparse.ArgumentParser();ap.add_argument('--root',type=Path,default=ROOT);ap.add_argument('--base',type=Path);ap.add_argument('--include',type=Path)
 a=ap.parse_args();include=a.include or a.root/'experiments/run002/kernel'
 with tempfile.TemporaryDirectory() as t:
  work=Path(t)
  for kind,checks in [('start',check_start),('platform',check_release)]:
   trace=run(a.root,True,kind,True,work,include)
   silent=run(a.root,True,kind,False,work,include)
   assert all(trace[c][0]==silent[c][0] and not silent[c][1] for c in trace)
   checks(trace)
   if a.base:
    base=run(a.base,False,kind,True,work,include)
    assert all(trace[c][0]==base[c][0] and not base[c][1] for c in trace)
   print(f'HOST {kind.upper()} PASS {len(trace)} cases, trace/nontrace' + ('/baseline exact public results and callbacks' if a.base else ''))
if __name__=='__main__':main()
