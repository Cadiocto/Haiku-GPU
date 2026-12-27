#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""In-memory controls only. No OS, ISO, bootloader or real artifact needed."""
from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import runpy
import struct
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch
import zipfile

v = SimpleNamespace(**runpy.run_path(str(Path(__file__).with_name('verify-live-extra.py'))))
FAKE = b'unit-test-only:' + bytes(range(230))*3
SOURCE, PARENT, RUN, NUMBER = 'a'*40, 'b'*40, 1000000000, 100000


class Blob:
    def __init__(self, data):
        self.data = bytes(data)

    def is_file(self):
        return True

    def stat(self):
        return SimpleNamespace(st_size=len(self.data))

    def open(self, mode):
        return io.BytesIO(self.data)

    def read_bytes(self):
        return self.data


def sectors(bits=12, fault=''):
    # No executable code and no filesystem payload outside the FAT fixture.
    n, f = {12: (40, 1), 16: (5000, 21), 32: (66560, 520)}[bits]
    raw = bytearray((n+2)*512)
    raw[510:512] = raw[1022:1024] = b'\x55\xaa'
    for pos, typ, start, size in [(446, 0xef, 1, n), (462, 0xeb, n+1, 1)]:
        raw[pos+4] = typ
        struct.pack_into('<II', raw, pos+8, start, size)
    struct.pack_into('<HBHBHHBH', raw, 512+11, 512, 1, 1, 1, 0 if bits == 32 else 16,
                     0 if bits == 32 else n, 0xf8, 0 if bits == 32 else f)
    struct.pack_into('<II', raw, 512+32, n, f)
    struct.pack_into('<I', raw, 512+44, 7)
    root = 512*(2 + f)
    start = root + (0 if bits == 32 else 512)
    def offset(c):
        return start+(c-2)*512
    def fat(c, value):
        pos = 1024+c*bits//8
        if bits == 12:
            value = (value & 4095) << (4*(c&1))
        for i in range(4 if bits == 32 else 2):
            raw[pos+i] |= value >> (8*i) & 255
    def entry(pos, name, first, size=0):
        struct.pack_into('<11sB14xHI', raw, pos, name, 32 if size else 16, first, size)
    entry(offset(7) if bits == 32 else root, b'EFI        ', 2)
    entry(offset(2), b'BOOT       ', 3)
    entry(offset(3), b'BOOTX64 EFI', 4, len(FAKE))
    if fault == 'duplicate':
        entry(offset(3)+32, b'BOOTX64 EFI', 4, len(FAKE))
    raw[offset(4):offset(4)+512] = FAKE[:512]
    raw[offset(5):offset(5)+len(FAKE)-512] = FAKE[512:]
    fat(4, 4 if fault == 'cycle' else 0xfffffff if fault == 'short' else 5)
    fat(5, 0xfffffff)
    if fault == 'damaged':
        raw[offset(5)+8] ^= 1
    if fault == 'extent':
        struct.pack_into('<I', raw, 446+12, n+20)
    if fault == 'signature':
        raw[511] = 0
    return raw


def fake_elf(tokens):
    data = b'host synthetic\0' + b'\0'.join(tokens)
    header = struct.pack('<16sHHIQQQIHHHHHH', b'\x7fELF\x02\x01\x01', 3, 62, 1,
                         0, 64, 0, 0, 64, 56, 1, 0, 0, 0)
    phdr = struct.pack('<IIQQQQQQ', 1, 5, 120, 0, 0, len(data), len(data), 1)
    return header + phdr + data


def zipped(files):
    stream = io.BytesIO()
    with zipfile.ZipFile(stream, 'w') as archive:
        for name, content in files.items():
            archive.writestr(name, content)
    return Blob(stream.getvalue())


