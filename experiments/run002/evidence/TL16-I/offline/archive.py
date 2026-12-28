# SPDX-License-Identifier: MIT
"""Strict archive inventory, all-member checksums, CI stages and foreign-VGA report."""
import hashlib
from pathlib import Path
import re
import runpy
import shutil
import stat
import zipfile

from identity import digest, require

ISO = 'RenkuOS-N150-BCS0-Live.iso'
BUILD = 'BCS0-BUILD.txt'
RESULT = 'CP37D-BCS0-RESULT.txt'
STATUS = 'BCS0-OFFLINE-STATUS.txt'
LIVE = {ISO, ISO+'.sha256', BUILD, RESULT, 'SHA256SUMS'}
DIAG = set("""
BCS0-BUILD-STATUS.txt BCS0-BUILD.txt BCS0-EFI-LOADER.txt BCS0-BUILD-TOOL-LIBS.txt
BCS0-ESP-VERIFY.log BCS0-HOST-ATTRIBUTE-STORAGE.txt BCS0-HOST-STATUS.txt
BCS0-ISO-FILE.txt BCS0-ISO-SIZE-BYTES.txt BCS0-MINIMUM-ANYBOOT-INNER.log
BCS0-NATIVE-CONTAINER-SESSION.log BCS0-NATIVE-JAM-DRYRUN.log BCS0-NATIVE-JAM-INNER.log
BCS0-NATIVE-RC2-STATUS.txt BCS0-NATIVE-RC2-VERIFY.log BCS0-OFFLINE-STATUS.txt
BCS0-OFFLINE-FINALIZE.log BCS0-PACKAGE-VERIFY.log BCS0-STAGED-SOURCE.txt
BCS0-STAGING-STATUS.txt BCS0-host-tests.log BCS0-staging.log CP35-BASELINE-STATUS.txt
CP35-baseline-replay.log FULL-PROJECT-HOST-STATUS.txt CP37D-BCS0-RESULT.txt
FULL-PROJECT-host-tests.log RC2-BASELINE-SOURCE.txt RENKUOS-PIN.txt REPOSITORY-INTEGRITY.txt
RenkuOS-N150-BCS0-Live.iso.sha256 native/BCS0-NATIVE-INVENTORY.txt
native/BCS0-NATIVE-STACK.txt native/KERNEL-SHA256 native/RC2-ACCELERANT-EXPECTED.txt
native/RC2-ACCELERANT-SHA256.txt package-static/GOP-KERNEL-STATIC.txt
package-static/HPKG-PATHS.txt package-static/RC2-BASELINE-COMPARISON.txt
package-static/intel_extreme.accelerant.baseline package-static/intel_extreme.baseline
package-static/intel_extreme_n150.accelerant.baseline BCS0-QEMU-VERIFY.log
BCS0-QEMU-HOST.log BCS0-QEMU-SERIAL.log BCS0-QEMU-GUEST-REPORT.txt
""".split())
for target in ('intel_extreme.accelerant intel_extreme_n150.accelerant intel_extreme_n150_candidate '
               'n150-candidate-report n150-report n150_display_owner n150_offscreen_review '
               'n150_platform_46d4_contract n150_run002').split():
    for suffix in ('', '.dynamic', '.elf-header', '.file', '.path', '.strings', '.symbols'):
        DIAG.add('native/'+target+suffix)


def inventory(z, expected):
    names = z.namelist()
    require(len(names) == len(set(names)) and set(names) == expected,
            'unexpected archive inventory '+str(set(names) ^ expected))
    for f in z.infolist():
        require(f.orig_filename == f.filename and not f.flag_bits & 1 and
                stat.S_IFMT(f.external_attr >> 16) in (0, stat.S_IFREG) and
                f.compress_type in (zipfile.ZIP_DEFLATED, zipfile.ZIP_STORED) and
                f.file_size <= (1024**3 if f.filename == ISO else 128*1024**2) and
                (f.file_size or f.filename == 'BCS0-QEMU-SERIAL.log'),
                'unsafe or empty member '+f.filename)


def verify_manifest(a, b):
    hashes = {}
    for row in a.read('SHA256SUMS').decode('ascii').splitlines():
        m = re.fullmatch(r'([a-f0-9]{64})  out/(.+)', row)
        require(m and m[2] not in hashes, 'malformed or duplicate checksum')
        hashes[m[2]] = m[1]
    require(set(hashes) == (set(a.namelist()) | set(b.namelist())) - {'SHA256SUMS', STATUS},
            'manifest coverage')
    for z in (a, b):
        for name in sorted(set(hashes) & set(z.namelist())):
            with z.open(name) as f:
                require(hashlib.file_digest(f, 'sha256').hexdigest() == hashes[name],
                        'manifest hash '+name)
    print('SHA256SUMS_MATCH', len(hashes), 'distinct entries, both copies of shared files')
    return hashes[ISO]


