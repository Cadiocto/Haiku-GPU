#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Linux test only. Use separate source snapshots to compute all 17 expected RGB images."""
import json
import os
from pathlib import Path
import runpy
import shlex
import subprocess
import sys

if not __debug__:
    raise SystemExit('enable assertions')
BASE = Path(__file__).resolve().parents[2]/'experiments/run002'
sys.path.insert(0, str(BASE/'boot/media'))
import guest_probes as guest

WORK = Path(sys.argv[1])
TOOL = BASE/'app_server/compare-pacing.py'
TAG = '0123456789abcdef0123456789abcdef01234567'
FOREIGN = ('pci_8086_46d4_1e50_8039=rejected source=pci.bus_manager matches=0 revision=0\n'
           'candidate_m2_v3=NOT_RUN build=' + TAG + '\ncapture=complete\n')


def oracle():
    w, h = 400, 256
    image = [[x+y*w for x in range(w)] for y in range(h)]
    digest = 14695981039346656037
    for step in range(-1, 16):
        if step >= 0 and not step % 2:
            dx, dy = ((1, 1), (-1, -1), (1, -1), (-1, 1))[step//2 % 4]
            old = [row.copy() for row in image]
            for y in range(max(dy, 0), h+min(dy, 0)):
                image[y][max(dx, 0):w+min(dx, 0)] = old[y-dy][max(-dx, 0):w-max(dx, 0)]
        elif step >= 0:
            rectangles = [(4, 4, 125, 32), (141, 4, 254, 32), (17, 199, 363, 48)]
            if step % 4 == 1:
                rectangles = [(step*37 % 144, step*13 % 128, 256, 128)]
            for x, y, width, height in rectangles:
                for row in image[y:y+height]:
                    row[x:x+width] = [(0x195387+step*0x3d3f43) % (1 << 24)]*width
        for row in image:
            for word in row:
                for octet in word.to_bytes(3, 'little'):
                    digest = (digest ^ octet)*1099511628211 % (1 << 64)
    return (f'TL18_VIEW_CHECK w=400 h=256 commands=16 samples=17 rgb_pixels={17*w*h} '
            f'bad_rgb=0 bgr_fnv64={digest:016x} scanout=UNMEASURED\n')


def invoke(args=('--check-view',), code=0, **options):
    r = subprocess.run([WORK/'view', *args], env=dict(os.environ, **options),
                       text=True, capture_output=True, timeout=10)
    assert r.returncode == code, (r.returncode, r.stdout, r.stderr, options)
    if code:
        assert not r.stdout, r.stdout
    return r


def rejects(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError('invalid record accepted')


def client():
    expected = oracle()
    assert guest.VIEW[3] == (expected.strip(),)
    desktop, vga = invoke(), invoke(VGA='1', ALPHA='1')
    assert desktop.stdout.startswith(expected) and vga.stdout.startswith(expected)
    assert not desktop.stderr and not vga.stderr
    for fault in ('NO_SERVER', 'NO_SCREEN', 'SMALL', 'NO_APP'):
        invoke(code=75, **{fault: '1'})
    for fault in ('FLIP', 'PARTIAL', 'BAD_READ'):
        for frame in (1, 2, 4, 6, 8, 17):
            bad = invoke(code=1, FAIL_AT=str(frame), **{fault: '1'})
            assert ('readback' if fault == 'BAD_READ' else 'pixel mismatch') in bad.stderr
            assert 'frame='+str(frame-1) in bad.stderr
    assert 'move rejected' in invoke(('--server', 'window', '480'), code=1, NO_MOVE='1').stderr
    invoke(('--check-view', 'full'), code=2)
    a, b = WORK/'desktop.check', WORK/'vga.check'
    a.write_text(desktop.stdout)
    b.write_text(vga.stdout)
    p = subprocess.run([sys.executable, '-B', TOOL, 'pixels', a, b], capture_output=True, check=True)
    obj = json.loads(p.stdout)
    assert obj['matching_rgb_reports'] and obj['pixels_per_run'] == 1740800
    assert obj['hardware_verdict'] == 'NOT_DETERMINED'
    assert not obj['same_dimensions'] and obj['sync_delta_us'] is None
    assert obj['rc2']['sync_us']['p95'] == 800
    pair = runpy.run_path(str(TOOL))['pixels']
    b.write_text(desktop.stdout)
    assert pair(a, b)['sync_delta_us']['p95'] == 0
    expected = vga.stdout
    rejects(pair, a, a)
    for broken in (expected[:-1], expected*2, expected.replace('bad_rgb=0', 'bad_rgb=1'),
                   expected.replace('971b', '971a'), expected.replace('UNMEASURED', 'PASS'),
                   expected.replace('sync_us=', 'sync_us=0/'), expected.replace('read_us=', 'read_us=1/'),
                   expected.replace('640x480', '320x240'), expected.replace('800/', '99999999/', 1)):
        b.write_text(broken)
        rejects(pair, a, b)
    print(expected.splitlines()[0])
    print('PASS desktop and VGA host fixtures, 17 expected RGB images, 18 read faults, startup and move failures')


def hook():
    root = WORK/'guest'
    root.mkdir()
    report, capture = root/guest.REPORT, root/guest.PRIMARY
    tally = root/'attempts'
    # Stand-ins for the other probes. Run the actual host-built BView
    # workload on the last step, through the generated shell.
    for name in {row[0] for row in guest.checks(True) + guest.checks(False)}:
        body = ['#!/bin/sh', 'case "$*" in']
        for target, args, code, output in guest.checks(True) + guest.checks(False):
            if name != target:
                continue
            body.extend([shlex.quote(' '.join(args))+')',
                         "printf '%s\\n' "+' '.join(map(shlex.quote, output)), f'exit {code} ;;'])
        (root/name).write_text('\n'.join(body+['*) exit 92 ;;', 'esac', '']))
        (root/name).chmod(0o700)
    exe = root/'n150_desktop_run'
    exe.write_text('''#!/bin/sh
[ "$*" = --check-view ] || exit 99
echo x >> attempts
if [ "$NOT_READY" = 1 ] || [ ! -f ready ]; then
    touch ready
    exit 75
fi
exec ../view "$@"
''')
    exe.chmod(0o700)
    assert 'n150_desktop_run' not in guest.block(TAG, True).decode()

    def launch(mesa, **env):
        report.unlink(missing_ok=True)
        tally.unlink(missing_ok=True)
        text = guest.block(TAG, mesa, True).decode()
        assert text.index('capture=complete') < text.index('run_check n150_desktop_run --check-view')
        assert '--qualify' not in text and 'probes=complete' not in text
        text = (text.replace('/boot/home/Desktop', str(root)).replace(guest.BASE, str(root)+'/')
                .replace('/boot/system/bin/n150_desktop_run', str(exe))
                .replace('/bin/sleep 1', '/bin/sleep 0.02').replace('/bin/sync', ':'))
        subprocess.run(['/bin/sh'], cwd=root, env=dict(os.environ, VGA='1', **env),
                       input=text+'\nwait\n', text=True, check=True, timeout=8)

    capture.write_text(FOREIGN.replace('rejected', 'confirmed'))
    launch(True)
    assert not report.exists() and not tally.exists()
    capture.write_text(FOREIGN)
    for mesa, attempts in ((True, 2), (False, 1)):
        launch(mesa)
        good = report.read_bytes()
        assert len(tally.read_text().splitlines()) == attempts
        guest.validate(good, TAG, mesa, True)
        rejects(guest.validate, good, TAG, mesa, False)
        for before, after in ((b'971b', b'971a'), (b'UNMEASURED', b'PASS'), (b'rgb_pixels=1740800', b'rgb_pixels=1')):
            rejects(guest.validate, good.replace(before, after), TAG, mesa, True)
    launch(False, FLIP='1', FAIL_AT='3')
    assert tally.read_text() == 'x\n' and 'pixel mismatch' in report.read_text()
    rejects(guest.validate, report.read_bytes(), TAG, False, True)
    launch(False, NOT_READY='1')
    assert len(tally.read_text().splitlines()) == 12 and 'rc=75' in report.read_text()
    rejects(guest.validate, report.read_bytes(), TAG, False, True)
    print('PASS foreign VGA gate, both Mesa profiles, 12 startup attempts max, no retry after read error, QEMU=NOT_RUN')


client()
hook()
