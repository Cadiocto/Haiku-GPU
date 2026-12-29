#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile both pinned region loops with the same staged CopyRect and transport."""
from pathlib import Path
import sys

out, upstream = map(Path, sys.argv[1:])
drawing = (out/'drawing.inc').read_text()
engine = (out/'engine.cpp').read_text()
stock = (upstream/'src/servers/app/drawing/DrawingEngine.cpp').read_text()


def method(source, name):
    assert source.count(name) == 1, name
    start = source.index(name)
    return source[start:source.index('\n}', start)+2]+'\n\n'


# Use the platform BRect and BRegion, including merging and rebinding.
kit = (out/'regions.cpp').read_text().split('bool\nAccelerantHWInterface::TryDesktopLayers')[0]


def inject(before, extra):
    global kit
    assert kit.count(before) == 1, before
    kit = kit.replace(before, extra+before)


inject('struct Lock {', 'static int64_t lockStart, lockTotal, longest;\n')
inject('lock.held=!lock.fail;', 'lockStart=now(); ')
inject('lock.held=false;', '''if (lock.held) {
		const auto us=now()-lockStart;
		lockTotal+=us;
		longest=std::max(longest,us);
	} ''')
inject('Lock fFloatingOverlaysLock;', '''bool hidden=false;
	BRegion dirty;
	unsigned invalidations=0;
	bool HideFloatingOverlays(BRect = {}) { assert(!hidden); return hidden=true; }
	void ShowFloatingOverlays() { assert(hidden); hidden=false; }
	void Invalidate(BRect r) {
		assert(hidden && !fFloatingOverlaysLock.held);
		dirty.Include(r);
		++invalidations;
	}
	''')
kit += method(drawing, 'bool\nAccelerantHWInterface::TryDesktopBlt(')
kit += method(drawing, 'bool\nAccelerantHWInterface::TryDesktopMove(')
kit += '''#undef system_time
#define ASSERT_PARALLEL_LOCKED() ((void)0)
using HWInterface=AccelerantHWInterface;
template<class T, int> using BStackOrHeapArray=std::vector<T>;
struct DrawingEngine {
	HWInterface* fGraphicsCard;
	bool fHasRendererOffset=false;
	void CopyRegion(BRegion*,int32,int32);
	void CopyBefore(BRegion*,int32,int32);
	BRect CopyRect(BRect,int32,int32) const;
	void _CopyRect(uint8*,uint32,uint32,uint32,int32,int32) const;
};
'''
kit += engine[engine.index('class AutoFloatingOverlaysHider {'):engine.index('class DrawTransaction {')]
kit += method(engine, 'BRect\nDrawingEngine::CopyRect(')
kit += method(engine, 'void\nDrawingEngine::_CopyRect(')
kit += engine[engine.index('struct node {'):engine.index('void\nDrawingEngine::CopyRegion(')]
kit += method(engine, 'void\nDrawingEngine::CopyRegion(')
kit += method(stock, 'void\nDrawingEngine::CopyRegion(').replace('::CopyRegion(', '::CopyBefore(')
(out/'moves.inc').write_text(kit)