def fixture():
    image = sectors()
    revision = 'd'*64
    marker = f'KERNEL_SHA256={revision}\nGOP_KERNEL_STATIC=PASS\nGOP_REAL_REGISTRATION=NOT_TESTED\n'
    path = '/home/runner/work/Haiku-GPU/Haiku-GPU/os/generated.x86_64/objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi'
    row = v.sha(FAKE) + '  ' + path + '\n'
    receipt = 'NATIVE_EFI_LOADER_PATH=' + path + '\n' + row
    events = ('OFFLINE_BCS0_PIPELINE HOST_QUALIFICATION CP35_BASELINE_REPLAY BCS0_SOURCE_STAGING '
              'NATIVE_BCS0_BUILD NATIVE_OUTPUT_RC2 STATIC_HPKG EFI_ESP LIVE_ISO_GENERATION').split()
    identity = f'RENKUOS_SOURCE_SHA={v.PIN}\nRUN_ID={RUN}\n'
    build = (f'BUILD_SOURCE_SHA={SOURCE}\nBUILD_SOURCE_PARENT={PARENT}\nCROSS_COMPILER_IMAGE={v.TOOLCHAIN}\n'
             f'RUN_NUMBER={NUMBER}\nNATIVE_TARGETS=9\nIMAGE_TARGET=@minimum-anyboot\n' + identity)
    result = (''.join(key+'=PASS\n' for key in events) + identity + f'SOURCE_SHA={SOURCE}\n'
              'ISO_BOOT=NOT_RUN\nQEMU_OVMF=NOT_RUN\nPHYSICAL_GPU=NOT_RUN\nHARDWARE_ACCEPTANCE=NOT_CLAIMED\n'
              'ISO_STATE=GENERATED_FOR_SEPARATE_HARDWARE_REVIEW\nOWNER_APPROVAL=REQUIRED_FOR_ANY_PHYSICAL_ATTEMPT\n'
              + receipt)
    common = {v.BUILD: build, v.RESULT: result, v.ISO+'.sha256': v.sha(image)+'  /runner/out/'+v.ISO+'\n'}
    live = {**common, v.ISO: bytes(image)}
    hpkg = [*v.TARGETS, v.DRIVERS+'dev/graphics/'+v.DRIVER, 'kernel_x86_64', 'servers/app_server']
    diagnostics = {
        **common,
        'REPOSITORY-INTEGRITY.txt': f'REPOSITORY={v.REPO}\nBRANCH={v.BRANCH}\nHEAD={SOURCE}\nCANDIDATE_SHA={SOURCE}\n'
                                    f'RENKUOS_PIN={v.PIN}\nWORKTREE=clean\nPARENT={PARENT}\nCANDIDATE_PARENT={PARENT}\n',
        'RENKUOS-PIN.txt': f'RENKUOS_SOURCE_SHA={v.PIN}\nRENKUOS_WORKTREE=clean\n',
        'BCS0-BUILD-STATUS.txt': 'NATIVE_BCS0_BUILD_EXIT_CODE=0\nNATIVE_BCS0_BUILD=PASS\nMINIMUM_ANYBOOT_BUILD=PASS\n',
        'BCS0-ISO-SIZE-BYTES.txt': str(len(image))+'\n',
        'BCS0-OFFLINE-STATUS.txt': 'OFFLINE_FINALIZATION_EXIT_CODE=0\nOFFLINE_BCS0_PIPELINE=PASS\n',
        'FULL-PROJECT-HOST-STATUS.txt': 'FULL_PROJECT_HOST=PASS\n',
        'BCS0-NATIVE-RC2-STATUS.txt': 'NATIVE_OUTPUT_RC2=PASS\nELF64_X86_64=9/9\nRC2_ACCELERANTS=2/2\n',
        'BCS0-EFI-LOADER.txt': receipt,
        'BCS0-ESP-VERIFY.log': 'PASS: EFI boot partition BOOTX64.EFI matches the compiled loader\n' + row + 'ISO_SHA256='+v.sha(image)+'\nRUNTIME_CLOSURE=PASS\n',
        'native/KERNEL-SHA256': revision + '  kernel_x86_64\n',
        'BCS0-NATIVE-RC2-VERIFY.log': revision + '  kernel_x86_64\n',
        'package-static/GOP-KERNEL-STATIC.txt': marker,
        'package-static/HPKG-PATHS.txt': '\n'.join(hpkg)+'\n',
        'BCS0-PACKAGE-VERIFY.log': marker + 'CP37D_STATIC_PACKAGE=PASS\nSTOCK_KERNEL_DRIVER_IN_HPKG=ABSENT\nAPP_SERVER=PRESERVED\nRC2_BASELINE=3/3_MATCHED\n',
        'native/BCS0-NATIVE-INVENTORY.txt': 'NATIVE_TARGET_COUNT=9\nNATIVE_ELF_ABI=ELF64_X86_64\nRC2_ACCELERANTS=2/2_IDENTICAL\n',
        'RC2-BASELINE-SOURCE.txt': 'RC2_BASELINE_RUN=50750119798\nRC2_BASELINE_ARTIFACT=renku-n150-24\nRC2_BASELINE_SHA256SUMS=PASS\nRC2_ACCELERANT_MANIFEST=2/2_IDENTICAL\nRENKUOS_SOURCE_SHA='+v.PIN+'\n',
        'native/BCS0-NATIVE-STACK.txt': ''.join(s+': functions=7 max_fixed_frame=512 bytes\n' for s in v.STACK)
            + '  probe_frame=512 bytes\n  probe_direct_in_module_chain_estimate=800 bytes\n  openProbe_frame=120 bytes\n'
              '  open_to_probe_chain_estimate=928 bytes\n  TL12_PREIMAGE_EDGE=park -> saveOriginal pc=0x88\n  TL12_PREIMAGE_EDGE=park -> sealReturn pc=0x99\nNATIVE_BCS0_STACK_AUDIT=PASS\n',
    }
    for path, tokens in v.TARGETS.items():
        name = path.split('/')[-1]
        diagnostics['native/'+name] = fake_elf([*tokens, name.encode()])
        diagnostics['native/BCS0-NATIVE-INVENTORY.txt'] += 'ELF64_X86_64 PASS '+name+'\n'
    comparison = ''
    baseline = {}
    for name in v.RC2:
        content = diagnostics.get('native/'+name, b'fake baseline driver')
        diagnostics['package-static/'+name+'.baseline'] = content
        baseline[name] = v.sha(content)
        comparison += v.sha(content) + '  ' + ('RC2-baseline/' if name == 'intel_extreme' else v.ACCEL) + name + '\n'
    diagnostics['package-static/RC2-BASELINE-COMPARISON.txt'] = comparison
    return live, diagnostics, baseline


