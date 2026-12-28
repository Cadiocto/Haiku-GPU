// SPDX-License-Identifier: MIT
// Compile the actual CopyRect and TryDesktopBlt extracted by emit.py.
// Only RAM, mocks and a software rotation oracle. No display or GPU.
#include <ctime>
static void wiredScroll(unsigned angle)
{
	using Clock=std::chrono::steady_clock;
	const auto ns=[](Clock::duration d) {
		return std::chrono::duration_cast<std::chrono::nanoseconds>(d).count();
	};
	const auto cpu=[]() {
		timespec stamp{};
		assert(!clock_gettime(CLOCK_THREAD_CPUTIME_ID,&stamp));
		return uint64_t(stamp.tv_sec)*1000000000+stamp.tv_nsec;
	};
	AccelerantHWInterface hw;
	hw.fRotation=angle;
	Painter painter;
	DrawingEngine engine{&painter,&hw};
	auto& q=hw.fDesktopQueue;
	for (unsigned i=0;i<W*H;++i) hw.back.data[i]=0xff000000u|i;
	auto expected=hw.back.data,panel=hw.front.data;
	auto run=[&](const char* label,Rect s,int x,int y,bool prepared,unsigned fresh) {
		const auto frozen=expected;
		const auto prior=q.traffic();
		const auto counts=q.counts();
		const auto gen=hw.fDesktopGeneration;
		const auto n=s.width*s.height;
		const BRect source(s.x,s.y,s.x+s.width-1,s.y+s.height-1);
		const Rect damage{x,y,s.width,s.height};
		DesktopQueue::Receipt out{};
		const auto start=Clock::now();
		const auto thread=cpu();
		const auto touched=engine.CopyRect(source,x-s.x,y-s.y);
		const auto moved=Clock::now();
		assert(q.presentCompleted(desktop_view(&hw.back),desktop_view(&hw.front),
			angle,gen,{gen,true},&damage,1,out)==DesktopQueue::Transfer::Published);
		const auto cost=cpu()-thread;
		const auto end=Clock::now();
		assert(!engine.stock && !painter.stock && out.pixels==n);
		assert(touched.left==x && touched.top==y && touched.right==x+s.width-1
			&& touched.bottom==y+s.height-1);
		// Freeze only the oracle, compare all four bytes and all holes.
		for (unsigned j=0;j<s.height;++j) for (unsigned i=0;i<s.width;++i) {
			const auto dst=(y+j)*W+x+i;
			expected[dst]=frozen[(s.y+j)*W+s.x+i];
			panel[angle==90 ? (x+i)*H+H-1-y-j:(W-1-x-i)*H+y+j]=expected[dst];
		}
		assert(hw.back.data==expected && hw.front.data==panel);
		const auto t=q.traffic();
		const auto loads=t.blits-prior.blits;
		assert(loads==unsigned(fresh!=0) && t.packets-prior.packets==loads);
		assert(t.preparedScrolls-prior.preparedScrolls==unsigned(prepared));
		assert(t.cachedScrollPixels-prior.cachedScrollPixels==(prepared ? n-fresh:0));
		assert(t.cpuScrollPixels-prior.cpuScrollPixels==(prepared ? 0:n));
		assert(q.counts().verifiedPixels-counts.verifiedPixels==fresh);
		assert(q.counts().cpuPixels-counts.cpuPixels==n-fresh);
		assert(!q.counts().backendFailures && !t.discardedScrolls);
		if (!loads) assert(t.controls==prior.controls && t.upload==prior.upload
			&& t.download==prior.download);
		using U=unsigned long long;
		printf("WIRED %s model=1 angle=%u prepared=%u BLT=LOAD=%llu "
			"controls=%llu upload_B=%llu read_B=%llu verified_px=%u cpu_px=%u "
			"cached_px=%llu move_ns=%llu rotate_ns=%llu cpu_pct=%.2f\n",label,
			angle,unsigned(prepared),U(loads),U(t.controls-prior.controls),
			U(t.upload-prior.upload),U(t.download-prior.download),fresh,n-fresh,
			U(t.cachedScrollPixels-prior.cachedScrollPixels),U(ns(moved-start)),
			U(ns(end-moved)),100.0*cost/ns(end-start));
	};
	const Rect large{0,0,W-1,H-1};
	run("cold",large,1,1,false,0);
	assert(!q.active());
	run("return",{1,1,W-1,H-1},0,0,false,0);
	auto edit=[&](int i) {
		expected[i]^=0x40000000;
		hw.back.data[i]^=0x40000000;
	};
	for (int i:{0,37*W+133,(H-2)*W+W-2}) edit(i);
	run("sparse",large,1,1,false,0);
	run("packed_up",{0,1,W,H-1},0,0,false,0);
	run("packed_down",{0,0,W,H-1},0,1,false,0);
	const Rect stripe{0,40,W-1,1};
	run("stripe",stripe,1,40,true,W-1);
	assert(q.active());
	run("stripe_return",{1,40,W-1,1},0,40,true,0);
	for (int x:{7,655,1800}) edit(40*W+x);
	run("stripe_sparse",stripe,1,40,true,3);
	++hw.fDesktopGeneration;
	run("remap",{0,0,1024,2},1,1,true,2048);
	run("active_large",large,1,1,false,0);
	const auto old=q.traffic();
	const auto counts=q.counts();
	const auto noop=engine.CopyRect({10,11,30,31},0,0);
	const auto miss=engine.CopyRect({-30,10,-10,31},40,0);
	const auto outside=engine.CopyRect({1900,10,1919,31},40,0);
	printf("CLIP angle=%u unchanged=%d stationary_blt=%llu verified_px=%llu "
		"missing_source_valid=%d missing_dest_valid=%d\n",angle,
		int(hw.back.data==expected && hw.front.data==panel),
		(unsigned long long)(q.traffic().blits-old.blits),
		(unsigned long long)(q.counts().verifiedPixels-counts.verifiedPixels),
		int(miss.IsValid()),int(outside.IsValid()));
	assert(noop.left==10 && noop.top==11 && noop.right==30 && noop.bottom==31);
	assert(!miss.IsValid() && !outside.IsValid() && !engine.stock);
	assert(q.traffic().controls==old.controls && q.counts().verifiedPixels==counts.verifiedPixels
		&& q.counts().cpuPixels==counts.cpuPixels && hw.back.data==expected && hw.front.data==panel);
	assert(q.close());
}
