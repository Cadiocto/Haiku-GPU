from pathlib import Path
import runpy
d = Path(__file__).resolve().parent
check = runpy.run_path(str(d.parents[1]/'integration/check-streams.py'))
text = (d.parent/'TL17-O/va-transport.log').read_text()
assert check['paired'](text)[:2] == (124, 69)
row = next(s for s in text.splitlines() if s.startswith('PASS renku_iHD mock_ioctl '))
for bad in ('', row+'\n'+row, row.replace('slice_bytes=', 'slice_bytes=9'),
            row.replace('injected_late=1', 'injected_late=0'), row.replace('direct=16', 'direct=15')):
    try:
        check['paired'](text.replace(row, bad))
    except ValueError:
        continue
    raise SystemExit('unexpected match')
print('PASS paired controls 5/5')
