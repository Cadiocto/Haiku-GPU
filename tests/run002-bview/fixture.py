#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Extend the Interface Kit fixture with a VGA desktop and failures around individual frames."""
from pathlib import Path
import sys

kit = (Path(__file__).resolve().parents[1]/'run002-tl18-desktop/desktop-kit.h').read_text()


def edit(old, new):
    global kit
    if kit.count(old) != 1:
        raise SystemExit('fixture drift at '+old)
    kit = kit.replace(old, new)


edit('return (*index)++ ?', 'return getenv("NO_SERVER") || (*index)++ ?')
edit('if (status) *status=B_OK;', 'if (status) *status=getenv("NO_APP") ? -1:B_OK;')
edit('bool IsValid() { return true; }',
     'bool IsValid() { return !getenv("NO_SCREEN") && !(getenv("LOST_SCREEN") && syncs>=4); }')
edit('return {0,0,1919,1199};', '''assert(IsValid());
		if (getenv("NEW_MODE") && syncs>=4) return {0,0,1023,767};
		if (getenv("SMALL")) return {0,0,319,239};
		if (getenv("VGA")) return {0,0,639,479};
		return {0,0,1919,1199};''')
edit('static unsigned width;', 'static unsigned width,reads,syncs;')
edit('tick+=500;', 'tick+=500; ++syncs;')
edit('void MoveTo(int x,int y) { frame=', 'void MoveTo(int x,int y) { if (getenv("NO_MOVE")) return; frame=')
edit('b->data=pixels;', '''assert(++reads==syncs);
		const int n=getenv("FAIL_AT") ? atoi(getenv("FAIL_AT")):0;
		const auto& frame=current->frame;
		assert(width==400 && frame.l==(Frame().r+1-400)/2 && frame.t==(Frame().b+1-256)/2);
		if (reads==unsigned(n) && getenv("BAD_READ")) return -1;
		const bool partial=reads==unsigned(n) && getenv("PARTIAL");
		std::copy_n(pixels.begin(),pixels.size()-partial,b->data.begin());
		if (reads==unsigned(n) && getenv("FLIP")) b->data[400*75+395]^=0x010000;
		if (getenv("ALPHA")) b->data[53]^=0xff000000;''')
Path(sys.argv[1]).write_text(kit)
