#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the production private application and exercise the playback loop with model windows."""
import os
from pathlib import Path
import struct
import subprocess as sp
import sys
import tempfile
import zipfile

tests = Path(__file__).resolve().parent
root = tests.parents[1]/'experiments/run002'
up = Path(sys.argv[1]).resolve()
app = Path(sys.argv[2]).resolve()/'src/apps/mediaplayer'
h = up/'headers'
model_only = '--model-only' in sys.argv[3:]
assert all(arg == '--model-only' for arg in sys.argv[3:])
assert (app/'N150PlayerWindow.h').read_bytes() == (root/'integration/N150PlayerWindow.h').read_bytes()
assert (app/'N150DesktopRun.h').read_bytes() == (root/'app_server/N150DesktopRun.h').read_bytes()
assert (app/'MainApp.cpp').read_text().count('n150_player::run(argv[2])') == 1
with tempfile.TemporaryDirectory() as work:
    temp = Path(work)
    cxx = [os.environ.get('CXX', 'g++'), '-Wall', '-Wextra', '-Werror', '-O2', '-std=gnu++17']
    if not model_only:
        (temp/'types.h').write_text('#include <stdint.h>\n#include <stddef.h>\n#include <sys/types.h>\n'
            '#include <config/types.h>\ntypedef __haiku_addr_t addr_t;\n')
        dirs = [h, h/'os', *(h/'os').glob('*'), h/'private/interface', h/'private/shared',
                h/'os/add-ons/graphics', app, *app.glob('*'), *(app/'media_node_framework').glob('*')]
        # Host byte-order intrinsic substitutes only for Haiku's libc macro.
        units = ('MainApp.cpp', 'supplier/MediaTrackVideoSupplier.cpp', 'supplier/ProxyVideoSupplier.cpp',
                 'VideoView.cpp', 'media_node_framework/video/VideoTarget.cpp')
        objects = []
        for unit in units:
            objects.append(temp/(Path(unit).stem+'.o'))
            sp.run([*cxx, '-Wno-unused-parameter', '-Wno-multichar', '-D__HAIKU__', '-include', temp/'types.h',
                    '-D__swap_int32=__builtin_bswap32', *['-isystem'+str(d) for d in dirs if d.is_dir()],
                    '-c', app/unit, '-o', objects[-1]], check=True)
        symbols = sp.check_output(['nm', '-uC', temp/'MainApp.o'], text=True)
        for symbol in ('MediaTrackVideoSupplier::MediaTrackVideoSupplier(', 'ProxyVideoSupplier::SetSupplier(',
                       'VideoView::SetBitmap(', 'BMediaFile::ReleaseTrack(', 'BScreen::ReadBitmap(',
                       'BView::CopyBits(', 'BView::FillRegion(', 'BView::Sync('):
            assert symbol in symbols, symbol
        # Link the actual local C++ calls across these translation units.
        sp.run([cxx[0], '-r', *objects, '-o', temp/'joined.o'], check=True)
        joined = sp.check_output(['nm', '-C', temp/'joined.o'], text=True)
        for symbol in (' T ProxyVideoSupplier::FillBuffer(', ' T MediaTrackVideoSupplier::ReadFrame(',
                       ' T n150ObserveRead(', ' T n150_player_copy_v1'):
            assert symbol in joined, symbol
        symbols = sp.check_output(['nm', '-uC', temp/'joined.o'], text=True)
        for symbol in ('n150ObserveRead(', 'MediaTrackVideoSupplier::MediaTrackVideoSupplier(',
                       'ProxyVideoSupplier::SetSupplier(', 'VideoView::SetBitmap('):
            assert symbol not in symbols, symbol
        for symbol in ('BMediaTrack::ReadFrames(', 'BMediaTrack::DecodedFormat(', 'BView::DrawBitmapAsync('):
            assert symbol in symbols, symbol
    headers = ('Application Bitmap Entry MediaFile MediaRoster MediaTrack OS Region Screen View Window '
               'MediaTrackVideoSupplier ProxyVideoSupplier VideoView')
    for name in headers.split():
        (temp/(name+'.h')).touch()
    (temp/'N150PlayerWindow.h').write_bytes((app/'N150PlayerWindow.h').read_bytes())
    # Use the same supplier methods as the interactive GUI. The host model
    # supplies the Media Kit endpoint and the window/bitmap API only.
    with (temp/'supplier.inc').open('w') as stream:
        for unit, name in (('MediaTrackVideoSupplier', 'ReadFrame'), ('ProxyVideoSupplier', 'FillBuffer')):
            source = (app/'supplier'/(unit+'.cpp')).read_text()
            i = source.index('status_t\n'+unit+'::'+name+'(')
            print(source[i:source.index('\n}\n\n', i)+2], file=stream)
    tool = temp/'player'
    sp.run([*cxx, '-pthread', '-no-pie', '-fsanitize='+os.environ.get('SANITIZE', 'undefined'),
            '-fno-sanitize-recover=all', '-I'+work, '-I'+str(app),
            '-I'+str(app/'media_node_framework/video'), tests/'player-window.cpp',
            '-o', tool], check=True)
    corpus = root/'research/tl18-coordination/video-139'
    for archive in corpus.glob('clips-*.zip'):
        with zipfile.ZipFile(archive) as z:
            if 'h264-ip.mkv' in z.namelist():
                movie, index = z.read('h264-ip.mkv'), z.read('h264-ip.nvp')
                break
    pts = [struct.unpack_from('<I', index, 40+12*i)[0] for i in range(8)]
    raw = sp.check_output(['ffmpeg', '-v', 'error', '-threads', '1', '-filter_threads', '1',
                           '-i', 'pipe:0', '-pix_fmt', 'bgra', '-f', 'rawvideo', 'pipe:1'], input=movie)
    assert len(raw) == 8*256*144*4

    def invoke(mode='cpu', fault='ok', rc=0, data=raw):
        env = dict(os.environ, RENKU_N150_VAAPI_DEVICE='invalid', RENKU_N150_PRIVATE_VA='direct')
        env.pop('EXPECT_COPY', None)
        if mode == 'avc-copy':
            env['EXPECT_COPY'] = '1'
        result = sp.run([tool, mode, fault], input=data, capture_output=True, env=env, timeout=10)
        assert result.returncode == rc, (mode, fault, result.returncode, result.stderr)
        if rc:
            assert not result.stdout
            if fault.startswith('close-'):
                assert b'phase=close' in result.stderr and b'closed=0' in result.stderr
                if fault == 'close-hang':
                    assert b'blocked_quit=1 owner_live=1' in result.stderr and b'timeout=1' in result.stderr
            return
        lines = result.stdout.decode().splitlines()
        assert len(lines) == 9 and all('PASS' not in row for row in lines)
        hashes = set()
        for i, line in enumerate(lines[:-1]):
            assert line.startswith(f'N150_PLAYER_FRAME n={i} pts_us={pts[i]} ')
            record = dict(field.split('=') for field in line.split()[1:])
            hashes.add(record['bgr_fnv64'])
            assert int(record['sync_us']) >= int(record['due_us'])
            assert int(record['second_us']) >= int(record['checked_us']) >= int(record['sync_us'])
        assert len(hashes) == 8
        assert f'request={mode} frames=8 eof=1 release=1 closed=1' in lines[-1]
        assert ('late=7 ' if fault == 'late' else 'late=0 ') in lines[-1]
        assert lines[-1].endswith('scanout=UNMEASURED hardware_verdict=NONE')

    invoke()
    invoke('avc-copy')
    copy_faults = 'cpu-fallback reopen no-close child-failed pid missing bytes'.split()
    for failure in copy_faults:
        invoke('avc-copy', failure, 1)
    invoke(fault='late')
    invoke(fault='close-interrupt')
    for failure in ('close-spawn', 'close-resume', 'close-unstarted', 'close-lock', 'close-hang'):
        invoke(fault=failure, rc=1)
    print('MIXED_CLOSE_HOST=PASS joined=1 interrupted=1 unresolved=5 blocked_quit=1 '
          'owner_retained=1 native_ports=MOCK GPU=NOT_RUN')
    invoke('other', rc=2)
    invoke(rc=1, data=raw[:256*144*4]*8)
    faults = ('portrait roster path tracks format timeout pts shape count blank size decode stale-scroll '
              'batch exposure position hidden readback video desktop lock short eof eof-count release '
              'overlay dropped single position-drift').split()
    for name in faults:
        invoke(fault=name, rc=1)
    print(f'PASS private player host headers={int(not model_only)} model windows=2 frames=8 moves=16 '
          f'negative={len(faults)+len(copy_faults)+2} decode=CPU TARGET=NOT_RUN GPU=NOT_RUN')
