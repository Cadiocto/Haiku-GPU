// SPDX-License-Identifier: MIT
// Attached to the staged WindowSink in loader-checks.py. Each publication
// writes only the part transferred by the real WindowReadback policy.
#include <cassert>
#include <climits>
int main()
{
	using n150_gl::Box;
	n150_gl::WindowReadback cache;
	WindowSink sink;
	assert(sink.open() && attached && !shows && !draws);
	const Box wide{0,60,1920,1080},tall{585,0,750,1200};
	const BRect full{},letterbox{0,30,959,569},pillarbox{292,0,666,599};
	const auto copy=[&](Box target,unsigned color,BRect expected,bool visible=true) {
		cache.geometry(target);
		auto* data=static_cast<unsigned*>(sink.bits());
		const auto part=cache.region(data);
		std::vector<unsigned> reference(960*600);
		for (int j=0;j<600;++j) for (int i=0;i<960;++i) {
			const auto x=i*2+1-target.x,y=j*2+1-target.y;
			const bool picture=x>=0 && x<target.w && y>=0 && y<target.h;
			const auto at=j*960+i;
			reference[at]=picture ? color:0xff000000u;
			if (i>=part.x && i<part.x+part.w && j>=part.y && j<part.y+part.h)
				data[at]=reference[at];
		}
		cache.copied(data);
		assert(!memcmp(data,reference.data(),sink.size()));
		const auto before=draws;
		assert(sink.publish({},part) && shows==1 && draws==before+1 && src==expected);
		if (visible) assert(dst==expected && screen==reference);
		else assert(dst==bounds);
	};
	for (auto bad:{Box{-1,0,1,1},Box{0,-1,1,1},Box{0,0,0,1},Box{0,0,1,0},
		Box{1,0,960,600},Box{0,1,960,600},Box{INT_MAX,0,960,600},Box{0,0,INT_MAX,1}})
		assert(!sink.publish({},bad) && !shows && !draws);
	copy(wide,1,full);
	copy(wide,2,full);
	copy(wide,3,letterbox);
	copy(wide,4,letterbox);
	const auto previous=screen;
	screen.assign(screen.size(),0);
	attached->Draw(full);
	assert(src==full && dst==full && previous==screen);
	copy(wide,5,full);
	copy(wide,6,letterbox);
	bounds={0,0,479,299};
	copy(wide,7,full,false);
	bounds=full;
	copy(wide,8,full);
	copy(wide,9,letterbox);
	copy(tall,10,full);
	copy(tall,11,full);
	copy(tall,12,pillarbox);
	copy(wide,13,full);
	copy(wide,14,full);
	copy(wide,15,letterbox);
	// Alternate the two bitmaps. Each update starts with the displayed
	// image. A comparison with the previous use of this bitmap is wrong.
	const auto update=[&](int firstRow,int lastRow) {
		auto* data=static_cast<unsigned*>(sink.bits());
		const auto part=cache.region(data);
		assert(part.x==0 && part.y==30 && part.w==960 && part.h==540);
		auto reference=screen;
		if (firstRow>=0) {
			reference[firstRow*960]^=0x100u;
			reference[lastRow*960+959]^=0x200u;
		}
		memcpy(data,reference.data(),sink.size());
		const auto before=draws;
		assert(sink.publish({},part) && screen==reference && shows==1);
		if (firstRow<0) assert(draws==before);
		else assert(draws==before+1 && src==BRect(0,firstRow,959,lastRow) && dst==src);
	};
	const auto previousPixels=sink.stats.sourcePixels;
	update(30,30);
	update(569,569);
	update(171,384);
	update(-1,-1);
	// Expose after a retained frame still restores the latest complete bitmap.
	const auto latest=screen;
	screen.assign(screen.size(),0);
	attached->Draw(full);
	assert(screen==latest && src==full && dst==full);
	assert(!setenv("BUSY","1",1));
	assert(!sink.publish({},wide) && !sink.publish({},{0,0,960,600}));
	assert(draws==20 && !unsetenv("BUSY") && sink.close());
	assert(sink.stats.published==19 && sink.stats.retained==1 && sink.stats.samples==19);
	assert(sink.stats.sourcePixels==previousPixels+(2+384-171+1)*960);
	WindowStats sample;
	sample.record(0,-1,50);
	sample.record(0,51,50);
	assert(!sample.samples);
	for (int i=0;i<121;++i) sample.record(1,100,100+i);
	assert(sample.samples==121 && sample.us[0]==120 && sample.us[119]==119);
	sample.report();
	puts("HOST_WINDOW_PUBLISH=PASS synchronous=18 retained=1 expose=2 invalid=8 resize=2 lock_failure=1");
}