def stages(b, parent):
    def lines(name):
        return b.read(name).decode().splitlines()

    def check(name, *markers):
        rows = lines(name)
        for marker in markers:
            require(rows.count(marker) == 1, name+' missing or duplicate '+marker)
        print(name, *markers)

    exact = {
        STATUS: 'OFFLINE_FINALIZATION_EXIT_CODE=0 OFFLINE_BCS0_PIPELINE=PASS',
        'BCS0-HOST-STATUS.txt': 'CP37D_BCS0_HOST_EXIT_CODE=0 CP37D_BCS0_HOST=PASS CXX_UBSAN=PASS PYTHON_REGRESSIONS=PASS',
        'FULL-PROJECT-HOST-STATUS.txt': 'FULL_PROJECT_HOST_EXIT_CODE=0 FULL_PROJECT_HOST=PASS',
        'CP35-BASELINE-STATUS.txt': 'CP35_BASELINE_REPLAY_EXIT_CODE=0 CP35_BASELINE_REPLAY=PASS',
        'BCS0-STAGING-STATUS.txt': 'BCS0_SOURCE_STAGING_EXIT_CODE=0 BCS0_SOURCE_STAGING=PASS',
        'BCS0-BUILD-STATUS.txt': 'NATIVE_BCS0_BUILD_EXIT_CODE=0 NATIVE_BCS0_BUILD=PASS MINIMUM_ANYBOOT_BUILD=PASS',
        'BCS0-NATIVE-RC2-STATUS.txt': 'NATIVE_OUTPUT_RC2_EXIT_CODE=0 NATIVE_OUTPUT_RC2=PASS ELF64_X86_64=9/9 RC2_ACCELERANTS=2/2',
    }
    for name, value in exact.items():
        require(lines(name) == value.split(), 'stage status '+name)
    check('REPOSITORY-INTEGRITY.txt', 'CANDIDATE_PARENT='+parent, 'PARENT='+parent,
          'INITIAL_CP37D_HEAD=202bcd632eebcce1490c5a524513359ba3b8bdbc',
          'SOURCE_CHECKPOINT=55d88ab75c4ad4a69153d2ba7fb308581c022166')
    check('BCS0-STAGED-SOURCE.txt', 'BCS0_SOURCE_STAGE=PASS', 'BCS0_IMAGE_STAGE=PASS',
          'RENDERER=EXCLUDED', 'RCS=EXCLUDED', 'BUFFERLAB=EXCLUDED')
    check('BCS0-staging.log', 'BCS0_BOOT_PROFILE=M2_FILL_COPY_FILL', 'CP37D_BCS0_STAGING=PASS')
    check('BCS0-NATIVE-RC2-VERIFY.log', 'CP37D_BCS0_NATIVE_OUTPUTS=PASS')
    check('BCS0-host-tests.log', 'CP37D_BCS0_HOST_QUALIFICATION=PASS',
          'PASS M2 boot model: 4 sessions, 12 ordered BLTs, one release per session')
    check('FULL-PROJECT-host-tests.log', 'PASS M2 Linux model service runs=4')
    for log, marker, minimum in (
            ('BCS0-host-tests.log', r'PASS: M2 foreign VGA, strict build-bound NOT_RUN, (\d+) negative mutations', 39),
            ('BCS0-host-tests.log', r'PASS M2 ioctl \+ shell \+ classifier: 7 modeled boots, (\d+) corruptions rejected', 269),
            ('FULL-PROJECT-host-tests.log', r'PASS M2 Linux model --client runs=(\d+)', 1),
            ('FULL-PROJECT-host-tests.log', r'PASS M2 Linux model --faults runs=(\d+)', 15)):
        row, = [s for s in lines(log) if re.fullmatch(marker, s)]
        require(int(re.fullmatch(marker, row)[1]) >= minimum, 'insufficient cases '+row)
        print(log, row)
    check('BCS0-PACKAGE-VERIFY.log', 'BCS0_AGP_MANAGER=PRESENT', 'BCS0_GART_BACKEND=ABSENT')
    check('native/BCS0-NATIVE-STACK.txt', '  M2_LAUNCH_TO_PREPARE_BLT=PASS M1_REACHABLE=no',
          'NATIVE_BCS0_STACK_AUDIT=PASS')
    dry = b.read('BCS0-NATIVE-JAM-DRYRUN.log')
    require(all(x in dry for x in (b'CandidateM2.cpp', b'Run002ReportDriver.cpp', b'CandidateBootExercise.cpp'))
            and not re.search(rb'NativeRenderDriver.cpp|NativeRenderService.cpp|N150RenderAdapter.cpp|'
                              rb'Run002Rcs.cpp|NativeRcsGgtt.cpp|PinnedRcsMemory.cpp|n150-render-client.cpp|'
                              rb'BufferLabDriver.cpp', dry), 'native target isolation')
    result = ('OFFLINE_BCS0_PIPELINE HOST_QUALIFICATION CP35_BASELINE_REPLAY BCS0_SOURCE_STAGING '
              'NATIVE_BCS0_BUILD NATIVE_OUTPUT_RC2 STATIC_HPKG EFI_ESP LIVE_ISO_GENERATION').split()
    require(lines(RESULT)[:len(result)] == [s+'=PASS' for s in result] and len(lines(RESULT)) == 22,
            'final pipeline result')


