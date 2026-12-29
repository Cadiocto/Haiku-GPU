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
    comp = (draw.parent/'Compositor.cpp').read_text()
    assert comp.count('if (!cursorLocked || !_ComposeDesktop(remaining, screenDamage))\n\t\t_DrawBands(screenDamage);') == 1
    assert comp.count('layer->splitOpaque = false;') == 1
    assert comp.count('part.IntersectWith(layer->splitOpaque ? &layer->cpuOpaque : &layer->opaque);') == 1
    assert comp.index('layer->splitOpaque = false;') < comp.index('fBandBackground = &remaining;')
    assert comp.index('fBandBackground = &remaining;') < comp.index('!_ComposeDesktop(remaining, screenDamage)')
    if comp.count('PresentDesktopDamage(') != 2 or 'held.Include(&changed);' not in comp:
        raise SystemExit('missing timed damage or retry')
    (out/'compositor.cpp').write_text(comp)
    (out/'compositor.h').write_bytes((draw.parent/'Compositor.h').read_bytes())
    engine = (draw/'DrawingEngine.cpp').read_text()
    (out/'engine.cpp').write_text(engine)
    (out/'interface.h').write_bytes((draw/'HWInterface.h').read_bytes())
    (out/'interface.cpp').write_bytes((draw/'HWInterface.cpp').read_bytes())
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


edit('namespace {', '#include "N150FrameClient.h"\n#include "N150FrameSampler.h"')
edit('bool IsValid()', 'bool Contains(BRect r) const { return left<=r.left && right>=r.right'
     ' && top<=r.top && bottom>=r.bottom; }\n\tbool IsValid()')
edit('struct BRegion {', '''struct clipping_rect { int32 left,top,right,bottom; };
struct BRegion {
	clipping_rect spans[64]{};
	BRegion()=default;
	BRegion(BRect rect):clip(rect) {
		spans[0]={int(rect.left),int(rect.top),int(rect.right),int(rect.bottom)};
	}
	clipping_rect RectAtInt(int32 i) const { assert(i>=0 && i<pieces); return spans[i]; }
	BRect Frame() const { return clip; }
	void MakeEmpty() { pieces=0; }
	bool Intersects(clipping_rect r) const {
		return Intersects(BRect(r.left,r.top,r.right,r.bottom));
	}
	// These fixtures use disjoint, separated spans. Real RenkuOS can
	// re-band adjacent rectangles during both Include and Exclude.
	void Exclude(clipping_rect r) {
		for (int i=0;i<pieces;++i) {
			if (memcmp(&spans[i],&r,sizeof(r))) continue;
			spans[i]=spans[--pieces];
			if (pieces==1) clip={float(spans[0].left),float(spans[0].top),
				float(spans[0].right),float(spans[0].bottom)};
			return;
		}
	}
	void Include(clipping_rect r) {
		assert(pieces<64);
		spans[pieces++]=r;
		if (pieces==1) clip={float(r.left),float(r.top),float(r.right),float(r.bottom)};
	}
	void IntersectWith(const BRegion* other) {
		auto saved=*this;
		MakeEmpty();
		for (int i=0;i<saved.pieces;++i) {
			for (int j=0;j<other->pieces;++j) {
				const auto box=saved.RectAt(i)&other->RectAt(j);
				if (box.IsValid()) Include({int(box.left),int(box.top),int(box.right),int(box.bottom)});
			}
		}
	}
	bool operator==(const BRegion& other) const {
		if (pieces!=other.pieces) return false;
		for (int i=0;i<pieces;++i) {
			int n=0;
			for (int j=0;j<pieces;++j)
				n+=!memcmp(&spans[i],&other.spans[j],sizeof(clipping_rect));
			if (n!=1) return false;
		}
		return true;
	}
	bool Intersects(BRect area) const {
		for (int i=0;i<pieces;++i) if (area.Intersects(RectAt(i))) return true;
		return false;
	}''')
