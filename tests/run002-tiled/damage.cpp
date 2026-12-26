// SPDX-License-Identifier: MIT
#include "N150TiledRenderer.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <chrono>
#include <cstring>
#include <vector>

using namespace n150_render;
namespace {
constexpr uint32_t width=1920,height=1200,pitch=width*4+7,stride=4800;
constexpr size_t pixels=size_t(width)*height,frameBytes=pixels*4;
using Bytes=std::vector<uint8_t>;
void compareFrames(unsigned initial)
{
	using Clock=std::chrono::steady_clock;
	constexpr unsigned frames=32;
	constexpr int64_t period=11357;
	Bytes logical((pitch+3)*height+9),alternate(logical.size()),front(frameBytes+23,0xa4);
	Bytes second=front,wanted=front;
	Surface src{logical.data()+3,logical.size()-3,width,height,pitch};
	Surface dst{front.data()+7,frameBytes,height,width,stride};
	ScreenDamage damage;
	TiledRenderer renderer;
	unsigned angle=initial;
	int64_t tick=0;
	uint64_t total=0;
	std::vector<int64_t> direct,dirty;
	const auto present=[&]() { return damage.present(src,dst,angle,tick,period); };
	const auto reference=[&]() {
		// Independent physical raster walk, all visible pixels + both guards.
		for (unsigned y=0;y<width;++y) for (unsigned x=0;x<height;++x) {
			const unsigned sx=angle==90 ? y:width-1-y;
			const unsigned sy=angle==90 ? height-1-x:x;
			memcpy(wanted.data()+7+y*stride+4*x,src.pixels+sy*src.pitch+sx*4,4);
		}
	};
	for (unsigned i=0;i<frames;++i) {
		tick+=period;
		const bool change=i==8 || i==16 || i==24 || i==28;
		if (change) {
			if (i==8) angle=360-initial;
			if (i==16) dst.pixels=second.data()+7;
			if (i==24) src.pixels=alternate.data()+3;
			if (i==28) src.pitch=pitch+3;
			const auto before=dst.pixels==front.data()+7 ? front:second;
			assert(damage.add({17,11,1,1}));
			assert(present()==Present::Invalid);
			assert(before==(dst.pixels==front.data()+7 ? front:second));
		}
		if (!i || change) {
			// A full union through several updates authorizes the new binding.
			assert(damage.add({0,0,width,height/2}));
			assert(damage.add({0,height/2,width,height/2}));
			total+=pixels;
		} else total+=uint64_t(320)*180;

		const Rect panel{int32_t((71*i)%1550),int32_t((37*i)%995),320,180};
		assert(renderer.fill(src,panel,0xff002211+i*0x10359u,&damage));
		assert(renderer.copy(src,panel.x+31,panel.y+17,src,
			{panel.x-1,panel.y-7,289,163},&damage));
		assert(renderer.composite(src,panel.x,panel.y,src,
			{panel.x+11,panel.y+5,245,124},137,&damage));

		const auto measured=[&](auto task) {
			const auto start=Clock::now();
			task();
			return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
		};
		// Alternate the order to avoid always giving one implementation a warm input.
		if (i%2) direct.push_back(measured(reference));
		dirty.push_back(measured([&] { assert(present()==Present::Published); }));
		if (!(i%2)) direct.push_back(measured(reference));
		assert(damage.publishedPixels()==total);
		assert((dst.pixels==front.data()+7 ? front:second)==wanted);
		assert(present()==Present::Empty);
	}
	assert(renderer.close());
	assert(renderer.counts().verifiedPixels==0 && renderer.counts().cpuPixels>0);
	std::sort(direct.begin(),direct.end());
	std::sort(dirty.begin(),dirty.end());
	const auto us=[](const std::vector<int64_t>& t,size_t percentile) {
		return static_cast<long long>(t[(percentile*t.size()+99)/100-1]/1000);
	};
	printf("PASS TL10 CPU presentation initial=%u frames=%u exact=%u full=5 partial=27"
		" full_oracle_us_p50=%lld p95=%lld dirty_us_p50=%lld p95=%lld"
		" (host RAM, synthetic schedule, no retrace)\n",initial,frames,frames,
		us(direct,50),us(direct,95),us(dirty,50),us(dirty,95));
}

void run(unsigned rotation)
{
	Bytes logical(size_t(pitch)*height+13),front(frameBytes+39,0x68),wanted=front;
	Bytes marked(pixels);
	for (size_t i=0;i<logical.size();++i) logical[i]=uint8_t(i*13u+(i>>7)+(i>>17));
	Surface src{logical.data()+3,logical.size()-3,width,height,pitch};
	Surface dst{front.data()+17,frameBytes,height,width,stride};
	ScreenDamage damage;
	assert(damage.ready());
	int64_t now=4000;
	constexpr int64_t period=11357; // test input, not a display capability
	assert(damage.present(src,dst,rotation,now,period)==Present::Empty);
	uint64_t total=0;
	const auto mark=[&](Rect r) {
		const int64_t stopX=std::min<int64_t>(width,int64_t(r.x)+r.width);
		const int64_t stopY=std::min<int64_t>(height,int64_t(r.y)+r.height);
		for (int64_t y=std::max(0,r.y);y<stopY;++y)
			for (int64_t x=std::max(0,r.x);x<stopX;++x)
				marked[y*width+x]=1;
	};
	const auto add=[&](Rect r) { assert(damage.add(r)); mark(r); };
	const auto verify=[&]() {
		// Inverse oracle for every logical pixel, independent of the tile
		// partition, damage representation, row-store path and SIMD code.
		for (uint32_t y=0;y<height;++y) for (uint32_t x=0;x<width;++x) {
			if (!marked[y*width+x]) continue;
			const uint32_t fx=rotation==90 ? height-1-y:y,fy=rotation==90 ? x:width-1-x;
			memcpy(wanted.data()+17+size_t(fy)*stride+fx*4,src.pixels+size_t(y)*pitch+x*4,4);
			++total;
			marked[y*width+x]=0;
		}
		auto before=logical;
		assert(damage.present(src,dst,rotation,now,period)==Present::Published);
		assert(damage.publishedPixels()==total && front==wanted && before==logical);
		assert(damage.present(src,dst,rotation,now,period)==Present::Empty);
	};
	add({INT32_MIN,INT32_MIN,5,8});
	add({INT32_MAX,INT32_MAX,UINT32_MAX,UINT32_MAX});
	assert(damage.present(src,dst,rotation,now,period)==Present::Empty);
	// Overlap, nested duplicate, clean hole, word edges and clipped corners.
	for (const auto rect:{Rect{-43,-8,107,53},Rect{63,13,129,120},
		Rect{64,13,65,58},Rect{63,13,129,120},Rect{195,1,7,2},
		Rect{1919,1199,UINT32_MAX,UINT32_MAX},Rect{0,1199,1,1},Rect{1919,0,1,1},
		Rect{589,47,19,769},Rect{31,100,64,10},Rect{128,0,64,1}}) add(rect);
	auto bad=dst;
	bad.pitch+=4;
	assert(damage.present(src,bad,rotation,now,period)==Present::Invalid);
	bad=dst; --bad.bytes;
	assert(damage.present(src,bad,rotation,now,period)==Present::Invalid);
	bad=dst; bad.pixels=src.pixels;
	assert(damage.present(src,bad,rotation,now,period)==Present::Invalid);
	assert(damage.present(src,dst,180,now,period)==Present::Invalid);
	assert(damage.present(src,dst,rotation,now,0)==Present::Invalid);
	assert(damage.present(src,dst,rotation,now-1,period)==Present::Invalid);
	assert(damage.present(src,dst,rotation,INT64_MAX-8,period)==Present::Invalid);
	assert(front==wanted && !damage.publishedPixels());
	verify();

	// Scroll, layered composition and clipped fill all report actual damage
	// to the same union. A deferred or regressing sample must not consume it.
	TiledRenderer renderer;
	const Rect fill{81,35,142,38};
	assert(renderer.fill(src,fill,0xffa4c103,&damage));
	mark(fill);
	assert(renderer.copy(src,107,47,src,{81,35,142,38},&damage));
	mark({107,47,142,38});
	assert(renderer.composite(src,114,42,src,{0,52,171,34},123,&damage));
	mark({114,42,171,34});
	assert(renderer.fill(src,{-8,1177,31,25},0xff121314,&damage));
	mark({0,1177,23,23});
	assert(!renderer.active() && !renderer.counts().verifiedTiles && renderer.counts().cpuTiles);
	now+=period;
	assert(damage.present(src,dst,rotation,now-1,period)==Present::Deferred);
	assert(damage.present(src,dst,rotation,now-2,period)==Present::Invalid);
	assert(front==wanted);
	verify();

	// Random dirty regions, including single pixels and scanline seams.
	uint32_t seed=0x488;
	const auto next=[&]() { seed=1664525u*seed+1013904223u; return seed; };
	for (unsigned frame=0;frame<4;++frame) {
		for (unsigned i=0;i<200;++i) {
			const auto x=int32_t(next()%width),y=int32_t(next()%height);
			const Rect r{x,y,1+next()%190,1+next()%91};
			assert(renderer.fill(src,r,next(),&damage));
			mark(r);
		}
		now+=period;
		verify();
	}
	for (auto& b:logical) b^=0x3e;
	add({INT32_MIN,INT32_MIN,UINT32_MAX,UINT32_MAX});
	const auto prior=total;
	now+=5*period;
	verify();
	assert(total-prior==pixels);
	add({0,0,1,1});
	assert(damage.present(src,dst,rotation,now+1,period)==Present::Deferred);
	assert(front==wanted);
	now+=period;
	verify();
	assert(renderer.close());
}
}
int main()
{
	run(90); run(270);
	compareFrames(90); compareFrames(270);
	puts("PASS TL09 M3 logical union, clipped composition, monotonic pacing, 90/270, 1920x1200 -> 1200x1920 stride 4800");
}
