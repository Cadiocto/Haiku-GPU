#!/usr/bin/env python3
"""Verify the new compositor's records in the exact TL17 Xvfb 6 Actions archive."""
import hashlib
from pathlib import Path
import sys
import zipfile

def require(test, label):
    if not test:
        raise SystemExit('FAIL '+label)

if len(sys.argv)!=2:
    raise SystemExit('usage: python3 check-window.py WINDOW6.zip')
path=Path(sys.argv[1])
require(hashlib.sha256(path.read_bytes()).hexdigest()=='49d62bea1037411570397897eaf588654e4de82226b4cf297101a9de55681720','archive')
with zipfile.ZipFile(path) as a:
    require(len(a.namelist())==len(set(a.namelist())) and a.testzip() is None,'inventory/CRC')
    for prefix,n in (('',7),('clips/',14)):
        seen=set()
        for row in a.read(prefix+'SHA256SUMS').decode().splitlines():
            digest,name=row.split(maxsplit=1)
            require(name not in seen and hashlib.sha256(a.read(prefix+name)).hexdigest()==digest,name)
            seen.add(name)
        require(len(seen)==n,'inventory')
    source=a.read('source.txt').decode().splitlines()
    for entry in ['SHA=4cfdbe38eee1a121780d625567d12f27bdae639b','RUN=52316006179',
                  'TREE=009f42fc131ebb05704c1a58640dc719306973cf','ATTEMPT=1']:
        require(source.count(entry)==1,entry)
    records=a.read('window.log').decode().splitlines()
    modes=[s for s in records if s.startswith('DESKVIDEO driver=')]
    require(len(modes)==3 and all(s.startswith('DESKVIDEO driver=swrast renderer=llvmpipe') for s in modes),'renderer')
    for window in (0,1):
        marker=f'PASS DESKVIDEO frames=22 RGB=50688000 negative=166 X11={window} native_N150_unverified=1'
        require(records.count(marker)==1,marker)
        print(marker)
    require(records.count('PASS software rejected as Iris')==1,'adapter refusal')
    print('PASS archive and software renderer, hardware unverified')
