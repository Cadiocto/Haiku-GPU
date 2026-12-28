from pathlib import Path
import tempfile,subprocess
src=Path(__file__).resolve().parent.joinpath('owner/collect114.sh').read_text()
with tempfile.TemporaryDirectory() as root:
    d=Path(root)
    desk=d/'desktop'
    desk.mkdir()
    var=d/'log files'
    var.mkdir()
    fake=d/'finddir'
    fake.write_text('#!/bin/sh\n[ "$1" = B_SYSTEM_LOG_DIRECTORY ] && echo "'+str(var)+'"\n')
    fake.chmod(0o700)
    assert src.count('/boot/home/Desktop')==src.count('/system/bin/finddir')==1
    test=src.replace('/boot/home/Desktop',str(desk)).replace('/system/bin/finddir',str(fake))
    for mask in range(16):
        usb=d/('mock usb '+str(mask))
        usb.mkdir()
        script=usb/'collect114.sh'
        script.write_text(test)
        expected={}
        for i,k in enumerate(['EARLY','RUN002','ROUTE','syslog']):
            p=var/'syslog' if k=='syslog' else desk/f'RENKU-N150-{k}.txt'
            p.unlink(missing_ok=True)
            if mask & (1<<i):
                expected[p.name]=f'mock data {i} {mask}\n'.encode()
                p.write_bytes(expected[p.name])
        for attempt in range(2):
            r=subprocess.run(['bash','--posix',script],capture_output=True)
            assert r.returncode==int(mask!=15 or attempt!=0)
            assert {p.name:p.read_bytes() for p in (usb/'REPORT-114').iterdir()}==expected
print('PASS Linux shell, mocked paths only. 16 sets of files copied, 16 attempts at overwriting rejected. No target execution.')
