#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Host regressions only. No target programs, QEMU or physical devices."""
from contextlib import contextmanager, redirect_stdout
import io
import mmap
import os
from pathlib import Path
import runpy
import shlex
import struct
import subprocess
import sys
import tempfile
from unittest import mock

import guest_probes as g

# Use the same complete host fixture as the strict post-boot reviewer.
with redirect_stdout(io.StringIO()):
    reviewed = runpy.run_path(str(Path(__file__).resolve().parents[4]/'tests/run002_guest_report_bcs0.py'))
TAG, FOREIGN = reviewed['build'], reviewed['stamped']
PREFIX = b'#!/bin/sh\n# test input\n'
SCRIPT = PREFIX + (g.va.BOOT.parent/'kernel/live-capture-bcs0.sh').read_bytes().rstrip()+b'\n'


def reject(fn, *args):
    try:
        fn(*args)
    except (ValueError, FileExistsError, subprocess.TimeoutExpired):
        return
    raise AssertionError('unexpected acceptance by ' + fn.__name__)


def shell_test(root):
    # Execute the generated shell unchanged except for isolated paths, no
    # filesystem flush on the host and a shorter polling interval.
    hook = g.block(TAG).decode()
    assert 'probes=complete' not in hook and '--query' not in hook
    assert 'efi_boot_inventory=valid records=' not in hook and 'capture=complete' not in hook.splitlines()
    text = (hook.replace('/boot/home/Desktop', str(root)).replace(g.BASE, str(root)+'/')
            .replace('/bin/sleep 1', '/bin/sleep 0.01').replace('/bin/sync', ':'))
    capture = root/g.PRIMARY
    report = root/g.REPORT
    for name, args, status, output in g.CHECKS:
        # Capture both stdout and stderr. Do not execute ELF binaries.
        body = ['#!/bin/sh', f'[ "$*" = "{" ".join(args)}" ] || exit 90']
        body += ["printf '%s\\n' "+shlex.quote(s) + (' >&2' if i == 1 else '')
                 for i, s in enumerate(output)]
        body.append(f'exit {status}')
        path = root/name
        path.write_text('\n'.join(body)+'\n')
        path.chmod(0o700)

    def launch(extra='', shell=('/bin/sh',)):
        subprocess.run(shell, input=text+extra+'\nwait\n', text=True,
                       cwd=root, timeout=5, check=True, capture_output=True)

    for broken in ('capture=complete\n', FOREIGN+'capture=complete\n', 'capture=failed\n'+FOREIGN,
                   FOREIGN.replace('rejected', 'confirmed'),
                   FOREIGN.replace('NOT_RUN', 'valid'), FOREIGN.replace(TAG, 'f'*40),
                   FOREIGN.replace('complete', 'failed'), FOREIGN + FOREIGN):
        capture.write_text(broken)
        launch()
        assert not report.exists()
    # Haiku /bin/sh is bash. Exercise its POSIX mode too, including a
    # NUL that plain read -r would silently discard.
    bash = ('/bin/bash', '--posix')
    bad = reviewed['m2_bad'] + [FOREIGN+'partial', FOREIGN[:-1],
                                 FOREIGN.replace('authority=none', 'bytes='+'1'*16385+' authority=none')]
    for broken in bad:
        capture.write_text(broken)
        launch(shell=bash)
        assert not report.exists(), broken
    capture.write_text(FOREIGN)
    launch(shell=bash)
    g.validate(report.read_bytes(), TAG)
    report.unlink()
    print(f'HOST_PRELAUNCH=PASS bash_posix=1 rejected={len(bad)}')
    capture.unlink()
    # A missing capture expires independently of the QEMU wall-clock budget.
    launch()
    assert report.read_bytes() == ('build='+TAG+'\ntimeout=capture\n').encode()
    report.unlink()
    # Model the primary capture's asynchronous atomic publication.
    source = root/'capture.pending'
    source.write_text(FOREIGN)
    launch('/bin/sleep 0.03\nmv capture.pending '+g.PRIMARY)
    assert capture.read_text() == FOREIGN
    good = report.read_bytes()
    g.validate(good, TAG)
    assert good.startswith(('build='+TAG+'\n').encode()) and good.endswith(b'probes=complete\n')
    assert [s.split()[-1] for s in good.splitlines() if s.startswith(b'end=')] == [
        b'rc=0', b'rc=0', b'rc=0', b'rc=77']
    # A later hook invocation must not overwrite an existing report.
    report.write_bytes(b'prior report\n')
    launch()
    assert report.read_bytes() == b'prior report\n'
    report.unlink()
    (root/g.probes.AREA).write_text('#!/bin/sh\nexec /bin/sleep 6\n')
    launch()
    failed = report.read_bytes()
    assert b'timeout=n150-area-check\n' in failed and failed.endswith(b'probes=complete\n')
    reject(g.validate, failed, TAG)
    print('HOST_SHELL=PASS asynchronous capture, foreign gate, exact rc, no overwrite, timeout')
    return good


