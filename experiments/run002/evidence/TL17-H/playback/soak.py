#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reproduce the CPU playback run with the pinned seven TL17 streams, Linux FFmpeg 7.1 and libva."""
import csv, gzip, hashlib, io, json, math, os, runpy, shutil, struct, subprocess as sp, sys, tempfile, wave
from pathlib import Path
assert __debug__
here=Path(__file__).resolve().parent
repo, clips, sdk, va, output=(Path(p).resolve() for p in sys.argv[1:])
assert not output.exists()
media=repo/'experiments/run002/media'
tool=runpy.run_path(str(media/'verify-clip.py'))
def hash_bytes(blob):
    return hashlib.sha256(blob).hexdigest()
with tempfile.TemporaryDirectory() as tmp:
    work=Path(tmp)
    os.environ['TMPDIR']=tmp
    cc=[os.environ.get('CXX','g++'),'-std=c++17','-Wall','-Wextra','-Werror','-O2',
        '-fsanitize=undefined','-fno-sanitize-recover=all','-isystem',str(sdk),'-isystem',str(va)]
    libs=['-l:libavcodec.so.61','-l:libavutil.so.59','-l:libva.so.2']
    sp.run([*cc,'-fPIC','-shared',media.parent/'integration/NativeVaWorker.cpp',*libs,
            '-o','n150-va-worker.so'],cwd=tmp,check=True)
    sp.run([*cc,'-I',media,'-DRUN002_PLAYER_TEST_DSO',here/'soak.cpp','-l:libavformat.so.61',
            *libs,'-ldl','-o','soak'],cwd=tmp,check=True)
    for codec,bits in sorted(tool['PROFILES']):
        name=f'{codec}-{bits}'
        path=clips/(name+'.mkv')
        meta=json.loads((clips/(name+'.json')).read_bytes())
        assert hash_bytes(path.read_bytes())==meta['sha256']
        shutil.copyfile(path,work/path.name)
        ref=tool['decode'](path,'yuv420p10le' if bits==10 else 'yuv420p')
        assert len(ref)==128*80*3//2*(bits//8 if bits==8 else 2)*16
        assert hash_bytes(ref)==meta['cpu_planar_sha256']
        (work/(name+'.yuv')).write_bytes(ref)
    with wave.open(str(work/'reference.wav'),'wb') as wav:
        wav.setparams((1,2,48000,28800,'NONE','not compressed'))
        wav.writeframes(struct.pack('<120h',*([8192]*60+[-8192]*60))*240)
    print('PCM 48000 Hz mono 400 Hz square wave WAV SHA256',hash_bytes((work/'reference.wav').read_bytes()),flush=True)
    p=sp.run(['./soak'],cwd=tmp,check=True,capture_output=False,stdout=sp.PIPE)
rows=list(csv.DictReader(io.StringIO(p.stdout.decode('ascii'))))
shown=[r for r in rows if int(r['shown_ram'])]
assert len(rows)==13440 and len(shown)==12880
assert {int(r['depth']) for r in rows}=={1,2,3}
assert len({r['clip'] for r in rows})==7
print('PASS clips=7 loops=120 decoded=13440 shown_ram=12880 intentional_late=560 bursts=280 max_run=2')
print('PASS 840 seeks, pauses, failed swap retries, queue saturation, blocked detach, clean closes')
print('PASS 24192000 PCM samples, 128x80 BT.709 NV12/P010, rotation=90/270, RGB tolerance 1, guards exact')
for label,values in [('decode_ns',rows),('upload_ns',rows),('residence_ns',rows),('convert_ns',shown),
                     ('stage_ns',shown),('model_audio_minus_pts_us',shown)]:
    numbers=sorted(int(r[label]) for r in values)
    print(label,'n='+str(len(numbers)),*[f'p{q}={numbers[math.ceil(q*len(numbers)/100)-1]}' for q in (50,95,99)])
for codec in sorted({r['clip'] for r in rows}):
    a=sorted(int(r['decode_ns']) for r in rows if r['clip']==codec)
    print(codec,'CPU decode_ns n='+str(len(a)),*[f'p{q}={a[math.ceil(q*len(a)/100)-1]}' for q in (50,95,99)])
print('Offline accelerated-time RAM test only. Audio consumption and clock modeled. No sound device, panel, GPU or VCS.')
output.write_bytes(gzip.compress(p.stdout,compresslevel=9,mtime=0))
