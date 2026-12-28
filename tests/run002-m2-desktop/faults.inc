// SPDX-License-Identifier: MIT
#include "bounded.inc"
#include "scroll.inc"
// Access the private handles only inside the driver fixture.
static void m2Faults()
{
	Bytes logical(1920*1200*4,0x33),panel(logical.size(),0xda);
	Surface back{logical.data(),logical.size(),1920,1200,7680};
	Surface front{panel.data(),panel.size(),1200,1920,4800};
	const uint32_t color=0xff3378aa;
	const Rect target{0,0,11,7};
	const auto start=opens;
	waiting=true;
	DesktopQueue idle;
	for (int64_t tick=0;tick<256;++tick)
		assert(!idle.tryBlt(back,front,90,1,target,0,0,&color,tick*1000000));
	assert(opens==start+4 && !attempts && idle.close());
	Bytes pixels=pattern();
	assert(!n150_try_offscreen_solid_fill(pixels.data(),pixels.size(),64,32,pitch,
		B_RGB32,{0,0,9,7},{0,0,0,0}));
	assert(!n150_try_offscreen_solid_fill(pixels.data(),pixels.size(),width,height,pitch,
		B_RGB32,{0,0,9,7},{0,0,0,0}));
	BRect touched{};
	assert(!n150_try_offscreen_copy(pixels.data(),pixels.size(),width,height,pitch,
		B_RGB32,{0,0,9,7},1,1,touched));
	assert(!attempts && !allocations && pixels==pattern());
	waiting=false;
	clean();
	for (unsigned fault=0;fault<4;++fault) {
		const auto initial=attempts;
		TiledRenderer renderer;
		assert(renderer.open());
		auto expected=pattern();
		Bytes source=expected,output=expected;
		for (unsigned repeat=0;repeat<3;++repeat) {
			if (repeat==1) {
				// Damage a skipped source or padding chunk in the slot,
				// then exercise lost source and destination read integrity.
				if (!fault) areas[0][5]^=0x40;
				if (fault==1) areas[1][N150_RENDER_CHUNK+4]^=1;
				if (fault>=2) corruptRead=fault-1;
			}
			const int x=13+29*repeat;
			reference(view(expected),x,1,view(source),target,255);
			assert(renderer.copy(view(output),x,1,view(source),target));
			assert(output==expected && renderer.active()==(repeat==0));
		}
		const auto& traffic=renderer.traffic();
		assert(traffic.blits==2 && traffic.reused==3*N150_RENDER_CHUNK);
		assert(attempts==initial+2 && renderer.counts().backendFailures==1);
		assert(renderer.counts().verifiedTiles==1 && renderer.counts().cpuTiles==2);
		assert(!corruptRead && renderer.close());
		clean();
	}
	boundedDesktop();
	preparedDesktop();
	puts("PASS desktop NOT_STARTED 4 queries in 256 probes, 0 startup BLTs, "
		"4 cached-slot/read corruptions detected, no replay");
}
