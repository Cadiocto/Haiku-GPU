#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read only. Validate native 154 and Iris 44 archives without running target programs."""
import hashlib
import io
from pathlib import Path
import sys
import tarfile
import zipfile

src, native, iris = map(lambda arg: Path(arg).resolve(),sys.argv[1:])
root = src/'experiments/run002'
candidate='90690976ee1ba2c034563f63457906435366bac7'
tree='a24284a24bb62b93c7f180de91f79587d733e6a0'

def require(ok, label):
    if not ok:
        raise SystemExit('FAIL '+str(label))

def sha(b):
    return hashlib.sha256(b).hexdigest()

def verified_zip(path, digest):
    require(sha(path.read_bytes())==digest, path)
    z=zipfile.ZipFile(path)
    require(not z.testzip() and len(z.namelist())==len(set(z.namelist())), path)
    print('ZIP SHA256 CRC OK',path.stat().st_size, digest)
    return z

def rows(raw):
    lines=raw.decode().splitlines()
    out={name:d for d,name in (r.split('  ',1) for r in lines)}
    require(len(out)==len(lines),'duplicate manifest entries')
    return out

def validate(mapping, loader, n):
    require(len(mapping)==n, f'count {len(mapping)} expected {n}')
    for name,d in mapping.items():
        require(sha(loader(name))==d,name)
    return len(mapping)

def source_tar(z,folder,archive,manifest,n):
    m=rows(z.read(folder+manifest+'.sha256'))
    with tarfile.open(fileobj=io.BytesIO(z.read(folder+archive+'.tar.gz')),mode='r:gz') as t:
        regular=[f.name for f in t if f.isfile()]
        require(len(regular)==len(set(regular)),archive)
        require(m.keys()<=set(regular),manifest)
        validate(m, lambda name:t.extractfile(name).read(),n)
    print(manifest,n,'SHA OK')
    return m

with verified_zip(native,'b24de11b87112412adf89111560fd8d32b61bed4d6b3cccb72719d4692f35fc5') as z:
    require(z.read('source.txt').decode()==f'CANDIDATE={candidate}\nTREE={tree}\nRUN_ID=52999329527\nATTEMPT=1\n','candidate')
    print('CANDIDATE',candidate,tree)
    media='native-components/media/'
    desk='native-desktop/'
    direct='native-direct/'
    output={'native-components/':{'HOST':10,'OUTPUTS':9},
        media:{'MEDIA':6,'PLAYER':3,'DECODER':3,'DIRECT-HEADERS':1},
        desk:{'desktop-elf':7,'private-object':1,'console-elf':2},
        direct:{'DIRECT':25},'native-iris/':{'IRIS':7},'native-mesa/':{'MESA':17}}
    count=elf=0
    for folder,files in output.items():
        for name,n in files.items():
            m=rows(z.read(folder+name+'.sha256'))
            count+=validate(m, lambda item:z.read(folder+item),n)
            for item in m:
                h=z.read(folder+item)[:20]
                if h.startswith(b'\x7fELF'):
                    require(h[4:6]==b'\x02\x01' and h[18:]==b'\x3e\x00',item)
                    elf+=1
    print('OUTPUT_RECORDS',count,'ELF64_X86_64',elf,'MANIFESTS',sum(map(len,output.values())))
    validate(rows(z.read(media+'STREAMS.sha256')),lambda item:z.read(media+item),3)
    validate(rows(z.read(direct+'baseline.sha256')),lambda item:z.read(media+item),4)
    print('ADDITIONAL streams=3 baseline=4 OK')
    a=source_tar(z,direct,'direct-source','DIRECT-SOURCES',328)
    source_tar(z,media,'MediaPlayer-source','PLAYER-SOURCES',7)
    source_tar(z,media,'ffmpeg-plugin-source','DECODER-SOURCES',42)
    for name,path in [('N150AVPlayback.h','integration/'),('N150DirectProtocol.h','app_server/'),('RcsGlExchange.h','rcs/')]:
        matches=[digest for key,digest in a.items() if key.endswith('/'+name)]
        require(len(matches)>0 and set(matches)=={sha((root/path/name).read_bytes())},name)
    require(z.read(desk+'desktop.sha256')==(root/'evidence/TL18-LEAD152/dot-native154-independent-desktop.sha256').read_bytes(),'desktop manifest')
    s=rows(z.read(desk+'service.sha256'))
    prefix=''.join('#define N150_'+f+' 1\n' for f in ('DESKTOP_SESSION','DESKTOP_RCS','DESKTOP_VCS',
        'DESKTOP_IRIS','DESKTOP_MEDIA_FILE','DESKTOP_IRIS_PORT','DESKTOP_LIVE_PORTS'))
    with_tiles=prefix+'#define N150_DESKTOP_TILE_FILE 1\n'
    def check_service(filename,body):
        expected=s['src/add-ons/kernel/generic/n150_offscreen_review/'+filename]
        require(expected==sha(body.encode()),filename)
        if filename.endswith('.cpp'):
            alt=sha(body.replace(prefix,with_tiles,1).encode())
            require(alt!=expected and prefix in body,filename)
            print(filename,'TILE_OFF_MATCH='+expected,'TILE_ON_MISMATCH='+alt)
    for file in ('NativeRenderService.cpp','NativeFrameArena.cpp'):
        check_service(file,prefix+(root/'kernel'/file).read_text())
    check_service('RcsContext.cpp',prefix+(root/'rcs/RcsContext.cpp').read_text().replace('#include "Rcs','#include "rcs/Rcs'))
    for file in ('NativeMediaPort.inc','NativeRcsIrisSession.h','NativeRcsIrisVm.h','NativeVcsContext.h','NativeMediaAuthority.h','NativeRcsIrisBacking.h'):
        check_service(file,(root/'kernel'/file).read_text())
    require(not any(k.endswith(('/NativeTileDefaults.cpp','/NativeVp9Probe.h')) for k in s),'unexpected tile inputs')
    print('PROFILE_154 N150_DESKTOP_TILE_FILE=absent NativeTileDefaults=absent NativeVp9Probe=absent')
    print('SERVICE_INPUTS 9/9 DIRECT_HEADERS 3/3 MANIFEST_MATCH 32/32')
    for item in ('native-components/BUILD.txt','native-desktop/console-status.txt','native-mesa/result.txt','native-direct/inputs.txt'):
        for line in z.read(item).decode().splitlines():
            if line.startswith(('TARGET_PROGRAMS_','HARDWARE=','NATIVE_CONSOLE','IRIS_','VCS=','GPU_IMPORT=')):
                print(item,line)
with verified_zip(iris,'d77a4a4cff24a882610f608bf5c4c2edc3e7e40ac87bb985a00d1f608b7a85d9') as z:
    validate(rows(z.read('SHA256SUMS')),z.read,173)
    print('IRIS_44 173/173 OK')