def inputs(live, evidence):
    live['SHA256SUMS'] = ''.join(v.sha(item if isinstance(item, bytes) else item.encode())+'  out/'+name+'\n'
                                for name, item in (live | evidence).items()
                                if name not in ('SHA256SUMS', 'BCS0-OFFLINE-STATUS.txt'))
    return SimpleNamespace(live=zipped(live), evidence=zipped(evidence), iso=Blob(live[v.ISO]),
                           source=SOURCE, run=RUN, number=NUMBER, github=None)


def run_pair(args, refs, original=False):
    with redirect_stdout(io.StringIO()):
        if original:
            # Optional direct comparison with the separately supplied task.
            with patch.object(sys, 'argv', [ORIGINAL, args.live.open('rb'), args.evidence.open('rb'),
                                            args.source, str(args.run)]):
                runpy.run_path(ORIGINAL, run_name='__main__')
        with zipfile.ZipFile(args.live.open('rb')) as a, zipfile.ZipFile(args.evidence.open('rb')) as b:
            # Only these in-memory unit tests use stand-in RC2 digests.
            with patch.dict(v.RC2, refs):
                v.check_run(a, b, args)


class Tests(unittest.TestCase):
    def test_fat_types(self):
        for bits in (12, 16, 32):
            with self.subTest(bits=bits):
                self.assertEqual(v.loader_from_iso(Blob(sectors(bits))), v.sha(FAKE))

    def test_fat_controls(self):
        for fault in ('signature', 'duplicate', 'cycle', 'short', 'extent'):
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                v.loader_from_iso(Blob(sectors(fault=fault)))
        self.assertNotEqual(v.loader_from_iso(Blob(sectors(fault='damaged'))), v.sha(FAKE))

    def test_reference(self):
        live, evidence, refs = fixture()
        run_pair(inputs(live, evidence), refs, bool(ORIGINAL))

    def test_prompt(self):
        live, evidence, refs = fixture()
        name = 'BCS0-ESP-VERIFY.log'
        evidence[name] = 'fssh:/> ' + evidence[name]
        run_pair(inputs(live, evidence), refs, bool(ORIGINAL))
        for bad in ('FAIL ', 'fssh:/> FAIL ', 'fssh:/> fssh:/> '):
            evidence[name] = bad + fixture()[1][name]
            with self.assertRaisesRegex(ValueError, 'ESP verify log'):
                run_pair(inputs(live, evidence), refs, bool(ORIGINAL))

    def test_controls(self):
        controls = [
            ('native/BCS0-NATIVE-STACK.txt', 'sealReturn', 'sealClosed', 'preimage call'),
            ('native/BCS0-NATIVE-STACK.txt', 'saveOriginal', 'savePrevious', 'preimage call'),
            ('package-static/HPKG-PATHS.txt', 'servers/app_server',
             'servers/app_server\nadd-ons/kernel/drivers/dev/graphics/intel_extreme_other', 'Intel driver'),
            ('package-static/HPKG-PATHS.txt', 'servers/app_server', 'servers/app_server\nn150_render', 'out-of-scope'),
            ('package-static/HPKG-PATHS.txt', 'bin/n150-report', 'bin/other-report', 'HPKG member'),
            ('native/'+v.MODULE, b'\x7fELF', b'\x7fBAD', 'ELF64 LSB'),
            ('native/n150_display_owner', b'scanout-gate/v3', b'scanout-gate/v2', 'markers'),
            ('native/'+v.MODULE, b'candidate_46d4_profile/v5', b'candidate_46d4_profile/v4', 'markers'),
            ('native/'+v.MODULE, b'n150_platform_46d4_contract/v6', b'n150_platform_46d4_contract/v5', 'markers'),
            ('native/n150_platform_46d4_contract', b'n150_platform_46d4_contract/v6',
             b'n150_platform_46d4_contract/v5', 'markers'),
            ('native/'+v.MODULE, b'ggtt-gate/v4', b'ggtt-gate/v3', 'legacy GGTT'),
            ('native/n150_display_owner', b'ggtt-gate/v4', b'ggtt-gate/v3', 'legacy GGTT'),
            ('native/BCS0-NATIVE-STACK.txt', '928 bytes', '929 bytes', 'probe chain'),
            ('native/BCS0-NATIVE-STACK.txt', '512 bytes', '4097 bytes', 'max fixed frame'),
            ('package-static/intel_extreme.accelerant.baseline', b'host synthetic', b'unexpected', 'RC2 baseline'),
            ('BCS0-NATIVE-RC2-VERIFY.log', 'd'*64, 'e'*64, 'Stage 5'),
            ('BCS0-ESP-VERIFY.log', v.sha(FAKE), 'e'*64, 'ESP verify log'),
            (v.BUILD, 'RUN_NUMBER='+str(NUMBER), 'RUN_NUMBER=123', 'RUN_NUMBER'),
        ]
        for key, old, new, error in controls:
            live, evidence, refs = fixture()
            self.assertIn(old, evidence[key])
            evidence[key] = evidence[key].replace(old, new)
            if key in live:
                live[key] = evidence[key]
            with self.subTest(key=key, error=error), self.assertRaisesRegex(ValueError, error):
                run_pair(inputs(live, evidence), refs, bool(ORIGINAL))

    def test_extracted(self):
        live, evidence, refs = fixture()
        args = inputs(live, evidence)
        args.iso = Blob(sectors(fault='damaged'))
        with self.assertRaisesRegex(ValueError, 'extracted ISO digest'):
            run_pair(args, refs)
        live[v.ISO] = bytes(sectors(fault='damaged'))
        name = v.ISO + '.sha256'
        live[name] = evidence[name] = v.sha(live[v.ISO])+'  /runner/out/'+v.ISO+'\n'
        with self.assertRaisesRegex(ValueError, 'EFI SHA/name'):
            run_pair(inputs(live, evidence), refs, bool(ORIGINAL))

    def test_github(self):
        live, evidence, _ = fixture()
        args = inputs(live, evidence)
        run = dict(id=RUN, run_number=NUMBER, run_attempt=2, head_sha=SOURCE,
                   name='CP37-D BCS0 Offline Pipeline', path='.github/workflows/n150-offline-pipeline.yml',
                   head_branch=v.BRANCH, repository={'full_name':v.REPO}, event='push',
                   status='completed', conclusion='success', run_started_at='2026-01-02T18:00:00Z',
                   updated_at='2026-01-02T18:30:00Z')
        records = [dict(id=i, name=prefix+str(NUMBER), size_in_bytes=path.stat().st_size,
                        expired=False, created_at='2026-01-02T18:29:00Z', expires_at='2026-02-02T18:29:00Z',
                        digest='sha256:'+v.file_sha(path), workflow_run=dict(id=RUN, head_sha=SOURCE, head_branch=v.BRANCH))
                   for i, (path, prefix) in enumerate([(args.live, 'RenkuOS-N150-BCS0-Live-'),
                                                       (args.evidence, 'CP37D-BCS0-offline-evidence-')], 1)]
        def check():
            args.github = [Blob(json.dumps(obj).encode()) for obj in [run, {'artifacts':records}]]
            with redirect_stdout(io.StringIO()):
                v.check_github(args)
        check()
        del run['repository']
        run['html_url'] = f'https://github.com/{v.REPO}/actions/runs/{RUN}'
        check()
        with patch.dict(run, {'conclusion': 'failure'}), self.assertRaises(ValueError):
            check()
        with patch.dict(run, {'html_url':'https://github.com/other/run'}), self.assertRaises(ValueError):
            check()
        for key, wrong in [('created_at', '2026-01-02T16:00:00Z'), ('size_in_bytes', 0),
                           ('digest', 'sha256:'+'1'*64), ('expired', True), ('id', 1)]:
            with self.subTest(key=key), patch.dict(records[1], {key:wrong}), self.assertRaises(ValueError):
                check()


if __name__ == '__main__':
    ORIGINAL = sys.argv.pop() if len(sys.argv) == 2 and sys.argv[1].endswith('verify-live.py') else None
    unittest.main(verbosity=2)
