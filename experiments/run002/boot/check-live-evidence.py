#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare the final RUN002 anyboot image with the separately downloaded evidence."""
import argparse
import json
import mmap
import posixpath
import re
import struct
import sys
import zlib
from pathlib import Path

sys.dont_write_bytecode = True
from anyboot_hpkg import BFS, Package, require, sha

ISO = 'RenkuOS-N150-BCS0-Live.iso'
KERNEL = 'kernel_x86_64'
ACCEL = 'add-ons/accelerants/'
DRIVERS = 'add-ons/kernel/drivers/'
SUITE = 'data/n150-test/'
LINKS = {'graphics/intel_extreme_n150_candidate', 'misc/n150_run002', 'misc/n150_render'}
NATIVE = {
    ACCEL + 'intel_extreme.accelerant', ACCEL + 'intel_extreme_n150.accelerant',
    'add-ons/kernel/generic/n150_platform_46d4_contract',
    'add-ons/kernel/generic/n150_display_owner', 'add-ons/kernel/generic/n150_offscreen_review',
    'bin/n150_desktop_run', 'bin/n150-report', 'bin/n150-candidate-report',
} | {DRIVERS + 'bin/' + posixpath.basename(name) for name in LINKS}


def sums(lines):
    result = {}
    for line in lines:
        match = re.fullmatch(r'([0-9a-f]{64}) [ *](.+)', line)
        require(match and match[2] not in result, 'invalid or duplicate SHA256 record: ' + line)
        result[match[2]] = match[1]
    require(result, 'empty SHA256 list')
    return result


def compare(name, data, expected):
    actual = sha(data)
    require(actual == expected, f'{name}: SHA256 {actual}, expected {expected}')
    return f'{actual} {len(data):>10} {name}'


def system_package(bfs, log):
    def directory(inode):
        return {k: v for k, v in bfs.directory(inode).items() if k not in ('.', '..')}

    installed = directory(directory(directory(bfs.root)['system'])['packages'])
    admin = directory(installed.pop('administrative')) if 'administrative' in installed else {}
    require(all(n.endswith('.hpkg') for n in installed)
            and admin.keys() <= {'activated-packages'}, 'unexpected package state')
    active = list(installed)
    if admin:
        active = [n for n in bfs.stream(admin['activated-packages']).decode().split('\n') if n]
        require(len(active) == len(set(active)) and set(active) <= installed.keys(),
                'ambiguous package activation')
    expected = {}
    for line in log.splitlines():
        if line.startswith('ACTIVE_PACKAGE='):
            m = re.fullmatch(r'ACTIVE_PACKAGE=(\S+\.hpkg) SHA256=([0-9a-f]{64})', line)
            require(m and m[1] not in expected, 'invalid ACTIVE_PACKAGE record')
            expected[m[1]] = m[2]
    require(set(active) == expected.keys(), 'active package list differs from evidence')
    names = [name for name in active if name.startswith('haiku-')]
    require(len(names) == 1, 'expected exactly one active haiku-*.hpkg')
    name = names[0]
    for other in sorted(set(active) - {name}):
        compare(other, bfs.stream(installed[other]), expected[other])
    raw = bfs.stream(installed[name])
    print(compare('/system/packages/' + name, raw, expected[name]))
    print('ACTIVE_PACKAGES_MATCHED=%d' % len(active))
    return raw


