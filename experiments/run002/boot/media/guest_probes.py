#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Append checks only to the second, disposable QEMU guest.img. Never mount it."""
import argparse
from contextlib import contextmanager
import mmap
import os
from pathlib import Path
import re
import stat
import struct
import subprocess
import tempfile

import private_va as va
import probes
import private_mesa as mesa
from anyboot_hpkg import BFS, require, sha

BOOT = 'home/config/settings/boot/UserBootscript'
REPORT = 'RENKU-N150-PROBES.txt'
PRIMARY = 'RENKU-N150-RUN002.txt'
BASE = '/boot/system/' + va.BASE
DRIVER = '/boot/system/' + va.ADDON
SURFACE = ('CPU RCS readback, dual rotation and nested producer checks passed',
           'N150_SURFACE_CONTROLS=0',
           'PASS CPU only: synthetic RCS images, NV12/P010 queue, producer fence, '
           'BT.601/709 color, tiled copy, 90/270 damage')
AREA = ('PASS N150 area IPC teams=2 generations=2 frames=6 NV12=3 P010=3 '
        'storage=1920x1088 crop=1912x1080 GPU=NOT_RUN',)
IRIS = ('UNSUPPORTED stage=egl-load',)
LINK = ('n150_va_stage_bitmap_v1 ' + BASE + va.WORKER,
        'vaGetDisplayRenkuN150 ' + BASE + va.VA,
        'avcodec_is_open ' + BASE + va.CODEC,
        'av_rescale ' + BASE + va.UTIL,
        '__vaDriverInit_1_22 ' + DRIVER,
        'N150_VA_LINK=PASS GPU=NOT_RUN')
CHECKS = ((probes.SURFACE, (), 0, SURFACE), (probes.AREA, (), 0, AREA),
          (va.LINK, (), 0, LINK), (probes.IRIS, ('--require-iris',), 77, IRIS))


def checks(native_mesa):
    if not native_mesa:
        return CHECKS
    linked = ('N150_MESA_LINK=PASS EGL=private DRM=private CONTEXT=none GPU=NOT_RUN',)
    # Force the private CPU renderer inside the client. A foreign VGA
    # guest must never attempt an Iris submission or infer RCS progress.
    software = ('PASS adapter=softpipe cycles=2 contexts=4 frames=32 exact_pixels=35840 '
                'resizes=6 stale_refused=32 rcs_receipts=NOT_RUN scanout=NOT_RUN',)
    return CHECKS[:-1] + ((probes.IRIS, ('--verify-loader',), 0, linked),
                          (probes.IRIS, ('--software',), 0, software))


def build_tag(candidate):
    require(re.fullmatch('[0-9a-f]{40}', candidate) and candidate != '0'*40, 'invalid build')
    return 'build=' + candidate


def block(candidate, native_mesa=False):
    # The original capture is asynchronous. Wait for its atomic publication,
    # never start a second capture. The VM also has an independent host timeout.
    tag = build_tag(candidate)
    commands = '\n'.join('\trun_check ' + ' '.join((name,) + args)
                         for name, args, _, _ in checks(native_mesa))
    text = r"""
# TL17 disposable QEMU checks only
(
	umask 077
	export LC_ALL=C
	set -C
	desktop=/boot/home/Desktop
	capture=$desktop/@PRIMARY@
	results=$desktop/@REPORT@
	checks=@BASE@
	count=0
	while [ ! -f "$capture" ]; do
		if [ "$count" -ge 120 ]; then
			printf '%s\n' '@TAG@' 'timeout=capture' >"$results"
			/bin/sync
			exit 1
		fi
		/bin/sleep 1 || exit 1
		count=$((count+1))
	done
	foreign=0
	idle=0
	finished=0
	last=
	while IFS= read -r line; do
		case "$line" in
			'pci_8086_46d4_1e50_8039=rejected source=pci.bus_manager matches=0 revision=0')
				foreign=$((foreign+1)) ;;
			'candidate_m2_v3=NOT_RUN @TAG@') idle=$((idle+1)) ;;
			capture=complete) finished=$((finished+1)) ;;
			pci_8086_46d4_1e50_8039=*|candidate_m2_*|capture=*) exit 1 ;;
		esac
		last=$line
	done <"$capture" || exit 1
	[ "$foreign:$idle:$finished" = 1:1:1 ] && [ "$last" = capture=complete ] || exit 1
	exec >"$results" 2>&1 || exit 1
	printf '%s\n' '@TAG@' || exit 1
	run_check() {
		name=$1
		shift
		printf 'probe=%s\n' "$name" || exit 1
		"$checks$name" "$@" </dev/null &
		child=$!
		ticks=0
		while kill -0 "$child" 2>/dev/null; do
			if [ "$ticks" -ge 60 ]; then
				printf 'timeout=%s\n' "$name"
				kill -KILL "$child" 2>/dev/null
				break
			fi
			/bin/sleep 1 || exit 1
			ticks=$((ticks+1))
		done
		rc=0
		wait "$child" || rc=$?
		printf 'end=%s rc=%s\n' "$name" "$rc" || exit 1
		/bin/sync
	}
@COMMANDS@
	printf 'probes=%s\n' complete
	/bin/sync
) &
"""
    return (text.replace('@TAG@', tag).replace('@PRIMARY@', PRIMARY).replace('@REPORT@', REPORT)
            .replace('@BASE@', BASE).replace('@COMMANDS@', commands).encode('ascii'))


