#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay high desktop traffic against the real filter and the Live ZIP writer.

The 105 s interval bounds a host stress test. The private VLD minute precedes
Release. Software audio references run after Release, leaving final.log immutable.
"""
import hashlib
import os
from pathlib import Path
import runpy
import shutil
import subprocess as sp
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
RUN = ROOT/'experiments/run002'
APP = RUN/'app_server'
source, load = map(Path, sys.argv[1:])
script = (APP/'N150-Run.sh').read_text()
start = script.index('snapshot() {')
snapshot = script[start:script.index('\n}\n', start)+2]
sid = '27'*16
stages = 'owner_module pci_reserve n150_open attach desktop_start desktop_bind'.split()
boot = [f'n150_sid={sid} n150_route stage={stage} status=0 end\n' for stage in stages]
boot[4:4] = ['N150_IRIS authority=absent delegated=0\n', 'N150_MEDIA authority=absent delegated=0 profiles=0\n',
             'N150_BCS_PCI publisher=71 gen=73 bus=0 slot=2 function=0 class=196608 bar0_flags=4 bar2_flags=12\n']
header = 'KERN: '
intro = ''.join(header+line for line in boot)
parse = runpy.run_path(str(APP/'review-cadence.py'))['stores']
review = runpy.run_path(str(RUN/'research/tl18-coordination/owner-13/review-suite.py'))
assert script.index('\nfinish_session\n') < script.index('\nav_reference av24 Audio24 105 24\n') < script.index('\nav_reference av30 Audio30 105 30\n')
assert 'av_reference av60 Audio60 105 60' in script and '++n<=16000' in script
assert 'c->completed%16' in (RUN/'kernel/NativeRenderService.cpp').read_text()
daemon = (source/'src/servers/syslog_daemon/syslog_output.cpp').read_text()
assert 'sLogMaxSize = 524288;' in daemon and 'sMaxHistory = 1;' in daemon and 'syslog_max_size' in daemon
assert 'bufferSize > 262144' in (source/'src/system/kernel/debug/debug.cpp').read_text()
assert 'home/config/settings/kernel/drivers' in (source/'src/system/boot/loader/load_driver_settings.cpp').read_text()
assert 'AddFilesToHaikuImage home config settings kernel drivers' in (
    source/'build/jam/images/definitions/minimum').read_text()


def settings(root):
    # Check the disposable image only. Never write into the OS checkout.
    for enabled in ('0', '1'):
        os.environ['TL18_PROFILE'] = enabled
        api = runpy.run_path(str(RUN/'boot/minimum_live.py'))
        for name in set(api['INPUTS']) | {api['KERNEL']}:
            (root/name).parent.mkdir(exist_ok=True, parents=True)
            shutil.copyfile(source/name, root/name)
        path = root/api['KERNEL']
        initial = path.read_bytes()
        if enabled == '1':
            path.write_bytes(initial+b'\n')
            try:
                api['stage'](root)
            except ValueError as exc:
                assert 'unexpected minimum input' in str(exc)
            else:
                raise AssertionError('unexpected settings input accepted')
            path.write_bytes(initial)
        api['stage'](root)
        data = path.read_bytes()
        if enabled == '0':
            assert data == initial
            continue
        assert data.startswith(initial) and hashlib.sha256(data).hexdigest() == api['STAGED'][api['KERNEL']]
        options = dict(row.split() for row in data[len(initial):].decode().splitlines() if row and row[0] != '#')
        assert options == {'syslog_max_size':'8388608', 'syslog_buffer_size':'262144'}
        sys.path.insert(0, str(RUN/'boot'))
        check = runpy.run_path(str(RUN/'boot/check-live-closure.py'))['check_log_settings']

        class Image:
            root = 0

            def directory(self, inode):
                parts = 'home/config/settings/kernel/drivers/kernel'.split('/')
                return {parts[inode]:inode+1}

            def stream(self, inode):
                assert inode == 6
                return path.read_bytes()

        check(Image())
        path.write_bytes(initial)
        try:
            check(Image())
        except ValueError as exc:
            assert 'unexpected TL18 kernel driver settings' in str(exc)
        else:
            raise AssertionError('missing change accepted in image')
        return int(options['syslog_max_size'])


def collect(directory, current, previous=None, failure=''):
    (directory/'syslog').write_text(current)
    rotated = directory/'syslog.1'
    if previous is None:
        rotated.unlink(missing_ok=True)
    else:
        rotated.write_text(previous)
    code = snapshot+'\nlogdir=. fatal= board_seen= pci_epoch=0 session='+sid+'\nsnapshot desktop\nprintf "%d %s" "$?" "$fatal"\n'
    proc = sp.run(['bash', '-u', '-c', code], cwd=directory, text=True, capture_output=True, timeout=60, check=True)
    assert proc.stdout == (('1 '+failure) if failure else '0 ') and not proc.stderr, (proc, failure)
    return (directory/'desktop.log').read_text()


def rotate(parts, limit):
    # prepare_output() tests file size before each write. Only one previous
    # segment is retained by the pinned daemon.
    files, size = [[]], 0
    for part in parts:
        if size >= limit:
            files.append([])
            size = 0
        files[-1].append(part)
        size += len(part)
    return ''.join(files[-1]), ''.join(files[-2]) if len(files) > 1 else None


def sustained(directory, size):
    # Simulate 128 KiB of earlier boot chatter and 8 KiB/s of other output.
    # This is injected pressure, not an estimate of the target's log rate.
    filler = 'USER: '+('x'*505)+'\n'
    parts = [filler]*256 + [intro]
    expected, traffic = list(boot), 0
    peak = 0
    for line in load.read_text().splitlines(True):
        if not line.startswith('SECOND '):
            assert len(line) < 1024
            parts.append(header+line)
            traffic += len(parts[-1])
            if not line.startswith('app_server TL16 '):
                expected.append(line)
                peak = max(peak, len(line))
            continue
        parts.extend([filler]*16)
        sec = int(line.split()[1])
        if sec not in (60, 105):
            continue
        old, past = rotate(parts, 524288)
        result = collect(directory, old, past, 'route_or_service_missing' if sec == 105 else '')
        if sec == 60:
            assert result == ''.join(expected)
        else:
            assert 'n150_route stage=owner_module' not in result
        current, previous = rotate(parts, size)
        assert previous is None
        captured = collect(directory, current)
        assert captured == ''.join(expected) and len(expected) < 16000
        assert captured.count('N150_BCS_WORK ') == 1+sec*60*4//16
        assert captured.count('frame_mode ') == sec//2 and captured.count('frame_intervals ') == 8*(sec//2)
        _, mode, delivery = parse(captured.splitlines(), (9900000, 9900005+sec*1000000, 16667))
        assert mode['nominal_mHz'] == 60000 and delivery['late_gaps'] == 0 and delivery['max_gap_us'] == 16667
        print(f'CAPACITY model_s={sec} BCScount={sec*60*4} KERN_B={traffic} total_B={len(current)} '
              f'filtered_B={len(captured)} rows={len(expected)} default_lost={int(sec == 105)} profile_lost=0')
    assert sec == 105
    return captured, peak


def archive(lab, data, peak):
    # All nine ledger copies use the longest capture, even the first two.
    root = lab/'N150-Results'
    root.mkdir()
    logs = ('before', 'desktop', 'after', 'kernel', 'mixed-kernel', 'hcp-kernel', 'vld-start', 'vld-kernel', 'final')
    for key in logs:
        (root/(key+'.log')).write_text(data)
    for name in ('BUILD.txt', 'SUMMARY.txt'):
        (root/name).write_text('HOST_FIXTURE\n')
    code = (APP/'N150SuiteReport.cpp').read_text().replace('/boot/home/Desktop/N150-Results', str(root))
    tool = lab/'report'
    sp.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-O2', '-Werror', '-fno-exceptions', '-fno-rtti',
            '-no-pie', '-fsanitize='+os.environ.get('SANITIZE', 'undefined'), '-fno-sanitize-recover=all',
            '-I'+str(APP), '-x', 'c++', '-', '-o', tool], input=code, text=True, check=True)
    sp.run([tool, 'archive'], check=True, timeout=30)
    files, _ = review['read_zip'](lab/'N150-Results.zip')
    assert all(files[key+'.log'] == data.encode() for key in logs)
    # Extrapolate only this mix of record sizes. Use the longest trace name
    # and full-width numbers for the separate audio output files.
    events = runpy.run_path(str(RUN/'integration/review-playback.py'))['EVENTS']
    line = 'N150_TIMING_V1_ROW '+'9'*10+' '+'9'*20+' 65535 '+max(events, key=len)+(' -'+'9'*19)*6+'\n'
    assert 'Rate() ? 65536 : 16384' in (RUN/'integration/N150PlaybackTrace.h').read_text()
    budget = 16000*peak*len(logs)+len(line)*(16384+65536*3)
    assert max(16000*peak, len(line)*65536) < 32 << 20 and budget < 128 << 20
    directory = sum(46+len(name) for name in review['NAMES'])
    metadata = 22+sum(76+2*len(name) for name in review['NAMES'])
    assert directory <= 4096 and metadata <= 8192
    print(f'CAPACITY peak_row_B={peak} nine_logs_and_timing_model_B={budget} directory_B={directory} '
          f'ZIP_overhead_B={metadata} CRC=OK GPU=NOT_RUN')


with tempfile.TemporaryDirectory() as work:
    lab = Path(work)
    limit = settings(lab/'source')
    captured, peak = sustained(lab, limit)
    archive(lab, captured, peak)
    marker = 'N150_BCS_WORK gen=73 client=4 seq=16 fills=0 copies=16 regions=16 verified=1\n'
    for stamp in ('', '2026-12-29 12:00:00 '):
        part = stamp+header+marker[:12]
        tail = stamp+header+marker[12:]
        assert collect(lab, part+tail, intro) == ''.join(boot)+marker
        # The same bytes across a rotation lack a trusted line boundary.
        collect(lab, tail, intro+part, 'lost_or_unsafe_log')
        assert collect(lab, intro, part) == ''.join(boot)
    for drop in ('<DROP>', '<TRUNC>'):
        collect(lab, intro+header+drop+'\n', failure='lost_or_unsafe_log')
    repeated = header+'app_server TL18 frame_moves batches=0 rects=0 pixels=0 complete=1\n'
    filled = intro+repeated*(16000-len(boot))
    assert collect(lab, filled).count('\n') == 16000
    collect(lab, filled+repeated, failure='log_limit')
    print('PASS syslog receipt retention, interrupted rotation refusal, sender split, DROP, TRUNC, row limit')