def archives(inputs, parent, src):
    with zipfile.ZipFile(inputs/'live.zip') as a, zipfile.ZipFile(inputs/'diagnostics.zip') as b:
        inventory(a, LIVE)
        inventory(b, DIAG)
        iso_hash = verify_manifest(a, b)
        stages(b, parent)
        rc2 = (src/'experiments/run002/evidence/RC2-image.sha256').read_bytes().splitlines()
        for name in ('native/RC2-ACCELERANT-SHA256.txt', 'native/RC2-ACCELERANT-EXPECTED.txt'):
            require(b.read(name).splitlines() == rc2[1:] and len(rc2) == 3, 'RC2 record '+name)
        print('RC2_ACCELERANT_MANIFEST=2/2')
        with a.open(ISO) as stream, open(ISO, 'xb') as out:
            shutil.copyfileobj(stream, out, length=1024**2)
        require(digest(Path(ISO)) == iso_hash, 'extracted ISO')
        Path('ISO.sha256').write_text(iso_hash+'  '+ISO+'\n')
        print('ISO_SHA256', iso_hash)


def qemu(diag, sha, src):
    with zipfile.ZipFile(diag) as z:
        def logged(name):
            return z.read('BCS0-QEMU-'+name)
        report = logged('GUEST-REPORT.txt')
        validator = runpy.run_path(str(src/'experiments/run002/boot/verify-guest-report-bcs0.py'))
        require(validator['verify'](report.decode('ascii'), sha), 'QEMU report')
        log = logged('VERIFY.log').decode().splitlines()
        h = hashlib.sha256(report).hexdigest()
        path = r'(/[a-zA-Z0-9._/-]+/cp37d-m2-foreign/)'
        m = re.fullmatch(h+'  '+path+r'RENKU-N150-RUN002\.txt', log[-3])
        require(m and log[-4] == 'BCS0_GUEST_REPORT=PASS (OVMF USB, foreign VGA, strict NOT_RUN, 0/0)'
                and log[-2:] == ['M2_GUEST_BUILD='+sha, 'CP37D_QEMU_OVMF_USB_FOREIGN_GPU=PASS'],
                'QEMU report hash, BUILD or validator result')
        hpkg_size = Path('haiku.hpkg').stat().st_size
        before = z.read('BCS0-OFFLINE-FINALIZE.log').decode()
        pristine = 'CP37D_HOST_HPKG_EXTRACTION=PASS path='+m[1].removesuffix('cp37d-m2-foreign/')
        require(before.count(pristine+f'cp37d-pristine/haiku.hpkg size={hpkg_size}\n') == 1,
                'pristine package size')
        iso_path = z.read(ISO+'.sha256').decode().strip().split('  ')[1]
        for marker in (iso_path+': OK',
                       f'CP37D_HOST_HPKG_EXTRACTION=PASS path={m[1]}haiku.hpkg size={hpkg_size}',
                       f'CP37D_AFTER_BOOT_REPORT_EXTRACTION=PASS path={m[1]}RENKU-N150-RUN002.txt size={len(report)}',
                       'M2_GUEST_BUILD='+sha, 'CP37D_QEMU_OVMF_USB_FOREIGN_GPU=PASS'):
            require(sum(r in (marker, 'fssh:/> '+marker) for r in log) == 1, marker)
        require('\n'.join(log) in before and before.count(iso_path+': OK') == 2, 'finalized guest receipt')
        host = logged('HOST.log')
        require(b'QEMU ' in host and b'monitor' in host, 'QEMU monitor')
        for part in ('VERIFY.log', 'HOST.log', 'SERIAL.log', 'GUEST-REPORT.txt'):
            data = logged(part)
            Path('BCS0-QEMU-'+part).write_bytes(data)
            print('GUEST_FILE', part, len(data), hashlib.sha256(data).hexdigest())
        print('CI_QEMU_RECEIPT=PASS', 'BUILD='+sha, 'FOREIGN_VGA=NOT_RUN DMA=NOT_STARTED GPU=NONE')
        print('QEMU_REBOOTED_LOCALLY=no PHYSICAL_GPU=NOT_TESTED')