def validate(data, candidate, native_mesa=False):
    require(0 < len(data) <= 16384, 'bad probe report length')
    lines = data.decode('ascii').split('\n')
    expected = [(build_tag(candidate),)]
    for name, _, rc, output in checks(native_mesa):
        expected.append(('probe=' + name,))
        for line in output:
            choices = (line,)
            # The pinned loader may retain the exact %A/lib symlink spelling.
            # The helper separately checks the device and inode via dladdr/stat.
            if name == va.LINK and line.endswith(tuple('/'+lib for lib in va.PRIVATE)):
                choices += (line.replace(BASE, BASE+'lib/'), line.replace(BASE, BASE+'lib/../'))
            expected.append(choices)
        expected.append((f'end={name} rc={rc}',))
    expected.extend([('probes=complete',), ('',)])
    require(len(lines) == len(expected), 'missing, timed out or extra probe records')
    for index, (line, choices) in enumerate(zip(lines, expected), 1):
        require(line in choices, f'unexpected probe record at line {index}')


def lookup(bfs, name):
    inode = bfs.root
    for part in name.split('/'):
        inode = bfs.directory(inode)[part]
    return inode


def pristine(script):
    prefix, marker, tail = script.partition(b'# CP37D_BCS0_CAPTURE_BEGIN')
    capture = (va.BOOT.parent/'kernel/live-capture-bcs0.sh').read_bytes().rstrip()+b'\n'
    require(sha(prefix) == va.closure.INPUTS[va.closure.BOOTSCRIPT]
            and marker + tail == capture, 'unexpected or already patched UserBootscript')


@contextmanager
def image(path):
    require(path.name == 'guest.img' and path.absolute() == path.resolve(strict=True),
            'expected a direct path to disposable guest.img')
    before = path.lstat()
    require(stat.S_ISREG(before.st_mode) and before.st_nlink == 1, 'linked or non-file guest')
    with os.fdopen(os.open(path, os.O_RDONLY | os.O_NOFOLLOW), 'rb') as handle:
        require(os.path.samestat(before, os.fstat(handle.fileno())), 'changed guest')
        with mmap.mmap(handle.fileno(), 0, access=mmap.ACCESS_READ) as raw:
            yield BFS(raw)


def prepare(path, shell, candidate, native_mesa=False):
    extra = block(candidate, native_mesa)
    with image(path) as bfs:
        _, current = va.closure.inspect_bfs(bfs)
        pristine(current)
        desktop = bfs.directory(lookup(bfs, 'home/Desktop'))
        require(not {PRIMARY, REPORT}.intersection(desktop), 'stale report on guest')
        start = bfs.base
        # The partition length in sectors can exceed the filesystem block count.
        length, = [struct.unpack_from('<I', bfs.raw, i+12)[0]
                   for i in range(446, 510, 16) if bfs.raw[i+4] == 0xeb]
        end = start + length * 512
    expected = current + extra
    with tempfile.TemporaryDirectory(dir=path.parent) as tmp:
        directory = Path(tmp).resolve()
        require(re.fullmatch(r'/[A-Za-z0-9._/-]+', str(directory)), 'unsupported staging path')
        staged = directory/'UserBootscript'
        staged.write_bytes(expected)
        staged.chmod(0o755)
        commands = f'cd :{directory}\ncp :UserBootscript /myfs/{BOOT}\nexit\n'
        subprocess.run([shell, '--start-offset', str(start), '--end-offset', str(end), path],
                       input=commands, text=True, timeout=30, check=True)
    # fs_shell may exit successfully even if an individual command failed.
    with image(path) as bfs:
        _, actual = va.closure.inspect_bfs(bfs)
        require(actual == expected, 'guest UserBootscript readback mismatch')
    print('QEMU_PROBES_STAGED=1 SCRIPT_SHA256='+sha(expected))


def verify(path, candidate, native_mesa=False):
    extra = block(candidate, native_mesa)
    with image(path) as bfs:
        data = bytes(bfs.stream(lookup(bfs, 'home/Desktop/'+REPORT)))
        with (path.parent/REPORT).open('xb') as out:
            out.write(data)
        script = bytes(bfs.stream(lookup(bfs, BOOT)))
        require(script.endswith(extra), 'missing or stale guest probe hook')
        pristine(script[:-len(extra)])
    validate(data, candidate, native_mesa)
    print('QEMU_PROBES=PASS', build_tag(candidate), 'rc='+','.join(str(row[2]) for row in checks(native_mesa)),
          'GPU=NOT_RUN REPORT_SHA256='+sha(data))


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('action', choices=['prepare', 'verify'])
    parser.add_argument('disk', type=Path)
    parser.add_argument('bfs_shell', type=Path)
    parser.add_argument('candidate')
    args = parser.parse_args()
    if args.action == 'prepare':
        prepare(args.disk, args.bfs_shell, args.candidate, mesa.enabled())
    else:
        verify(args.disk, args.candidate, mesa.enabled())
