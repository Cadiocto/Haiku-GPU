#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe the TL18 frame ACQUIRE at the real driver hook in the host model.

Run with a trusted, clean cc770a0 tree and the recovered RenderFrameAbi.h.
No driver files are modified. A successful exit confirms a missing API.
"""
from pathlib import Path
import tempfile, subprocess, shutil, sys, os
if len(sys.argv) != 3:
    raise SystemExit('usage: python3 -B probe-frame-control.py CLEAN_SNAPSHOT RenderFrameAbi.h')
src = Path(sys.argv[1]).resolve(strict=True)
abi = Path(sys.argv[2]).resolve(strict=True)
with tempfile.TemporaryDirectory(prefix='tl18-check-') as scratch:
    tmp = Path(scratch)/'copy'
    shutil.copytree(src,tmp,ignore=shutil.ignore_patterns('.git'))
    shutil.copyfile(abi,tmp/'tests/run002-tl18/RenderFrameAbi.h')
    p = tmp/'tests/run002-tl18/fixture.py'
    s = p.read_text()
    anchor = '    assert(fd>=0 && queryState(fd)==N150_RENDER_BACKEND_READY);'
    if s.count(anchor)!=1 or s.count("'''void desktopClient()")!=1:
        raise SystemExit('unexpected TL18 model fixture')
    s=s.replace("'''void desktopClient()", "'''#include \"RenderFrameAbi.h\"\nvoid desktopClient()")
    probe = """
    n150_frame_command acquire{};
    acquire.version=N150_FRAME_VERSION;
    acquire.operation=N150_FRAME_ACQUIRE;
    const auto rc=hooks->control(sessions[fd-kFd],N150_FRAME_CONTROL,&acquire,sizeof(acquire));
    assert(rc==B_NOT_SUPPORTED && !acquire.generation && !acquire.source && !acquire.destination);
    puts("TL18_FRAME_PROBE backend=READY ACQUIRE=B_NOT_SUPPORTED GPU=NOT_RUN");
"""
    p.write_text(s.replace(anchor,anchor+probe))
    r = subprocess.run(['bash','tests/run002-tl18/check.sh'],cwd=tmp,
        env=dict(os.environ,PYTHONDONTWRITEBYTECODE='1'),
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    lines = r.stdout.splitlines()
    for line in lines:
        if line.startswith(('TL18_FRAME_PROBE ', 'PASS Desktop ')):
            print(line)
    count = sum(x.startswith('TL18_FRAME_PROBE ') for x in lines)
    if r.returncode or count != 4:
        print('\n'.join(lines[-20:]),file=sys.stderr)
        raise SystemExit('Baseline not reproduced')
    print('TL18 baseline: 4/4 READY sessions rejected frame ACQUIRE. Hardware not exercised.')
