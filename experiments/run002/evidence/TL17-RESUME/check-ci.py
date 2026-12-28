#!/usr/bin/env python3
"""From the repository root, verify small, pinned Actions artifacts on Linux."""
from pathlib import Path
from zipfile import ZipFile
from io import BytesIO
from hashlib import sha256
import os, runpy, subprocess, sys, tarfile, tempfile

if len(sys.argv) != 2:
    raise SystemExit('usage: python3 -B check-ci.py DIRECTORY_WITH_ZIPS')
ref=Path(sys.argv[1]).resolve()
base=Path('experiments/run002')
here=Path(__file__).resolve().parent
os.environ['LC_ALL']='C'

def require(ok, label):
    if not ok:
        raise SystemExit('FAIL '+label)

def archive(number, digest, count):
    raw=(ref/number).read_bytes()
    require(sha256(raw).hexdigest()==digest,number+' digest')
    z=ZipFile(BytesIO(raw))
    require(len(z.namelist())==len(set(z.namelist()))==count and z.testzip() is None,number+' CRC')
    print(f'PASS {number} sha256, CRC {count}',flush=True)
    return z

def check_sums(z, prefix, name, count, getter=None):
    rows=z.read(prefix+name).decode().splitlines()
    require(len(rows)==count,name)
    names=set()
    for row in rows:
        digest,path=row.split(maxsplit=1)
        require(path not in names and not Path(path).is_absolute() and '..' not in Path(path).parts,name+' path')
        names.add(path)
        data=getter(path) if getter else z.read(prefix+path)
        require(sha256(data).hexdigest()==digest,path)

def fields(z,file,expected):
    rows=z.read(file).decode().splitlines()
    for line in expected:
        require(rows.count(line)==1,file+' '+line)

with tempfile.TemporaryDirectory() as work:
    app=Path(work)/'app_server'
    with archive('N150-native-components-14.zip','c1c3ea3cec05b3fec3e385ad4ab6061e49691b16bf8232e6dff1cbfcb50700ab',75) as z:
        fields(z,'source.txt',['CANDIDATE=f79a697729f0a3fe403cd35105579afa0143581e','TREE=8fb35dede127e0db209f3fd7e47a73a431e39fdc','RUN_ID=52296141984','ATTEMPT=1'])
        n='native-components/'
        fields(z,n+'BUILD.txt',['CANDIDATE_SHA=f79a697729f0a3fe403cd35105579afa0143581e','RENKUOS_REQUIRED=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d'])
        fields(z,n+'HOST.txt',['M2_BOOT=0','FULL_HOST=0','DESKTOP_PINNED=0'])
        staged=z.read(n+'STAGED.sha256')
        require(staged==(base/'evidence/TL17-H/LOCAL-STAGED.sha256').read_bytes() and len(staged.splitlines())==111,'staged manifest equality')
        for file,count in [('HOST',7),('OUTPUTS',8)]:
            check_sums(z,n,file+'.sha256',count)
        for file,count in [('MEDIA',5),('STREAMS',3),('PLAYER',3)]:
            check_sums(z,n+'media/',file+'.sha256',count)
        with tarfile.open(fileobj=BytesIO(z.read(n+'media/MediaPlayer-source.tar.gz')),mode='r:gz') as source:
            check_sums(z,n+'media/','PLAYER-SOURCES.sha256',7,lambda p:source.extractfile(p).read())
        app.write_bytes(z.read(n+'objects/haiku/x86_64/release/servers/app/app_server'))
        require(app.read_bytes()[:6]==b'\x7fELF\x02\x01','ELF')
        symbols=subprocess.check_output(['objdump','-dC',str(app)],text=True)
        for name,method in [('drawing','desktop_producer'),('routes','desktop_routes')]:
            report=z.read(n+'desktop-'+name+'.txt').decode().rstrip()
            require(report in symbols and report==runpy.run_path(str(base/'integration/verify.py'))[method](symbols).rstrip(),name+' body')
        for call in ('batch','copy','fill','draw'):
            require(any('TiledRenderer::'+call+'(' in ln and 'call' in ln.split() for ln in report.splitlines()),call)
        print('PASS 111-entry staging manifests match, 33 content hashes, app_server static calls batch/copy/fill/draw. No native execution.',flush=True)
    with archive('N150-window-reference-2.zip','d993c9d1c3beaee5a00a7cad6eac9ebb10b68f312fbc90a643f8c6c11545c11b',22) as z:
        check_sums(z,'','SHA256SUMS',7)
        check_sums(z,'clips/','SHA256SUMS',14)
        fields(z,'source.txt',['SHA=c979a5290c81a15a8137ec9dc4fabe4312c523bc','TREE=f4b2c8b45a068d49bac2ba29ddb5d42da66102a4','RUN=52301284564','ATTEMPT=1'])
        fields(z,'window.log',['PASS TL17 X11 software EGL 64 swaps, 393216 RGB checks after swap, 96x64 Xvfb window, CPU llvmpipe, no GPU'])
        fields(z,'composite.log',['COMPOSITE PASS frames=112 swaps=224 X11=1 visible_rgb=516096000 model_only=1'])
        require(b'COMPOSITE renderer=llvmpipe' in z.read('composite.log'),'software renderer')
        ledger=Path(work)/'gl.csv'
        ledger.write_bytes(z.read('gl.csv'))
        subprocess.run([sys.executable,'-B',str(base/'research/tl17-window/audit-frames.py'),str(ledger),'--controls'],check=True)
        print('PASS Xvfb full scene software-only, 224 swaps, no physical panel or VCS.',flush=True)
diag=ref/'CP37D-BCS0-offline-evidence-117.zip'
for script in ('live117/verify117.py','vtd/check117.py'):
    subprocess.run([sys.executable,'-B',str(here/script),str(diag)],check=True)
