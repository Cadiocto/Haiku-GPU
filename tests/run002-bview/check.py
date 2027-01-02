#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Linux test only. Use separate source snapshots to compute all 17 expected RGB images."""
from contextlib import nullcontext, redirect_stdout
import io
import json
import os
from pathlib import Path
import runpy
import shlex
import subprocess
import sys
from unittest import mock

if not __debug__:
    raise SystemExit('enable assertions')
BASE = Path(__file__).resolve().parents[2]/'experiments/run002'
sys.path.insert(0, str(BASE/'boot/media'))
import guest_probes as guest

WORK = Path(sys.argv[1])
TOOL = BASE/'app_server/compare-pacing.py'
with redirect_stdout(io.StringIO()):
    reviewed = runpy.run_path(str(Path(__file__).resolve().parents[1]/'run002_guest_report_bcs0.py'))
TAG, FOREIGN = reviewed['build'], reviewed['stamped']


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


def present():
    # Build inputs independently of the GL client and the BBitmap.
    data = bytearray()
    for turn in (1, 3):
        for y in range(128):
            for x in range(128):
                u, v = (y//4,31-x//4) if turn == 1 else (31-y//4,x//4)
                weight = (u+v+1)%4
                bg, fg = (3*(x//2),2*(y//2),64), (255-4*u,255-5*v,191)
                data.extend((a*(3-weight)+b*weight+1)//3 for a,b in zip(bg,fg))
                data.append(255)
    for begin in (1, 17):
        for y in range(128):
            for x in range(128):
                serial = begin+4*(y//32)+x//32
                front = 2*(x%32)+1 < 4+2*((serial*7)%29)
                data.extend((255*front, serial, 255*(not front), 255))
    if os.environ.get('N150_GL_WINDOW_PBOS'):
        assert data == Path(os.environ['N150_GL_WINDOW_PBOS']).read_bytes()

    def run(buf, status, **env):
        result = subprocess.run([WORK/'view','--present-gl'], input=buf, capture_output=True,
                                env=dict(os.environ, **env), timeout=10)
        assert result.returncode == status, (result.returncode, result.stderr, result.stdout)
        if not status:
            row = result.stdout.decode().strip()
            assert row.startswith('N150_GL_WINDOW w=400 h=256 copies=4 rgba_pixels=65536 '
                                  'rgb_pixels=102400 bad_rgb=0 bgr_fnv64=36d826607d192e25 read_us=')
            assert row.endswith(' upload=CPU scanout=UNMEASURED')
        else:
            assert not result.stdout

    run(data, 0)
    run(data, 0, VGA='1', ALPHA='1')
    for mut in (data[:-1], data+b'X', data[131072:]+data[:131072], data[:131072]*2):
        run(mut, 1)
    for pos in (0, 3, 65536, 131072, 262140):
        bad = data.copy()
        bad[pos] ^= 1
        run(bad, 1)
    for fault in ('FLIP','PARTIAL','BAD_READ'):
        run(data, 1, FAIL_AT='1', **{fault:'1'})
    print('PASS GL window readback, 4 images, 102400 pixels, 12 refusals, logical framebuffer only')


def client():
    expected = oracle()
    assert guest.VIEW[3] == (expected.strip(),)
    desktop, vga = invoke(), invoke(VGA='1', ALPHA='1')
    assert desktop.stdout.startswith(expected) and vga.stdout.startswith(expected)
    assert not desktop.stderr and not vga.stderr
    for fault in ('NO_SERVER', 'NO_SCREEN', 'SMALL', 'NO_APP'):
        invoke(code=75, **{fault: '1'})
    assert 'screen lost frame=3' in invoke(code=1, LOST_SCREEN='1').stderr
    assert 'window or screen changed frame=3' in invoke(code=1, NEW_MODE='1').stderr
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


def extract(mesa, good, attempts):
    # Feed the exact output from the child process through the same
    # extraction and validation path as Actions. Model only the BFS reader.
    directory = WORK/('readback-'+str(mesa))
    directory.mkdir()
    disk = directory/'guest.img'
    saved = directory/guest.REPORT
    key = guest.va.closure.BOOTSCRIPT
    prefix = (Path(sys.argv[2])/key).read_bytes() if len(sys.argv)>2 else b'#!/bin/sh\n'
    # The fixture must carry the same pinned capture as the selected Live
    # profile. Keep the production verifier strict and test both directions
    # against a mismatched capture below.
    from suite_live import capture as profile_capture
    mode = os.environ.get('N150_RAM_PROFILE', '0')
    assert mode in ('0', '1')
    capture = profile_capture(ram=mode == '1').rstrip()+b'\n'
    script = prefix + capture + guest.block(TAG, mesa, True)
    subprocess.run(['/bin/sh', '-n'], input=script, check=True, timeout=5)
    member = 'home/Desktop/'+guest.REPORT
    data = {guest.BOOT: script, member: good}
    reader = mock.Mock()
    reader.stream.side_effect = data.__getitem__
    pinned = {} if len(sys.argv)>2 else {key: guest.sha(prefix)}
    with mock.patch.object(guest, 'image', return_value=nullcontext(reader)), \
         mock.patch.object(guest, 'lookup', side_effect=lambda bfs, name: name), \
         mock.patch.dict(guest.va.closure.INPUTS, pinned):
        with redirect_stdout(io.StringIO()) as events:
            guest.verify(disk, TAG, mesa, True)
        lines = events.getvalue().splitlines()
        assert saved.read_bytes() == good and len(lines) == 2
        assert lines[0].startswith(f'QEMU_BVIEW=PASS screen=640x480 attempts={attempts} ')
        assert lines[0].endswith('sync_us=500/800/800 read_us=0/0/0 scanout=UNMEASURED GPU=NOT_RUN')
        assert lines[1].startswith('QEMU_PROBES=PASS build='+TAG)
        assert lines[1].endswith('REPORT_SHA256='+guest.sha(good))
        assert ('DIRECT_LOADERS=PASS VCS=NOT_RUN ' in lines[1]) == mesa
        # A valid report must not authorize the other profile's boot script.
        saved.unlink()
        data[guest.BOOT] = prefix + profile_capture(ram=mode == '0').rstrip()+b'\n' + guest.block(TAG, mesa, True)
        with redirect_stdout(io.StringIO()) as events:
            rejects(guest.verify, disk, TAG, mesa, True)
        assert not events.getvalue() and saved.read_bytes() == good
        data[guest.BOOT] = script
        print(f'PASS BView boot profile={mode} mesa={int(mesa)}, crossed capture refused')
        for bad in (good.replace(f'view_attempts={attempts} '.encode(), b'view_attempts=13 '),
                    good.replace(b'n150_desktop_run rc=0', b'n150_desktop_run rc=1')):
            saved.unlink()
            data[member] = bad
            with redirect_stdout(io.StringIO()) as events:
                rejects(guest.verify, disk, TAG, mesa, True)
            assert not events.getvalue() and saved.read_bytes() == bad


def poll():
    # Simulate the shell's elapsed-time counter. Keep its actual grep
    # operations, including the distinction between the two guest boots.
    code = (BASE/'boot/check-guest-bcs0.sh').read_text()
    code = code[code.index('budget=360'):code.index('sleep 8\n')]
    test = '''mode=$1
out=$2
vm=$$
sleep() { SECONDS=$((SECONDS+650)); }
''' + code
    primary = 'efi_boot_inventory=valid records=2\ncapture=complete\n'
    for mode, payload, hint in [('pristine', primary, 1), ('probes', primary, 0),
                                ('probes', primary+'probes=completeX\n', 0),
                                ('probes', 'probes=complete\n', 0),
                                ('probes', primary+'probes=complete\n', 1)]:
        (WORK/'guest.img').write_text(payload)
        result = subprocess.run(['/bin/bash', '-euc', test, 'test', mode, WORK],
                                check=True, capture_output=True, text=True, timeout=5)
        budget = 360 if mode == 'pristine' else 600
        assert result.stdout.startswith('QEMU_WAIT mode='+mode+' ')
        assert result.stdout.endswith(f' budget_s={budget} marker_hint={hint}\n')
    print('PASS two guest wait budgets and five raw-image wakeup controls')


def hook():
    root = WORK/'guest'
    root.mkdir()
    report, capture = root/guest.REPORT, root/guest.PRIMARY
    tally = root/'attempts'
    # Stand-ins for the other probes. Run the actual host-built BView
    # workload on the last step, through the generated shell.
    simulated = guest.checks(True) + guest.checks(False) + guest.DIRECT
    for name in {row[0] for row in simulated}:
        body = ['#!/bin/sh', 'case "$*" in']
        for target, args, code, output in simulated:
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
if [ "$STARTING" = 1 ] && [ ! -f registrar ]; then
    echo 'FATAL: be_roster is not valid. Is the registrar running?'
    touch registrar
    exit 75
fi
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
        for name, args, _, _ in guest.DIRECT:
            command = 'run_check '+name+' '+args[0]
            assert text.count(command) == int(mesa)
            if mesa:
                assert text.index('run_check n150_desktop_run --check-view') < text.index(command)
        assert '--qualify' not in text and 'probes=complete' not in text
        text = (text.replace('/boot/home/Desktop', str(root)).replace(guest.BASE, str(root)+'/')
                .replace(guest.PLAYER, str(root/'N150Player'))
                .replace('/boot/system/bin/n150_desktop_run', str(exe))
                .replace('/bin/sleep 1', '/bin/sleep 0.02').replace('/bin/sync', ':'))
        subprocess.run(['/bin/sh'], cwd=root, env=dict(os.environ, VGA='1', **env),
                       input=text+'\nwait\n', text=True, check=True, timeout=8)

    capture.write_text(FOREIGN.replace('rejected', 'confirmed'))
    launch(True)
    assert not report.exists() and not tally.exists()
    capture.write_text(FOREIGN)
    for mesa, attempts in ((True, 3), (False, 1)):
        launch(mesa, STARTING='1')
        good = report.read_bytes()
        assert len(tally.read_text().splitlines()) == attempts
        summary = guest.validate(good, TAG, mesa, True)
        extract(mesa, good, attempts)
        assert summary['attempts'] == attempts and summary['wait_ticks'] >= attempts-1
        assert (summary['width'], summary['height']) == (640, 480) and summary['sync_us']['p95'] == 800
        for counts in (b'view_attempts=13 wait_ticks=20', b'view_attempts=2 wait_ticks=0',
                       b'view_attempts=1 wait_ticks=61', b'view_attempts=0 wait_ticks=4'):
            line = next(s for s in good.splitlines() if s.startswith(b'view_attempts='))
            rejects(guest.validate, good.replace(line, counts), TAG, mesa, True)
        if mesa:
            for name, args, _, output in guest.DIRECT:
                row = (output[0]+'\n').encode()
                result = ('end='+name+' rc=0').encode()
                assert good.count(row) == good.count(result) == 1
                for bad in (good.replace(row, b''), good.replace(row, row+row),
                            good.replace(row, row.replace(b'private', b'stock', 1)),
                            good.replace(row, row.replace(b'GPU=NOT_RUN', b'GPU=PASS')),
                            good.replace(result, result[:-1]+b'1')):
                    rejects(guest.validate, bad, TAG, True, True)
            print('PASS two Direct loaders after BView, ten missing, duplicate, provider, GPU and exit mutations refused')
            diagnostic = guest.NO_REGISTRAR.encode() + b'\n'
            retry = b'view_retry=1 rc=75\n'
            again = b'view_retry=2 rc=75\n'
            assert diagnostic + retry + again in good
            for bad in (good.replace(diagnostic, diagnostic*2),
                        good.replace(diagnostic, b'FATAL: unexpected failure\n'),
                        good.replace(retry, b''), good.replace(retry, retry*2),
                        good.replace(retry, b'view_retry=1 rc=1\n'),
                        good.replace(again, retry), good.replace(again, again+diagnostic),
                        good.replace(b'view_attempts=3', b'view_attempts=2')):
                rejects(guest.validate, bad, TAG, mesa, True)
            print('PASS registrar startup and silent retry, 8 inconsistent startup reports refused')
        rejects(guest.validate, good, TAG, mesa, False)
        for before, after in ((b'971b', b'971a'), (b'UNMEASURED', b'PASS'), (b'rgb_pixels=1740800', b'rgb_pixels=1')):
            rejects(guest.validate, good.replace(before, after), TAG, mesa, True)
    launch(True, FLIP='1', FAIL_AT='3')
    assert b'probe=N150Player' not in report.read_bytes()
    assert b'probe=n150-va-direct' not in report.read_bytes()
    rejects(guest.validate, report.read_bytes(), TAG, True, True)
    (root/'N150Player').write_text('#!/bin/sh\nexit 75\n')
    launch(True)
    assert report.read_bytes().count(b'end=N150Player rc=75') == 1
    assert b'probe=n150-va-direct' not in report.read_bytes()
    rejects(guest.validate, report.read_bytes(), TAG, True, True)
    launch(False, FLIP='1', FAIL_AT='3')
    assert tally.read_text() == 'x\n' and 'pixel mismatch' in report.read_text()
    rejects(guest.validate, report.read_bytes(), TAG, False, True)
    launch(False, NOT_READY='1')
    assert len(tally.read_text().splitlines()) == 12 and 'rc=75' in report.read_text()
    rejects(guest.validate, report.read_bytes(), TAG, False, True)
    print('PASS foreign VGA gate, both Mesa profiles, 12 startup attempts max, no retry after read error, QEMU=NOT_RUN')


client()
present()
hook()
poll()
