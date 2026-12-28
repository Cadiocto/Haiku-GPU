#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Stage pinned upstream via the Live scripts. Compile those methods against host fixtures."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
base = root/'experiments/run002'
up = Path(sys.argv[1]).resolve()
out = Path(sys.argv[2]).resolve()
out.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory() as work:
    os = Path(work)/'source'
    manifest = Path(work)/'desktop.sha256'
    for line in (root/'tests/run002-m2-desktop/pinned.git').read_text().splitlines():
        _, name = line.split(' ', 1)
        (os/name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(up/name, os/name)
    for script in ('boot/stage-live-desktop.py', 'app_server/stage-desktop-session.py'):
        subprocess.run([sys.executable, '-B', base/script, os, manifest], check=True)
    draw = os/'src/servers/app/drawing'
    engine = (draw/'DrawingEngine.cpp').read_text()
    hw = (draw/'interface/local/AccelerantHWInterface.cpp').read_text()
    shutil.copyfile(manifest, out/'desktop.sha256')


def method(src, sig):
    if src.count(sig) != 1:
        raise SystemExit('missing/ambiguous '+sig)
    start = src.index(sig)
    return src[start:src.index('\n}', start)+2]+'\n\n'


src = (root/'tests/run002-tiled/drawing.cpp').read_text().split('#define ASSERT_PARALLEL_LOCKED')[0]
def edit(old, new):
    global src
    if src.count(old) != 1:
        raise SystemExit('fixture drift '+old)
    src = src.replace(old, new)


edit('namespace {', '#include "N150FrameClient.h"')
edit('bool IsValid()', 'bool Contains(BRect r) const { return left<=r.left && right>=r.right'
     ' && top<=r.top && bottom>=r.bottom; }\n\tbool IsValid()')
edit('struct BRegion {', '''struct clipping_rect { int32 left,top,right,bottom; };
struct BRegion {
	clipping_rect spans[N150_FRAME_MAX]{};
	clipping_rect RectAtInt(int32 i) const { assert(i>=0 && i<pieces); return spans[i]; }
	BRect Frame() const { return clip; }''')
edit('Lock fFloatingOverlaysLock;', '''Lock fFloatingOverlaysLock;
	n150_render::FrameClient fFrameClient;
	bool TryDesktopBatch(RenderingBuffer*,const BRegion&,const rgb_color&);
	void ReportDesktopTraffic();
	bool LockFloatingOverlays() { return !fFloatingOverlaysLock.held; }
	void UnlockFloatingOverlays() {}''')
edit('void FillRect(BRect,const rgb_color&) { ++stock; }',
     '''void FillRect(BRect,const rgb_color&) { ++stock; }
	void FillRectNoClipping(clipping_rect,const rgb_color&) { ++stock; }''')
edit('void FillRect(BRect,const rgb_color&);', '''void FillRect(BRect,const rgb_color&);
	void FillRegion(BRegion&,const rgb_color&);''')
edit('BRect area;', '''BRect area;
	DrawTransaction(DrawingEngine* e,const BRegion& r):engine(e),area(r.Frame()){}''')
src += '#define ASSERT_PARALLEL_LOCKED() ((void)0)\n#define debug_printf std::printf\n'
for sig in ('static n150_render::Surface\ndesktop_view(', 'void\nAccelerantHWInterface::ReportDesktopTraffic(',
            'bool\nAccelerantHWInterface::TryDesktopBatch(', 'bool\nAccelerantHWInterface::TryDesktopBlt('):
    src += method(hw, sig)
for sig in ('bool\nDrawingEngine::GetSingleClippedFillRect(',
            'void\nDrawingEngine::FillRect(BRect r, const rgb_color& color)',
            'void\nDrawingEngine::FillRegion(BRegion& r, const rgb_color& color)',
            'BRect\nDrawingEngine::CopyRect('):
    src += method(engine, sig)
(out/'drawing.inc').write_text(src+'#undef ASSERT_PARALLEL_LOCKED\n#undef debug_printf\n')