edit('struct Lock {', 'struct Lock { bool IsLocked() const { return held; }')
edit('Lock fFloatingOverlaysLock;', '''Lock fFloatingOverlaysLock;
	n150_render::FrameClient fFrameClient;
	n150_render::FrontSampler fFrontSampler;
	bool TryDesktopMove(RenderingBuffer*,const BRegion&,int32,int32,bool&);
	bool TryDesktopLayers(RenderingBuffer*,const n150_render::LayerBatch&);
	bool TryDesktopBatch(RenderingBuffer*,const BRegion&,const rgb_color&,const BRegion* = nullptr);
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
edit('struct Painter {','''enum { B_OP_COPY=1,B_SOLID_HIGH=2 };
struct DrawState {
	bool masked=false,subpixel=false;
	const void* GetAlphaMask() const { return masked ? this:nullptr; }
	bool SubPixelPrecise() const { return subpixel; }
};
struct Painter {
	rgb_color high{};
	int mode=B_OP_COPY,pattern=B_SOLID_HIGH;
	void SetDrawState(const DrawState*,int32,int32) {}
	rgb_color HighColor() const { return high; }
	int DrawingMode() const { return mode; }
	int Pattern() const { return pattern; }
	BRect AlignRect(BRect r) const { return r; }
	BRect TransformAndClipRect(BRect r) const { return ClipRect(r); }
	void FillRect(BRect) { ++stock; }''')
edit('assert(n==0); return clip;', '''assert(n>=0 && n<pieces);
		if (pieces==1) return clip;
		const auto& r=spans[n];
		return {float(r.left),float(r.top),float(r.right),float(r.bottom)};''')
edit('bool fHasRendererOffset=false;', '''bool fHasRendererOffset=false;
	bool fDesktopOpaqueState=false;
	void SetDrawState(const DrawState*,int32,int32);
	void FillRect(BRect);
	void FillRegion(BRegion&);''')
src += '#define ASSERT_PARALLEL_LOCKED() ((void)0)\n#define debug_printf std::printf\n'
for sig in ('static n150_render::Surface\ndesktop_view(', 'void\nAccelerantHWInterface::ReportDesktopTraffic(',
            'bool\nAccelerantHWInterface::TryDesktopMove(',
            'bool\nAccelerantHWInterface::TryDesktopLayers(',
            'bool\nAccelerantHWInterface::TryDesktopBatch(', 'bool\nAccelerantHWInterface::TryDesktopBlt('):
    src += method(hw, sig)
for sig in ('bool\nDrawingEngine::GetSingleClippedFillRect(',
            'void\nDrawingEngine::SetDrawState(',
            'void\nDrawingEngine::FillRect(BRect r)',
            'void\nDrawingEngine::FillRegion(BRegion& r)',
            'void\nDrawingEngine::FillRect(BRect r, const rgb_color& color)',
            'void\nDrawingEngine::FillRegion(BRegion& r, const rgb_color& color)',
            'BRect\nDrawingEngine::CopyRect('):
    src += method(engine, sig)
src += '#include "layer-kit.h"\n'
for sig in ('bool\nCompositor::_TryDesktopLayers(', 'void\nCompositor::_DrawBand(',
            'void\nCompositor::_Copy(',
            'void\nCompositor::_Fill(', 'void\nCompositor::_Blend('):
    src += method(comp, sig)
src += '#undef max_c\n#undef min_c\n'
(out/'drawing.inc').write_text(src+'#undef ASSERT_PARALLEL_LOCKED\n#undef debug_printf\n')

(out/'front.inc').write_text(''.join(method(hw, sig) for sig in (
    'status_t\nAccelerantHWInterface::PresentDesktopDamage(',
    'status_t\nAccelerantHWInterface::_CopyBackToFront(')))

# Keep only the screen fixture when compiling with the real RenkuOS
# BRegion/BRect. No Linux stand-in for the clipping library in that test.
region = '''#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <Region.h>
#include <GraphicsDefs.h>
#include "N150FrameClient.h"
#include "N150FrameSampler.h"
#define system_time() 1
'''
region += src[src.index('struct RenderingBuffer {'):src.index('enum { B_OP_COPY=1')]
region += method(hw, 'static n150_render::Surface\ndesktop_view(')
region += method(hw, 'bool\nAccelerantHWInterface::TryDesktopLayers(')
region += src[src.index('#include "layer-kit.h"'):]
(out/'regions.cpp').write_text(region+'#include "fragments.inc"\n')
