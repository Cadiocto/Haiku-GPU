#!/usr/bin/env python3
from pathlib import Path
import sys, zipfile, hashlib, subprocess, runpy, struct, tempfile
if not __debug__: raise SystemExit('enable assertions')
disk,archive,diag,tree,build,run=sys.argv[1:]
src=Path(tree)/'experiments/run002'
api=runpy.run_path(str(src/'evidence/TL17-L/inspect-live.py'))
with zipfile.ZipFile(archive) as a, zipfile.ZipFile(diag) as d:
    for z in a,d:
        assert len(z.namelist())==len(set(z.namelist())) and z.testzip() is None
    h=lambda b:hashlib.sha256(b).hexdigest()
    for name in set(a.namelist()) & set(d.namelist()):
        assert a.read(name)==d.read(name),name
    manifest=a.read('SHA256SUMS').decode().splitlines()
    seen=set()
    for line in manifest:
        digest,p=line.split('  ',1)
        assert p.startswith('out/') and p not in seen,p
        seen.add(p)
        key=p[4:]
        z=a if key in a.namelist() else d
        assert h(z.read(key))==digest,p
    print('PASS manifest',len(seen))
    info=dict(row.split('=',1) for row in a.read('BCS0-BUILD.txt').decode().splitlines())
    assert info['BUILD_SOURCE_SHA']==build and info['RUN_ID']==run
    assert info['RENKUOS_SOURCE_SHA']=='1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d'
    assert 'PHYSICAL_GPU=NOT_RUN' in a.read('CP37D-BCS0-RESULT.txt').decode().splitlines()
    assert h(Path(disk).read_bytes())==h(a.read('RenkuOS-N150-BCS0-Live.iso'))
    print('PASS',Path(disk).stat().st_size,h(Path(disk).read_bytes()))
    api['inspect'](disk,d,src)
    if 'package-static/DESKTOP-ELF.txt' in d.namelist():
        with open(disk,'rb') as f:
            p=f.read(512)
            off,size=next(struct.unpack_from('<II',p,i+8) for i in range(446,510,16) if p[i+4]==235)
            f.seek(off*512)
            package=api['bfs'](f.read(size*512))[0]
        server=api['hpkg'](package)['servers/app_server'][13]
        with tempfile.TemporaryDirectory() as work:
            app=Path(work)/'app_server'
            app.write_bytes(server)
            out=subprocess.check_output([sys.executable,'-B',src/'boot/verify-live-desktop.py',app])
            assert out==d.read('package-static/DESKTOP-ELF.txt'),out
            print(out.decode().strip())
        print('PASS independent extraction and call verification')
