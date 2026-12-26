#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read the two downloaded Actions artifacts as ZIP. Never mount or run the ISO."""
import hashlib
from pathlib import PurePosixPath as Path
import re
import sys
import zipfile

ISO = 'RenkuOS-N150-BCS0-Live.iso'
PIN = '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d'
OLD = 'f88b6f422a0cca7d704de8b348f6e80aeef15b8dd0df529ecb613dbd61518c24'


def check(cond, what):
    if not cond:
        raise SystemExit('REJECT ' + what)


def digest(z, name):
    with z.open(name) as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def items(z):
    names = [entry.filename for entry in z.infolist() if not entry.is_dir()]
    check(len(names) == len(set(names)), 'duplicate archive entry')
    return set(names)


def expect(z, file, pairs):
    lines = z.read(file).decode('utf-8').splitlines()
    for key, value in pairs.items():
        check([s for s in lines if s.startswith(key + '=')] == [key + '=' + value],
              file + ': ' + key)


def main():
    if len(sys.argv) != 5:
        raise SystemExit('python3 verify-live.py LIVE.zip EVIDENCE.zip FULL_BUILD_SHA RUN_ID')
    _, live, proof, source, run = sys.argv
    check(re.fullmatch('[0-9a-f]{40}', source) and re.fullmatch('[1-9][0-9]*', run),
          'supply full source SHA and numeric run ID')
    with zipfile.ZipFile(live) as a, zipfile.ZipFile(proof) as b:
        ai, bi = items(a), items(b)
        check(ISO in ai and 'SHA256SUMS' in ai and 'CP37D-BCS0-RESULT.txt' in ai,
              'wrong Live archive')
        manifest = {}
        for line in a.read('SHA256SUMS').decode().splitlines():
            match = re.fullmatch(r'([a-f0-9]{64})  out/(.+)', line)
            check(match, 'unexpected checksum line')
            sha, name = match.groups()
            check(name not in manifest and name in ai | bi, 'missing or repeated ' + name)
            manifest[name] = sha
        check(set(manifest) == (ai | bi) - {'SHA256SUMS', 'BCS0-OFFLINE-STATUS.txt'},
              'unexpected artifact inventory')
        for z, seen in ((a, ai), (b, bi)):
            for name in sorted(seen & set(manifest)):
                check(digest(z, name) == manifest[name], 'checksum mismatch: ' + name)
        sha = manifest[ISO]
        receipt = a.read(ISO + '.sha256').decode().strip().split('  ', 1)
        check(len(receipt) == 2 and receipt[0] == sha and Path(receipt[1]).name == ISO,
              'ISO sidecar mismatch')
        size = a.getinfo(ISO).file_size
        check(size > 0 and b.read('BCS0-ISO-SIZE-BYTES.txt').decode().strip() == str(size),
              'ISO length mismatch')
        expect(b, 'REPOSITORY-INTEGRITY.txt', {
            'REPOSITORY':'Cadiocto/Haiku-GPU', 'BRANCH':'fix/intel-extreme-n150',
            'CANDIDATE_SHA':source, 'HEAD':source, 'RENKUOS_PIN':PIN, 'WORKTREE':'clean'})
        steps = ('OFFLINE_BCS0_PIPELINE HOST_QUALIFICATION CP35_BASELINE_REPLAY '
                 'BCS0_SOURCE_STAGING NATIVE_BCS0_BUILD NATIVE_OUTPUT_RC2 STATIC_HPKG '
                 'EFI_ESP LIVE_ISO_GENERATION').split()
        expect(a, 'CP37D-BCS0-RESULT.txt', dict.fromkeys(steps, 'PASS') | {
            'SOURCE_SHA':source, 'RUN_ID':run, 'RENKUOS_SOURCE_SHA':PIN,
            'PHYSICAL_GPU':'NOT_RUN', 'HARDWARE_ACCEPTANCE':'NOT_CLAIMED',
            'ISO_BOOT':'NOT_RUN', 'QEMU_OVMF':'NOT_RUN'})
        expect(b, 'BCS0-OFFLINE-STATUS.txt', {
            'OFFLINE_FINALIZATION_EXIT_CODE':'0','OFFLINE_BCS0_PIPELINE':'PASS'})
        expect(b, 'FULL-PROJECT-HOST-STATUS.txt', {'FULL_PROJECT_HOST':'PASS'})
        expect(b, 'BCS0-NATIVE-RC2-STATUS.txt', {
            'ELF64_X86_64':'9/9', 'RC2_ACCELERANTS':'2/2', 'NATIVE_OUTPUT_RC2':'PASS'})
        expect(b, 'native/BCS0-NATIVE-STACK.txt', {'NATIVE_BCS0_STACK_AUDIT':'PASS'})
        print('Recomputed',len(manifest),'checksums across two archives.')
        check(sha != OLD, 'previous physical failure #92')
        check(sha != '9455a831a807eadf458d6c04e98ba123995229fbf68c694550f0b28971e82393',
              'superseded #19')
        path = 'package-static/GOP-KERNEL-STATIC.txt'
        check({path, 'native/KERNEL-SHA256', 'package-static/HPKG-PATHS.txt'} <= bi,
              'missing packaged kernel evidence')
        check(b.read('package-static/HPKG-PATHS.txt').splitlines().count(b'kernel_x86_64') == 1,
              'kernel membership')
        field = b.read('native/KERNEL-SHA256').decode().strip()
        check(re.fullmatch(r'[0-9a-f]{64}  kernel_x86_64',field), 'bad kernel identity')
        kernel = field[:64]
        expect(b, path, {'KERNEL_SHA256':kernel, 'GOP_KERNEL_STATIC':'PASS',
                         'GOP_REAL_REGISTRATION':'NOT_TESTED'})
        print('BUILD_SHA='+source, 'RUN_ID='+run, 'ISO_BYTES='+str(size),
              'ISO_SHA256='+sha, 'KERNEL_SHA256='+kernel, sep='\n')
        print('STATIC_ARTIFACTS=PASS. Hardware status remains untested.')


if __name__ == '__main__':
    main()
