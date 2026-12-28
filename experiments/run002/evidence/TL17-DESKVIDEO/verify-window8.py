#!/usr/bin/env python3
"""Verify the new compositor's records in the exact TL17 Xvfb 8 Actions archive."""
import hashlib
from pathlib import Path
import sys
import zipfile

def require(test, label):
    if not test:
        raise SystemExit('FAIL '+label)

if len(sys.argv)!=2:
    raise SystemExit('usage: python3 check-window.py WINDOW8.zip')
path=Path(sys.argv[1])
require(hashlib.sha256(path.read_bytes()).hexdigest()=='c6308ea0571647ead3b82a2167544dc2ab544233ea18a8307e267dd0f5535d5f','archive')
with zipfile.ZipFile(path) as a:
    require(len(a.namelist())==len(set(a.namelist())) and a.testzip() is None,'inventory/CRC')
    for prefix,n in (('',7),('clips/',14)):
        seen=set()
        for row in a.read(prefix+'SHA256SUMS').decode().splitlines():
            digest,name=row.split(maxsplit=1)
            require(name not in seen and hashlib.sha256(a.read(prefix+name)).hexdigest()==digest,name)
            seen.add(name)
        require(len(seen)==n,'inventory')
    require(len(a.namelist())==22,'unexpected file count')
    require('COMPOSITE PASS frames=112 swaps=224 X11=1 visible_rgb=516096000 model_only=1'
            in a.read('composite.log').decode().splitlines(),'reference')
    source=a.read('source.txt').decode().splitlines()
    for entry in ['SHA=caf00efdbcb72b470fe958119b5106c94dce1bec','RUN=52318908160',
                  'TREE=4fec67d8ba585c02560f903adca14570f27e9776','ATTEMPT=1']:
        require(source.count(entry)==1,entry)
    records=a.read('window.log').decode().splitlines()
    modes=[s for s in records if s.startswith('DESKVIDEO driver=')]
    require(len(modes)==5 and all(s.startswith('DESKVIDEO driver=swrast renderer=llvmpipe') for s in modes),'renderer')
    for window in (0,1):
        marker=f'PASS DESKVIDEO frames=22 RGB=50688000 negative=166 X11={window} native_N150_unverified=1'
        require(records.count(marker)==1,marker)
        print(marker)
        cropped=f'PASS DESKVIDEO_CROP frames=22 RGB=50688000 negative=386 X11={window} native_N150_unverified=1'
        require(records.count(cropped)==1,cropped)
        print(cropped)
    require(records.count('PASS software rejected as Iris')==1,'adapter refusal')
    print('PASS archive and software renderer, hardware unverified')