def verify_members(pkg, evidence, source):
    def records(name):
        return sums((evidence / 'native' / name).read_text().splitlines())

    def check_link(path, target):
        entry = pkg.entries[path]
        require(entry.get(1) == 2 and entry.get(14) == target and 13 not in entry,
                'unexpected link: ' + path)
        return posixpath.normpath(posixpath.join(posixpath.dirname(path), target))

    build = dict(line.split('=', 1) for line in (evidence / 'BCS0-BUILD.txt').read_text().splitlines())
    va = json.loads((evidence / 'VA-STAGED.json').read_text())
    suite = pkg.file(SUITE + 'BUILD.txt').decode().splitlines()
    require(re.fullmatch('[0-9a-f]{40}', build['BUILD_SOURCE_SHA'])
            and re.fullmatch('[0-9a-f]{40}', build['RENKUOS_SOURCE_SHA'])
            and suite[:2] == [build['BUILD_SOURCE_SHA'], build['RENKUOS_SOURCE_SHA']]
            == [va['candidate'], va['target']] and (source is None or suite[0] == source),
            'build source or target mismatch')
    print(f"RUN={build['RUN_NUMBER']} SOURCE={suite[0]} TARGET={suite[1]}")
    kernel = records('KERNEL-SHA256')
    require(kernel.keys() == {KERNEL}, 'expected one kernel digest')
    print(compare(KERNEL, pkg.file(KERNEL), kernel[KERNEL]))
    desktop = records('DESKTOP-RUN.sha256')
    require(desktop.keys() == {'bin/n150_desktop_run', 'servers/app_server'}, 'desktop manifest')
    for name in sorted(desktop):
        print(compare(name, pkg.file(name), desktop[name]))
    rc2 = records('RC2-ACCELERANT-SHA256.txt')
    require(rc2 == records('RC2-ACCELERANT-EXPECTED.txt')
            and {ACCEL + key for key in rc2} == {p for p in NATIVE if p.startswith(ACCEL)},
            'RC2 baseline mismatch')
    require(int(build['NATIVE_TARGETS']) == len(NATIVE), 'native target count changed')
    for path in sorted(NATIVE):
        name = posixpath.basename(path)
        actual = pkg.file(path)
        require(actual == (evidence / 'native' / name).read_bytes(), 'native mismatch: ' + path)
        if path.startswith(ACCEL):
            compare(path, actual, rc2[name])
        if path not in desktop:
            print(f'{sha(actual)} {len(actual):>10} {path}')
    for link in LINKS:
        check_link(DRIVERS + 'dev/' + link, '../../bin/' + posixpath.basename(link))
    require(DRIVERS + 'bin/intel_extreme' not in pkg.entries
            and DRIVERS + 'dev/graphics/intel_extreme' not in pkg.entries, 'stock driver present')
    require({'add-ons/va/renku_iHD_drv_video.so', 'data/n150-direct/N150Player',
             'data/n150-va/iris-client', 'data/n150-va/n150-va-direct'} <= va['sha256'].keys()
            and va['aliases'], 'incomplete VA manifest')
    for path, digest in va['sha256'].items():
        compare(path, pkg.file(path), digest)
    for path, target in va['aliases'].items():
        require(check_link(path, target) in va['sha256'], 'unverified link target: ' + path)
    checks = sums(suite[2:])
    require({'N150-Run.sh', 'SHA256SUMS', 'run.sh'} <= checks.keys(), 'incomplete suite manifest')
    for name, digest in checks.items():
        result = compare(SUITE + name, pkg.file(SUITE + name), digest)
        if name == 'N150-Run.sh':
            print(result)
    print(f"NATIVE_BYTES_MATCHED={len(NATIVE)} DRIVER_LINKS={len(LINKS)} "
          f"VA_FILES={len(va['sha256'])} VA_LINKS={len(va['aliases'])} SUITE_FILES={len(checks)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('iso', type=Path)
    parser.add_argument('evidence', type=Path, help='unpacked directory containing native/')
    parser.add_argument('--source', help='expected 40-hex BUILD_SOURCE_SHA')
    parser.add_argument('--sha256', help='additional independently supplied ISO digest')
    parser.add_argument('--save-hpkg', type=Path, help='write verified package to a new file only')
    args = parser.parse_args()
    evidence = args.evidence
    hashes = sums((evidence / (ISO + '.sha256')).read_text().splitlines())
    require(len(hashes) == 1 and posixpath.basename(next(iter(hashes))) == ISO, 'ISO manifest')
    expected = next(iter(hashes.values()))
    require(args.sha256 is None or expected == args.sha256, 'unexpected ISO SHA256')
    with args.iso.open('rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as image:
        require(len(image) == int((evidence / 'BCS0-ISO-SIZE-BYTES.txt').read_text()), 'ISO size')
        print(compare(ISO, image, expected))
        raw = system_package(BFS(image), (evidence / 'BCS0-ESP-VERIFY.log').read_text())
    verify_members(Package(raw), evidence, args.source)
    if args.save_hpkg is not None:
        with args.save_hpkg.open('xb') as output:
            output.write(raw)
    print('ISO_EVIDENCE_MATCH=PASS GPU=NOT_RUN')


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, LookupError, TypeError, struct.error, zlib.error) as error:
        sys.exit(f'ISO_EVIDENCE_MATCH=FAIL {error}')
