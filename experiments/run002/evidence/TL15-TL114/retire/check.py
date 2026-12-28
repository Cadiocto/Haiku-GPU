"""Cross-check raw outputs of the isolated host-only STOP test at 1c27f76."""
import pathlib,sys
if not __debug__: raise SystemExit("use python3 without -O")
p=pathlib.Path(__file__).resolve().parent
raw=(p/'results.log').read_text()
cases=raw.split('TL13_CASE ')[1:]
assert len(cases)==50 and 'runtime error:' not in raw
def row(data,key):
    s,=[l for l in data.splitlines() if key in l]
    return dict(word.split('=',1) for word in s.split() if '=' in word)
def check(d,**expected):
    for k,v in expected.items(): assert d[k]==str(v),(k,d.get(k),v)
normal=set()
for num,data in enumerate(cases):
    control=max(0,num-3)
    ok=not control
    ver=3 if ok else 0
    pte='7/7' if ok else '7/0'
    term='HARDWARE_PASSED' if ok else 'QUARANTINED'
    check(row(data,'END_CHECK '),control=control,rounds=2,words=4,loads=1,submitted=3,verified=ver,stopped=1,changed=int(not ok),gtt=pte,release=int(ok),data=int(not ok),sl=int(not ok),outcome=3 if ok else 5,first=0 if ok else 60,rc=0 if ok else -1)
    check(row(data,' n150_final '),outcome=3 if ok else 5,submitted=3,verified=ver,teardown=0 if ok else -1)
    check(row(data,' n150_execution_final '),merged=1,gpu='RETIRED',verification='COMPLETE' if ok else 'NONE')
    check(row(data,' n150_platform_final '),first='NONE' if ok else 'CLEANUP_FAILED',picture=1,dma='RESTORED' if ok else 'QUARANTINED')
    check(row(data,' n150_origin '),tl=15,build='0123456789abcdef0123456789abcdef01234567')
    check(row(data,' n150_csb '),raw=28679,seed=0,bind=0,load=0)
    check(row(data,' n150_windows '),reserve='released' if ok else 'retained')
    submit=row(data,' n150_submission ')
    check(submit,words=4,attempt=1,posted=1,retired=1,stop=1,idle=1,pte=pte,sq_restored=1,stage='none' if ok else 'park',reason='none' if ok else 'content')
    check(row(data,'submission_v1=valid '),**{k:v for k,v in submit.items() if k!='n150_sid'})
    for v in [2,3]:
        check(row(data,f'platform_v{v}=valid '),outcome=term,verification='COMPLETE' if ok else 'NONE')
    check(row(data,'candidate_execution='),candidate_execution=term,verified_mask=ver,submitted_mask=3)
    check(row(data,'TL10_RETURN '),early='0/0/0',active=int(not ok),released=int(ok),pte=pte)
    if ok:
        check(row(data,' n150_proof '),load=1,restored=7)
        normal.add((submit['mode'],submit['init_stop']))
    else:
        assert ' n150_proof ' not in data and 'HARDWARE_PASSED' not in data
assert normal=={(f'leg_ok{v}',str(s)) for v in (0,1) for s in (0,1)}
print('PASS: 50/50 host ledger, return, kernel and user output checks. No target execution.')
