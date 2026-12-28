#!/usr/bin/env python3
"""Verify the frozen GitHub Actions diagnostic ZIP and optionally the original Live archive."""
from pathlib import Path
from hashlib import sha256
from zipfile import ZipFile
from sys import argv

build='a8926e805e5b8804ea036a076e5a69f46060e57b'
diag='13e579bf766391013ecff91956d1733759c64f8b7b00053e66d1ecd924c6c378'
archive='66ad91aa57ddd830ffe3e5e74fd33db3fd33df1064b2a82bd5cf860798504920'
iso='4fb52d9813f137f4f782cd0bb9a2e5bd31ad0743f8dd94773a62c008ee251856'

def verify(ok, msg):
    if not ok:
        raise SystemExit('FAIL '+msg)

def stream(f, size, expected, what):
    n=0
    h=sha256()
    for chunk in iter(lambda: f.read(1024*1024),b''):
        n+=len(chunk)
        h.update(chunk)
    verify(n==size and h.hexdigest()==expected,what)
    print('PASS', what, n, h.hexdigest())

def check(path, size, sha):
    with Path(path).open('rb') as f:
        stream(f,size,sha,Path(path).name)

verify(len(argv) in (2,3),'usage: verify117.py EVIDENCE.zip [GITHUB-ISO.zip | LIVE.iso]')
check(argv[1],1419906,diag)
with ZipFile(argv[1]) as z:
    verify(len(z.namelist())==len(set(z.namelist()))==109 and z.testzip() is None,'inventory/CRC')
    def lines(name, *wanted):
        data=z.read(name).decode().splitlines()
        for w in wanted:
            verify(data.count(w)==1,name+' '+w)
    lines('BCS0-BUILD.txt','BUILD_SOURCE_SHA='+build,'RUN_ID=52293817883','RUN_NUMBER=117','NATIVE_TARGETS=9')
    lines('CP37D-BCS0-RESULT.txt','SOURCE_SHA='+build,'OFFLINE_BCS0_PIPELINE=PASS',
        'HOST_QUALIFICATION=PASS','CP35_BASELINE_REPLAY=PASS','NATIVE_BCS0_BUILD=PASS',
        'STATIC_HPKG=PASS','EFI_ESP=PASS','LIVE_ISO_GENERATION=PASS','BOOT_PROFILE=TL17_M2_BATCH4',
        'QEMU_OVMF=PASS','PHYSICAL_GPU=NOT_RUN','HARDWARE_ACCEPTANCE=NOT_CLAIMED')
    lines('BCS0-HOST-STATUS.txt','CP37D_BCS0_HOST_EXIT_CODE=0')
    lines('FULL-PROJECT-HOST-STATUS.txt','FULL_PROJECT_HOST_EXIT_CODE=0')
    lines('BCS0-PACKAGE-VERIFY.log','APP_SERVER=PRESERVED','RC2_BASELINE=3/3_MATCHED')
    lines('BCS0-ISO-SIZE-BYTES.txt','323813376')
    verify(z.read('RenkuOS-N150-BCS0-Live.iso.sha256').decode().split()[0]==iso,'ISO declaration')
    lines('BCS0-QEMU-VERIFY.log','CP37D_QEMU_OVMF_USB_FOREIGN_GPU=PASS','M2_GUEST_BUILD='+build)
    lines('BCS0-QEMU-GUEST-REPORT.txt','candidate_m2_v2=NOT_RUN build='+build)
    verify(sha256(z.read('BCS0-QEMU-GUEST-REPORT.txt')).hexdigest()=='70e8789b886ef8edbb2216e4ec5f922b84d0e702e698b26ae41283f1e09b3ffe','guest report')
    bins=[row.split()[-1] for row in z.read('native/BCS0-NATIVE-INVENTORY.txt').decode().splitlines() if row.startswith('ELF64_X86_64 PASS ')]
    verify(len(set(bins))==len(bins)==9,'native count')
    for b in bins:
        raw=z.read('native/'+b)
        verify(raw[:6]==b'\x7fELF\x02\x01' and raw[18:20]==b'\x3e\x00',b)
    for b in ['n150-candidate-report','n150_offscreen_review']:
        verify(build.encode() in z.read('native/'+b),b+' build')
    for row in z.read('native/RC2-ACCELERANT-EXPECTED.txt').decode().splitlines():
        h,name=row.split()
        verify(sha256(z.read('native/'+name)).hexdigest()==h,name)
    print('PASS 109 CRC, 9 ELF, BUILD, 2 RC2 accelerants, host, foreign QEMU NOT_RUN')
if len(argv)==2:
    print('Live ISO bytes not provided. Manifest only:',iso)
elif argv[2].lower().endswith('.iso'):
    check(argv[2],323813376,iso)
else:
    check(argv[2],323826609,archive)
    with ZipFile(argv[2]) as z:
        names=[p for p in z.namelist() if p.lower().endswith('.iso')]
        verify(len(names)==1,'unique ISO')
        with z.open(names[0]) as f:
            stream(f,323813376,iso,names[0])