def parser_test(good):
    for bad_tag in ('0'*40, '1'*39, 'A'*40, TAG+'\n', 'x; exit'):
        reject(g.block, bad_tag)
    reject(g.validate, good, 'f'*40)
    lines = good.splitlines(keepends=True)
    for i, line in enumerate(lines):
        for replacement in (b'', line+line, line.rstrip()+b'!\n'):
            reject(g.validate, b''.join(lines[:i]+[replacement]+lines[i+1:]), TAG)
    for bad in (good[:-1], good+b'\n', good.replace(b'\n', b'\r\n'), good+b'\x00', b'\xff',
                good.replace(b'rc=77', b'rc=0'), good.replace(b'rc=0', b'rc=1', 1),
                good.replace(b'CONTROLS=0', b'CONTROLS=1'), good.replace(b'GPU=NOT_RUN', b'GPU=PASS'),
                good.replace(b'/data/n150-va/libva', b'/lib/libva'), b'x'*16385):
        reject(g.validate, bad, TAG)
    for directory in (b'lib/', b'lib/../'):
        g.validate(good.replace(b'/n150-va/lib', b'/n150-va/'+directory+b'lib'), TAG)
    print(f'HOST_PARSER=PASS records={len(lines)} mutations={3*len(lines)+11} alias_checks=2')


def file_test(root):
    def check(path):
        with g.image(path):
            raise AssertionError('invalid file accepted')
    disk = root/'guest.img'
    iso = root/'source.iso'
    iso.write_bytes(b'unchanged')
    reject(check, iso)
    disk.symlink_to(iso)
    reject(check, disk)
    disk.unlink()
    os.link(iso, disk)
    reject(check, disk)
    disk.unlink()
    disk.mkdir()
    reject(check, disk)
    disk.rmdir()
    assert iso.read_bytes() == b'unchanged'
    print('HOST_FILES=PASS ISO name, symlink, hard link and directory refused')


def staging_test(root, good):
    # Exercise shell invocation, readback and failed-report preservation via
    # a directory fixture. This does not claim to test the bfs_shell binary.
    disk = root/'guest.img'
    shell = root/'bfs_shell'
    report = root/g.REPORT
    data = {g.BOOT: SCRIPT}

    class Fixture:
        base = 4096
        raw = bytearray(512)
        raw[450] = 0xeb
        struct.pack_into('<I', raw, 458, 127)
        root = ''

        def directory(self, inode):
            path = inode+'/' if inode else ''
            return {k[len(path):].split('/')[0]: path+k[len(path):].split('/')[0]
                    for k in data if k.startswith(path)}

        def stream(self, inode):
            return data[inode]

    @contextmanager
    def image(path):
        assert path == disk
        yield Fixture()

    def install(command, *, input, text, timeout, check):
        assert command == [shell, '--start-offset', '4096', '--end-offset', '69120', disk]
        assert text and check and timeout == 30
        cwd, copy, quit_line = input.splitlines()
        assert cwd.startswith('cd :') and copy == 'cp :UserBootscript /myfs/'+g.BOOT
        assert quit_line == 'exit'
        data[g.BOOT] = (Path(cwd[4:])/'UserBootscript').read_bytes()

    data['home/Desktop/.keep'] = b'empty'
    with mock.patch.object(g, 'image', image), \
         mock.patch.object(g.va.closure, 'inspect_bfs', lambda fs: ({}, fs.stream(g.BOOT))), \
         mock.patch.dict(g.va.closure.INPUTS, {g.va.closure.BOOTSCRIPT: g.sha(PREFIX)}):
        reject(g.pristine, SCRIPT[:-1])
        reject(g.pristine, b'X'+SCRIPT)
        with mock.patch.object(g.subprocess, 'run', return_value=None):
            reject(g.prepare, disk, shell, TAG)
        with mock.patch.object(g.subprocess, 'run', side_effect=subprocess.TimeoutExpired('cp', 30)):
            reject(g.prepare, disk, shell, TAG)
        with mock.patch.object(g.subprocess, 'run', install):
            g.prepare(disk, shell, TAG)
            assert data[g.BOOT] == SCRIPT + g.block(TAG)
            reject(g.prepare, disk, shell, TAG)
        member = 'home/Desktop/'+g.REPORT
        data[member] = good[:-1]
        reject(g.verify, disk, TAG)
        assert report.read_bytes() == good[:-1]
        report.unlink()
        data[member] = good
        reject(g.verify, disk, 'f'*40)
        assert report.read_bytes() == good
        report.unlink()
        g.verify(disk, TAG)
        assert report.read_bytes() == good
        reject(g.verify, disk, TAG)
    print('HOST_STAGING=PASS offset bounds, copy timeout, readback, duplicate, retained failed report')


