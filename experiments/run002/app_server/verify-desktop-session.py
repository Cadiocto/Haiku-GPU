#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check the staged frame client in an extracted app_server in addition to TL17."""
from pathlib import Path
import argparse
import hashlib
from os import environ
import re
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument('app_server', type=Path)
parser.add_argument('--wrapped-model', action='store_true')
args = parser.parse_args()
data = args.app_server.read_bytes()


def require(ok, why):
    if not ok:
        raise SystemExit(why)


require(data[:6] == b'\x7fELF\x02\x01' and data[18:20] == b'>\0', 'app_server ABI')
for marker in (b'/dev/misc/n150_render', b'app_server TL18 frame_total', b'app_server TL18 frame_layers',
               b'app_server TL18 frame_moves', b'commit_B=%llu requests=%llu declined=%llu'):
    require(marker in data, 'missing '+marker.decode())
listing = subprocess.check_output(['objdump', '-dC', args.app_server], text=True, errors='replace')


def body(name):
    labels = [line for line in listing.splitlines() if '<'+name+'(' in line and line.endswith(')>:')]
    require(len(labels) == 1, 'missing or ambiguous '+name)
    return listing.split(labels[0], 1)[1].split('\n\n', 1)[0]


def calls(src, marker):
    return any(marker in line and any(op in line.split() for op in ('call', 'jmp'))
               and '+0x' not in line.partition(marker)[2] for line in src.splitlines())


client = 'n150_render::FrameClient::'
for route in ('TryDesktopBlt', 'TryDesktopBatch', 'TryDesktopLayers', 'TryDesktopMove'):
    require(calls(body('AccelerantHWInterface::'+route), '<'+client+'submit('),
            'missing frame submission '+route)
if not args.wrapped_model and environ.get('TL18_PROFILE', '0') == '1':
    for marker in (b'TL18 compose_probe', b'TL18 compose_start', b'TL18 compose_cpu'):
        require(marker in data, 'missing '+marker.decode())
    require(calls(body('AccelerantHWInterface::VerifyDesktopComposition'), '<'+client+'submit('),
            'missing verified compositor submission')
    print('COMPOSITOR_ELF=PASS CALL=FrameClient::submit EXECUTED=0')
print('DESKTOP_MOVE_ELF=PASS CALL=FrameClient::submit EXECUTED=0')
submit = body(client+'submit')
require(calls(submit, '<n150_render::DesktopQueue::canReadCompleted('), 'desktop binding')
require('4e150011' in submit, 'missing frame control')
# The pinned RenkuOS C++ unistd.h implements ioctl as an inline __ioctl call.
ioctl_name = '__wrap_ioctl' if args.wrapped_model else '__ioctl'
require(any(re.search(r'\bcall\s.*<'+ioctl_name+r'(?:@[^>]*)?>', line)
            for line in submit.splitlines()), 'frame ioctl call')
print('FRAME_CLIENT_ELF='+hashlib.sha256(data).hexdigest())
print('FRAME_CLIENT_STATIC=single,batch,layers,binding,ioctl '
      'mode='+('WRAPPED_MODEL' if args.wrapped_model else 'NATIVE_STATIC')+' GPU=NOT_RUN')
