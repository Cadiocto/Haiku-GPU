#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Software references for the seven clips passed to the synthetic VA harness.
A synthetic surface contains a stamp, not the decoded image. Never score it
as a hardware decode. Store hashes over tightly packed visible planes only.
"""
from array import array
from hashlib import sha256
from pathlib import Path
import json
import os
import subprocess as sp
import sys
import time

PROFILES = {('h264', 8): 'High', ('hevc', 8): 'Main', ('hevc', 10): 'Main 10',
            ('vp9', 8): 'Profile 0', ('vp9', 10): 'Profile 2',
            ('av1', 8): 'Main', ('av1', 10): 'Main'}


def require(ok, label):
    if not ok:
        raise ValueError(label)


def digest(blob):
    return sha256(blob).hexdigest()


def probe(path):
    data = sp.check_output(['ffprobe', '-v', 'error', '-threads', '1',
                            '-show_streams', '-show_frames', '-select_streams', 'v',
                            '-of', 'json', path])
    return json.loads(data)


def decode(path, fmt):
    return sp.check_output(['ffmpeg', '-v', 'error', '-xerror', '-nostdin',
                            '-threads', '1', '-filter_threads', '1', '-hwaccel', 'none',
                            '-i', path, '-map', '0:v:0', '-fps_mode', 'passthrough',
                            '-threads', '1', '-pix_fmt', fmt, '-f', 'rawvideo', '-'])


def pack(frame, pixels, bits):
    # Independent reference for the planar -> NV12/P010 packing operation.
    plane = pixels // 4
    if bits == 8:
        uv = bytearray(plane * 2)
        uv[::2] = frame[pixels:pixels + plane]
        uv[1::2] = frame[pixels + plane:]
        return frame[:pixels] + uv
    values = array('H', frame)
    if sys.byteorder == 'big':
        values.byteswap()
    require(max(values) < 1024, 'out of range 10-bit sample')
    out = array('H', (v << 6 for v in values))
    out[pixels::2], out[pixels+1::2] = out[pixels:pixels + plane], out[pixels + plane:]
    if sys.byteorder == 'big':
        out.byteswap()
    return out.tobytes()


def verify(path, codec, bits):
    info = probe(path)
    stream, = info['streams']
    profile = PROFILES[codec, bits]
    planar, surface = ('yuv420p', 'nv12') if bits == 8 else ('yuv420p10le', 'p010le')
    require((stream['profile'], stream['codec_name'], stream['time_base'])
            == (profile, codec, '1/1000'), stream)
    frames = info['frames']
    pts = [((i + (2 if i >= 8 else 0)) * 1000 + 15) // 30 for i in range(16)]
    require([f['best_effort_timestamp'] for f in frames] == pts, 'frame count/PTS')
    for f in frames:
        require((f['width'], f['height'], f['pix_fmt'], f['color_space'], f['color_range'])
                == (128, 80, planar, 'bt709', 'tv'), f)
    start = time.monotonic_ns()
    yuv = decode(path, planar)
    elapsed = (time.monotonic_ns() - start) // 1000
    packed = decode(path, surface)
    pixels = 128 * 80
    stride = pixels * 3 // 2 * (1 if bits == 8 else 2)
    require(len(yuv) == len(packed) == stride * len(pts), 'incomplete decode')
    hashes = []
    for i, t in enumerate(pts):
        part = slice(i * stride, (i + 1) * stride)
        require(pack(yuv[part], pixels, bits) == packed[part], f'YUV mismatch at {t} ms')
        hashes.append(digest(packed[part]))
    record = dict(source='test-va-streams.sh:lavfi/testsrc2@30', codec=codec, profile=profile,
                  bits=bits, format=surface, width=128, height=80, range='tv', matrix='bt709',
                  frames=len(pts), pts_ms=pts, sha256=digest(path.read_bytes()),
                  cpu_planar_sha256=digest(yuv), cpu_surface_sha256=digest(packed),
                  cpu_frame_sha256=hashes, cpu_cli_wall_us=elapsed, errors=0,
                  packing='PASS', vcs='NOT_RUN', hardware_yuv='NOT_RUN')
    if 'RUN002_CLIP_DIR' in os.environ:
        target = Path(os.environ['RUN002_CLIP_DIR'])
        require(target.is_absolute() and target.is_dir(), 'use an absolute output directory')
        name = f'{codec}-{bits}'
        (target / (name + '.mkv')).write_bytes(path.read_bytes())
        (target / (name + '.json')).write_text(json.dumps(record, indent=2) + '\n')
    print('CPU_CLIP', json.dumps(record, separators=(',', ':')))


def controls():
    def generate(name, size, encoder):
        sp.run(['ffmpeg', '-nostdin', '-v', 'error', '-y', '-f', 'lavfi',
                '-i', f'testsrc2=size={size}:rate=30', '-frames:v', '3', '-threads', '1',
                '-c:v', encoder, name], check=True)

    generate('a.h264', '128x80', 'libx264')
    generate('b.h264', '96x64', 'libx264')
    resize = Path('resize.h264')
    resize.write_bytes(Path('a.h264').read_bytes() + Path('b.h264').read_bytes())
    require([(f['width'], f['height']) for f in probe(resize)['frames']]
            == [(128, 80)] * 3 + [(96, 64)] * 3, 'resolution change')
    # VP8 is outside the Renku codec mask. Exercise the software decoder.
    generate('unsupported.webm', '96x64', 'libvpx')
    require(probe('unsupported.webm')['streams'][0]['codec_name'] == 'vp8', 'VP8')
    data = decode('unsupported.webm', 'nv12')
    require(len(data) == 96 * 64 * 3 // 2 * 3, 'VP8 fallback')
    Path('damaged.h264').write_bytes(resize.read_bytes()[:16])
    rejected = sp.run(['ffmpeg', '-v', 'error', '-xerror', '-nostdin', '-hwaccel', 'none',
                       '-f', 'h264', '-i', 'damaged.h264', '-f', 'null', '-'],
                      stdout=sp.DEVNULL, stderr=sp.PIPE)
    require(rejected.returncode > 0 and rejected.stderr, 'truncated H264 accepted')
    print('CPU_CONTROLS resize=128x80->96x64 frames=6 vp8=3 nv12_sha256=' + digest(data),
          'damaged_h264=REJECTED vcs=NOT_RUN')


if __name__ == '__main__':
    if sys.argv[1:] == ['--controls']:
        controls()
    else:
        verify(Path(sys.argv[1]), sys.argv[2], int(sys.argv[3]))
