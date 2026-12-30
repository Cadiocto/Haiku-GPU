#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare packet timing and H.264 syntax with an independent FFmpeg CPU decode."""
from hashlib import sha256
import json
from pathlib import Path
import re
import subprocess as sp
import sys


def require(ok, why):
    if not ok:
        raise ValueError(why)


def metadata(clip, delay, dpb):
    trace = sp.run(['ffmpeg', '-nostdin', '-v', 'info', '-i', clip, '-map', '0:v:0',
                    '-c', 'copy', '-bsf:v', 'trace_headers', '-f', 'null', '-'],
                   check=True, stderr=sp.PIPE, text=True).stderr
    for name, value in (('max_num_ref_frames', dpb), ('max_num_reorder_frames', delay),
                        ('max_dec_frame_buffering', dpb)):
        observed = re.findall(r'\b'+name+r'\s+\S+\s*=\s*(\d+)', trace)
        require(observed and all(int(v) == value for v in observed), name)
    reference = False
    b = bref = 0
    for word, value in re.findall(r'\b(nal_ref_idc|slice_type)\s+\S+\s*=\s*(\d+)', trace):
        if word == 'nal_ref_idc':
            reference = int(value) != 0
        elif int(value) % 5 == 1:
            b += 1
            bref += int(reference)
    require(b > 0 and bool(bref) == (delay == 2), 'B reference depth')
    return b, bref


def fixture(work, decoder, delay, pyramid):
    dpb = delay+2
    clip = work/f'high-{delay}.mp4'
    planes = clip.with_suffix('.nv12')
    order = clip.with_suffix('.txt')
    sp.run(['ffmpeg', '-nostdin', '-v', 'error', '-n', '-f', 'lavfi', '-i',
            'testsrc2=size=256x144:rate=30000/1001', '-frames:v', '48', '-filter_threads', '1',
            '-threads', '1', '-c:v', 'libx264', '-preset', 'medium', '-profile:v', 'high',
            '-pix_fmt', 'yuv420p', '-g', '16', '-bf', str(delay+1), '-x264-params',
            'threads=1:lookahead-threads=1:keyint=16:min-keyint=16:scenecut=0:b-adapt=0:'
            'open-gop=0:ref=3:b-pyramid='+pyramid, '-video_track_timescale', '90000',
            '-fflags', '+bitexact', '-flags:v', '+bitexact', clip], check=True)
    b, bref = metadata(clip, delay, dpb)
    probe = ['ffprobe', '-v', 'error', '-threads', '1', '-select_streams', 'v:0',
             '-of', 'json', '-show_entries']
    packets = json.loads(sp.check_output(probe+['packet=pts,dts,duration,flags', clip]))['packets']
    frames = json.loads(sp.check_output(probe+['frame=pts,pict_type,key_frame', clip]))['frames']
    require(len(packets) == len(frames) == 48, 'incomplete stream')
    pts = [p['pts'] for p in packets]
    require(sorted(pts) == [i*3003 for i in range(48)] and sorted(pts) != pts, 'decode order')
    require(sum(f['pict_type'] == 'B' for f in frames) == b, 'B frames')
    with order.open('x') as out:
        print(dpb, delay, file=out)
        for i, (p, f) in enumerate(zip(packets, frames)):
            require(p['dts'] == (i-delay)*3003 and p['duration'] == 3003, 'DTS')
            require(f['pts'] == i*3003 and (i % 16 == 0) == bool(f['key_frame']) ==
                    ('K' in p['flags']), 'keyframe or PTS drift')
            print(p['pts'], p['dts'], f['pict_type'], file=out)
    sp.run(['ffmpeg', '-nostdin', '-v', 'error', '-xerror', '-hwaccel', 'none',
            '-threads', '1', '-filter_threads', '1', '-i', clip, '-map', '0:v:0',
            '-pix_fmt', 'nv12', '-fps_mode', 'passthrough', '-threads', '1',
            '-f', 'rawvideo', planes], check=True)
    data = planes.read_bytes()
    stride = 256*144*3//2
    require(len(data) == 48*stride and
            len({data[i:i+stride] for i in range(0, len(data), stride)}) == 48, 'missing or stale pixels')
    print(f'AVC_REFERENCE dpb={dpb} reorder={delay} B={b} reference_B={bref} '
          f'mp4={sha256(clip.read_bytes()).hexdigest()} nv12={sha256(data).hexdigest()}', flush=True)
    sp.run([decoder, clip, order, planes], check=True)


if __name__ == '__main__':
    folder = Path(sys.argv[1])
    for depth, setting in ((1, 'none'), (2, 'normal')):
        fixture(folder, sys.argv[2], depth, setting)
