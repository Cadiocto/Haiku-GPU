#!/usr/bin/env python3
"""Generate four tiny synthetic colour-bar streams for the native Media Kit smoke test."""
from pathlib import Path
import subprocess
import sys
import tempfile

codes = (('H264','libx264',[]),
         ('HEVC','libx265',['-x265-params','pools=none:frame-threads=1:log-level=error']),
         ('VP9','libvpx-vp9',[]),
         ('AV1','libaom-av1',['-cpu-used','8']))
out = Path(sys.argv[1])
with tempfile.TemporaryDirectory() as work:
    src = Path(work)/'src.mkv'
    text = ['// Generated synthetic clips; no source media included.','#pragma once']
    for name,encoder,extra in codes:
        subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-f','lavfi','-i',
                        'color=red:s=64x64:r=60,drawbox=x=32:y=0:w=32:h=64:color=blue:t=fill',
                        '-an','-frames:v','3','-c:v',encoder,'-pix_fmt','yuv420p','-threads','1',
                        '-flags:v','+bitexact','-fflags','+bitexact','-map_metadata','-1',
                        *extra,str(src)], check=True)
        data = src.read_bytes()
        if len(data) > 16000:
            raise RuntimeError(f'unexpected fixture size for {name}: {len(data)}')
        text.append(f'static constexpr unsigned char k{name}[] = {{')
        for i in range(0,len(data),16):
            text.append('  '+','.join(f'0x{x:02x}' for x in data[i:i+16])+',')
        text.append('};')
out.write_text('\n'.join(text)+'\n')
