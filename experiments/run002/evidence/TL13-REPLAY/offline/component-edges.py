#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Disassemble ELF call sites from isolated outputs. No claims about execution."""
import hashlib, re, subprocess as sp, sys
from pathlib import Path


def check(ok, label):
    if not ok:
        raise ValueError(label)


def audit(path, required):
    print('ELF_SHA256',path.name,hashlib.sha256(path.read_bytes()).hexdigest())
    # Restrict the disassembly to the actual functions with a unique signed size.
    symbols = sp.check_output(['nm','-SC','--defined-only',path],text=True).splitlines()
    funcs = {}
    for row in symbols:
        item = row.split(maxsplit=3)
        if len(item)==4 and item[2] in ('T','t','W') and '[clone' not in item[-1]:
            label = item[-1].split('(')[0]
            funcs.setdefault(label,[]).append((int(item[0],16),int(item[1],16)))
    total = 0
    for caller, targets in required.items():
        check(len(funcs.get(caller,()))==1, ('ambiguous or missing caller',caller))
        base,size = funcs[caller][0]
        check(size>0 and size<1<<20, caller)
        rows = sp.check_output(['objdump','-dC','--no-show-raw-insn',
              '--start-address='+hex(base),'--stop-address='+hex(base+size),path],text=True).splitlines()
        calls = {}
        for row in rows:
            mat = re.fullmatch(r'\s*([0-9a-f]+):\s+(?:call|jmp)q?\s+[0-9a-f]+\s+<(.+)>',row)
            if not mat or '+0x' in mat[2]:
                continue
            name = mat[2].removesuffix('@plt').split('(')[0]
            calls.setdefault(name,[]).append(mat[1])
        for target in targets:
            check(target in calls, (caller, 'no static site to', target))
            print('STATIC_EDGE',caller,'->',target,*calls[target])
            total += 1
    print('STATIC_COMPONENT_EDGES',path.name,total)


def verify(root):
    app, = (root/'objects').rglob('app_server')
    q = 'n150_render::DesktopQueue::'
    t = 'n150_render::TiledRenderer::'
    a = 'AccelerantHWInterface::'
    v = 'VideoConsumer::'
    audit(app,{
        a+'TryDesktopBlt':[q+'tryBlt'],
        a+'_CopyBackToFront':[q+'presentCompleted','HWInterface::_CopyBackToFront'],
        q+'tryBlt':[t+'copy',t+'fill',q+'canReadCompleted'],
        q+'presentCompleted':['n150_render::ScreenDamage::flush',q+'canReadCompleted']})
    audit(root/'media/MediaPlayer',{
        v+'BufferReceived':[v+'_QueueBuffer',v+'_DropBuffer','BBuffer::Recycle'],
        v+'_QueueBuffer':['BTimedEventQueue::AddEvent'],
        v+'HandleEvent':[v+'_HandleBuffer','BTimedEventQueue::FlushEvents'],
        v+'_HandleBuffer':['BTimeSource::Now',v+'_DropBuffer',v+'_QueueBuffer','BBuffer::Recycle']})
    audit(root/'media/n150-va-worker.so',{
        'n150_va_attach':['avcodec_is_open'],
        'n150_va_configure':['av_buffer_ref','av_buffer_unref'],
        'n150_va_advance':['vaSyncSurface2','Run002EnsureCpuFrame','n150_media::copyCpuSurface','av_frame_unref'],
        'Run002EnsureCpuFrame':['av_hwframe_transfer_data','av_frame_move_ref'],
        'n150_va_seek':['av_frame_unref'],
        'n150_va_close':['av_buffer_unref'],
        'n150_media::probeVaDecode':['vaGetConfigAttributes','vaCreateConfig','vaQuerySurfaceAttributes',
            'vaCreateSurfaces','vaCreateContext','vaDestroyContext','vaDestroySurfaces','vaDestroyConfig']})
    print('COMPONENT_EDGES=PASS STATIC_ONLY LIVE_INCLUSION_UNTESTED HARDWARE_UNTESTED')


if __name__ == '__main__':
    verify(Path(sys.argv[1]))