def historical(path):
    # Read-only reference. It predates the current capture and cannot be staged.
    with path.open('rb') as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as raw:
        assert g.sha(raw) == 'b5ab1fe4653cc5a080d175dd5fdac7bed9e57953abc53d79ce82b16d3547afd7'
        bfs = g.BFS(raw)
        active, old = g.va.closure.inspect_bfs(bfs)
        assert old == bytes(bfs.stream(g.lookup(bfs, g.BOOT)))
        assert g.REPORT not in bfs.directory(g.lookup(bfs, 'home/Desktop'))
        reject(g.pristine, old)
        current = old.partition(b'# CP37D_BCS0_CAPTURE_BEGIN')[0] + SCRIPT[len(PREFIX):]
        g.pristine(current)
        full = current + g.block(TAG)
        subprocess.run(['/bin/sh', '-n'], input=full, timeout=5, check=True)
        print(f'READ_ONLY_118=PASS active={len(active)} old_capture=rejected script_syntax=PASS')


def cpu_test():
    assert '--verify-cpu-corpus' not in g.block(TAG, True, True).decode()
    script = g.block(TAG, True, True, True).decode()
    assert script.count('run_check n150-va-direct --verify-cpu-corpus') == 1
    assert script.index('--verify-window-loader') < script.index('--verify-cpu-corpus')
    reject(g.block, TAG, False, True, True)
    reject(g.block, TAG, True, False, True)
    rows = [g.build_tag(TAG)]
    for name, _, rc, lines in g.checks(True, True, True):
        rows.extend(['probe='+name, *lines])
        if name == g.VIEW[0]:
            rows.extend(['TL18_VIEW_TIMES screen=640x480 sync_us='+'/'.join(['1']*16)
                         +' read_us='+'/'.join(['1']*17), 'view_attempts=1 wait_ticks=2'])
        rows.append(f'end={name} rc={rc}')
    data = '\n'.join(rows+['probes=complete', '']).encode()
    assert g.validate(data, TAG, True, True, True)['attempts'] == 1
    reject(g.validate, data, TAG, True, True)
    for _, args, _, output in g.COLD_GL:
        assert script.count('run_check iris-client '+args[0]) == 1
        assert args[0].replace('software', 'iris') not in script
        for line in output:
            for replacement in ('', line+'\n'+line, line.replace('exact_pixels=', 'wrong='),
                                line.replace('rcs_receipts=NOT_RUN', 'rcs_receipts=2')):
                reject(g.validate, data.replace(line.encode(), replacement.encode()), TAG, True, True, True)
    for line in g.CORPUS[3]:
        for replacement in ('', line+'\n'+line, line.replace('pixels=OK', 'pixels=FAIL'),
                            line.replace('NOT_RUN', 'PASS'), line.replace('pts=OK', 'pts=stale')):
            reject(g.validate, data.replace(line.encode(), replacement.encode()), TAG, True, True, True)
    print('QCHECK_CPU_CORPUS=PASS CLIPS=7 MUTATIONS=35 GPU=NOT_RUN')


def profile_test():
    from suite_live import capture
    ram_script = PREFIX+capture(ram=True).rstrip()+b'\n'
    with mock.patch.dict(g.va.closure.INPUTS, {g.va.closure.BOOTSCRIPT: g.sha(PREFIX)}):
        for mode, good, bad in (('0', SCRIPT, ram_script), ('1', ram_script, SCRIPT)):
            with mock.patch.dict(os.environ, {'N150_RAM_PROFILE': mode}):
                g.pristine(good)
                reject(g.pristine, bad)
    print('GUEST_PROFILE_PAIR=PASS mismatches_refused=2 GPU=NOT_RUN')


if __name__ == '__main__':
    profile_test()
    cpu_test()
    if len(sys.argv) > 1:
        historical(Path(sys.argv[1]))
    with tempfile.TemporaryDirectory() as work:
        root = Path(work).resolve()
        good = shell_test(root)
        parser_test(good)
        file_test(root)
        (root/g.REPORT).unlink()
        with redirect_stdout(io.StringIO()) as events:
            staging_test(root, good)
        print(events.getvalue().splitlines()[-1])
    print('QCHECK_HOST=PASS BFS_SHELL=NOT_RUN QEMU=NOT_RUN TARGET_PROGRAMS=NOT_RUN')
