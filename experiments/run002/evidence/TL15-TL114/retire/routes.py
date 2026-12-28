from pathlib import Path
import runpy
tools=runpy.run_path('tests/run002-probe-stack/test-route-tl10.py')
blocks=Path(__file__).with_name('results.log').read_text().split('TL13_CASE ')[1:]
assert __debug__ and len(blocks)==50
for i,b in enumerate(blocks):
    try:
        verify=tools['model_session'](b)
        ledger,raw,main,early,route=verify.data
        status=tools['parser']['validate_session_bundle'](main,early,route,raw)
        assert status==('HARDWARE_PASSED' if i<4 else 'QUARANTINED')
    except Exception:
        print(i, 'control',max(0,i-3),flush=True)
        raise
print('PASS: 50/50 host sessions including shell, ROUTE, EARLY, syslog and Python classifier.')
