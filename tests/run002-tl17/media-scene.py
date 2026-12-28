#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay CPU clips with a simulated BLT service and a RAM scanout."""
import csv, hashlib, json, math, os, runpy, struct, subprocess, sys, tempfile
from pathlib import Path
assert __debug__
here=Path(__file__).resolve().parent
os.chdir(here.parent.parent)
clips,output=[Path(x).resolve() for x in sys.argv[1:]]
tools=runpy.run_path("experiments/run002/media/verify-clip.py")
def digest(data):
    return hashlib.sha256(data).hexdigest()
labels=[]
with tempfile.TemporaryDirectory() as work:
    src=Path(work)/'frames.bin'
    with src.open('wb') as out:
        for codec,bits in sorted(tools['PROFILES']):
            name=f'{codec}-{bits}'
            labels.append(name)
            clip=clips/(name+'.mkv')
            m=json.loads((clips/(name+'.json')).read_text())
            assert digest(clip.read_bytes())==m['sha256']
            planar=tools['decode'](clip,'yuv420p10le' if bits==10 else 'yuv420p')
            pack=tools['decode'](clip,'p010le' if bits==10 else 'nv12')
            assert digest(planar)==m['cpu_planar_sha256'] and digest(pack)==m['cpu_surface_sha256']
            step=1+(bits==10)
            out.write(struct.pack('<I', step))
            size=128*80*3//2*step
            assert len(planar)==len(pack)==size*16 and len(m['pts_ms'])==16
            for i,pts in enumerate(m['pts_ms']):
                span=slice(i*size,(i+1)*size)
                assert digest(pack[span])==m['cpu_frame_sha256'][i]
                assert pts==((i+2*(i>=8))*1000+15)//30
                out.write(struct.pack('<I',pts)+planar[span]+pack[span])
    script=Path('tests/run002-m2/check.sh')
    shell=script.read_text()
    anchor="tests/run002-m2-packed/scene.cpp"
    assert shell.count(anchor)==1
    shell=shell.replace(anchor,'tests/run002-tl17/media-scene.cpp "$base/rcs/RcsStage.cpp"')
    result=subprocess.run(['bash','-c',shell,str(script),'--desktop'],text=True,
        env=dict(os.environ,N150_PACKED_DESKTOP='1',TL17_VIDEO_IN=str(src)),
        stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if result.returncode:
        raise SystemExit(result.stdout[-1900:])
    assert 'PASS TL17 112 CPU frames' in result.stdout and 'PASS M2 Linux model --desktop runs=1' in result.stdout
    rows=[list(map(int,r.split()[1:])) for r in result.stdout.splitlines() if r.startswith('TL17_FRAME ')]
    assert [(r[0],r[1],r[3]) for r in rows]==[(c,i,a) for c in range(7) for i in range(16) for a in (90,270)]
    with output.open('w') as f:
        writer=csv.writer(f,lineterminator='\n')
        writer.writerow("clip frame pts_us angle window yuv_us prepare_us scalar_us model_blt_us rotate_us upload_bytes download_bytes".split())
        for row in rows:
            writer.writerow([labels[row[0]],*row[1:]])
    print('PASS 7 clips, 112 CPU frames, 112 synthetic RCS overlays, 1792 modeled BLTs in 112 LOADs, 224 RAM rotations and 448 held presents')
    print('Each frame has two rotation records. Shared decode and list samples counted once. No VCS, GPU, actual retrace or audio.')
    for j,key in enumerate(('yuv','prepare','scalar','model_blt','rotate'),5):
        times=sorted(row[j] for row in rows if j==9 or row[3]==90)
        print(key,'us n='+str(len(times)),*[f'p{p}={times[math.ceil(p*len(times)/100)-1]}' for p in (50,95,99)])
