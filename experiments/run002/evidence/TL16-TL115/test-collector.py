#!/usr/bin/env python3
"""Exercise only the log copier against simulated Linux folders and files."""
from pathlib import Path
import tempfile,subprocess
if not __debug__: raise RuntimeError("Python assertions required")
s=Path(__file__).with_name('owner').joinpath('collect115.sh').read_text()
assert s.count('/boot/home/Desktop/')==1 and s.count('/system/bin/finddir')==1
paths=['RENKU-N150-EARLY.txt','RENKU-N150-RUN002.txt','RENKU-N150-ROUTE.txt','syslog']
for i in range(-1,4):
    with tempfile.TemporaryDirectory() as d:
        p=Path(d)
        usb=p/'Test drive'
        usb.mkdir()
        (p/'Desktop').mkdir()
        (p/'Logs').mkdir()
        stub=p/'finddir'
        stub.write_text('#!/bin/sh\ntest "$1" = B_SYSTEM_LOG_DIRECTORY || exit 2\necho "'+str(p/'Logs')+'"\n')
        stub.chmod(0o700)
        script=usb/'collect115.sh'
        script.write_text(s.replace('/boot/home/Desktop/',str(p/'Desktop')+'/').replace('/system/bin/finddir',str(stub)))
        files={}
        for j,name in enumerate(paths):
            if i==j: continue
            path=p/('Desktop' if j<3 else 'Logs')/name
            files[name]=b'simulated only '+name.encode()+b'\n'
            path.write_bytes(files[name])
        def run():
            return subprocess.run(['sh',script],cwd=p,stdout=subprocess.PIPE,stderr=subprocess.PIPE).returncode
        assert run()==int(i!=-1)
        def output():return {f.name:f.read_bytes() for f in (usb/'REPORT-115').iterdir()}
        assert output()==files
        (p/'Logs'/'syslog').write_bytes(b'changed later')
        assert run()!=0 and output()==files
print('PASS Linux copier with spaces, four files, each missing separately, no overwrite in five retries. Simulated inputs only.')
