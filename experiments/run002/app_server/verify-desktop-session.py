#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check the staged frame client in an extracted app_server in addition to TL17."""
from pathlib import Path
import argparse
import hashlib
from os import environ
import re
import subprocess
import runpy

own_part = runpy.run_path(str(Path(__file__).with_name('verify-elf-part.py')))['own_part']

parser = argparse.ArgumentParser()
parser.add_argument('app_server', type=Path)
parser.add_argument('--wrapped-model', action='store_true')
parser.add_argument('--ram-profile', action='store_true')
args = parser.parse_args()
data = args.app_server.read_bytes()


def require(ok, why):
    if not ok:
        raise SystemExit(why)


require(not args.ram_profile or (not args.wrapped_model and environ.get('TL18_PROFILE') == '1'),
        'RAM profile requires native TL18')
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
    if args.ram_profile:
        for marker in (b'TL18 compose_probe', b'TL18 compose_prepared', b'TL18 compose_cpu',
                       b'n150.tl18.panel', b'application/x-vnd.RenkuOS-N150Panel'):
            require(marker in data, 'missing RAM marker '+marker.decode())
        require(b'app_server TL18 compose_start verified=' not in data, 'legacy compositor auto-probe')
        route = 'AccelerantHWInterface::'
        control = body(route+'VerifyDesktopComposition')
        for method in ('_StartRamPanel', '_ProbeRamPanel', '_StopRamPanel'):
            require(calls(control, '<'+route+method+'('), 'missing RAM control '+method)
        require(calls(body(route+'_ProbeRamPanel'), '<'+client+'submit('), 'missing RAM probe submission')
        for method in ('_StartRamPanel', '_PublishRamPanel'):
            require(calls(body(route+method), '<__ioctl@plt>'), 'missing RAM panel ioctl '+method)
        stop = body(route+'_StopRamPanel')
        if not calls(stop, '<__ioctl@plt>') or not calls(stop, '<'+route+'_ResumeRamPanel('):
            # GCC may peel the selected-panel path into its own .part.N.
            # Both mandatory edges must be in that one bound method.
            stop = own_part(listing, stop, route+'_StopRamPanel')
            print('RAM_STOP_SPLIT=BOUND_SAME_METHOD')
        require(calls(stop, '<__ioctl@plt>'), 'missing RAM panel ioctl _StopRamPanel')
        require(calls(stop, '<'+route+'_ResumeRamPanel('), 'missing RAM return edge')
        require(calls(body(route+'_ResumeRamPanel'), '<'+route+'_OpenRamOutputLocked('), 'missing CPU resume edge')
        require(calls(body(route+'_OpenRamOutputLocked'), '<HWInterface::CopyBackToFront('), 'missing CPU publication edge')
        print('RAM_PANEL_ELF=PASS START=LINKED PROBE=LINKED STOP=LINKED CPU_RETURN=LINKED EXECUTED=0')
    else:
        for marker in (b'TL18 compose_probe', b'TL18 compose_start', b'TL18 compose_cpu'):
            require(marker in data, 'missing '+marker.decode())
        verify = 'AccelerantHWInterface::VerifyDesktopComposition'
        probe = body(verify)
        if not calls(probe, '<'+client+'submit('):
            # GCC may peel the fast refusal path off into a wrapper. Follow
            # only a single direct edge from this method to its own .part.N.
            # An unused clone elsewhere in the binary is not evidence.
            part = r'<'+re.escape(verify)+r'\(\) \[clone \.part\.[0-9]+\]>'
            edges = re.findall(r'(?m)\b(?:call|jmp)\s+([0-9a-f]+) ('+part+r')$', probe)
            require(len(edges) == 1, 'missing verified compositor submission')
            addr, label = edges[0]
            labels = re.findall(r'(?m)^([0-9a-f]+) '+re.escape(label)+r':$', listing)
            require(len(labels) == 1 and int(labels[0], 16) == int(addr, 16), 'unbound compositor clone')
            probe = listing.split(labels[0]+' '+label+':', 1)[1].split('\n\n', 1)[0]
            require(calls(probe, '<'+client+'submit('), 'missing verified compositor submission')
    print('COMPOSITOR_ELF=PASS CALL=FrameClient::submit EXECUTED=0')
    if environ.get('TL18_LATE_ROTATION', '1') == '1':
        require(b'app_server N150_WINDOW_BLT ' in data, 'missing window accounting')
        require(calls(body('AccelerantHWInterface::TryWindowBatch'), '<'+client+'submit('),
                'missing window batch submission')
        for method in ('TryDesktopBlt', 'TryDesktopBatch'):
            require(('WindowBufferHWInterface::'+method+'(') in listing, 'missing window route '+method)
        print('WINDOW_BUFFER_ELF=PASS CALL=FrameClient::submit EXECUTED=0')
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
