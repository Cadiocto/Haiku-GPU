// SPDX-License-Identifier: MIT
#include "N150TiledRenderer.h"
#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <thread>
#include <time.h>
#include <vector>

using namespace n150_render;
namespace {
constexpr uint32_t width=1920,height=1200,pitch=width*4+7,stride=4800;
constexpr size_t pixels=size_t(width)*height,bytes=pixels*4;
using Bytes=std::vector<uint8_t>;
using Ticket=DesktopQueue::Ticket;
using Receipt=DesktopQueue::Receipt;

struct Buffers {
	Bytes logical=Bytes(size_t(pitch)*height+17,0x71),front=Bytes(bytes+23,0xbc);
	Surface src{logical.data()+3,logical.size()-3,width,height,pitch};
	Surface dst{front.data()+7,bytes,height,width,stride};

	void verify(unsigned rotation) const {
		for (unsigned y=0;y<width;++y) for (unsigned x=0;x<height;++x) {
			const auto u=rotation==90 ? y:width-1-y;
			const auto v=rotation==90 ? height-1-x:x;
			assert(!memcmp(dst.pixels+y*stride+x*4,src.pixels+v*pitch+u*4,4));
		}
		for (size_t i=0;i<7;++i) assert(front[i]==0xbc);
		for (size_t i=7+bytes;i<front.size();++i) assert(front[i]==0xbc);
	}
};

void lifecycle()
{
	Buffers b,other;
	DesktopQueue q,foreign;
	Ticket a,busy;
	Receipt out{Present::Invalid,721};
	auto src=b.src,dst=b.dst;
	auto bad=src;
	--bad.width;
	assert(!q.begin(bad,1,a) && !q.begin(src,0,a));
	assert(q.begin(src,1,a) && !q.open());
	assert(!q.begin(src,1,busy) && !q.close());
	assert(!q.submit({&foreign,a.serial}) && !q.reclaim(a,out));
	assert(q.present(dst,1,90,100,10)==Present::Empty);
	assert(q.fill(a,{5,3,200,119},0xff96201d));
	assert(q.submit(a) && !q.submit(a));
	assert(!q.fill(a,{1,2,3,4},0) && !q.copy(a,0,0,src,{1,2,3,4}));
	assert(!q.reclaim(a,out) && !q.begin(src,1,busy) && !q.close());
	const auto original=b.front;
	bad=dst;
	bad.pitch+=4;
	assert(q.present(bad,1,90,100,10)==Present::Invalid);
	bad=dst;
	bad.pixels=src.pixels;
	assert(q.present(bad,1,90,100,10)==Present::Invalid);
	assert(q.present(dst,2,90,100,10)==Present::Invalid);
	assert(!q.reclaim(a,out) && out.pixels==721 && b.front==original);
	assert(q.present(dst,1,90,100,10)==Present::Published);
	assert(!q.cancel(a) && !q.close() && !q.begin(src,1,busy));
	assert(!q.reclaim({&foreign,a.serial},out) && out.pixels==721);
	assert(q.reclaim(a,out) && out.result==Present::Published && out.pixels==pixels);
	assert(!q.reclaim(a,out));
	b.verify(90);

	// Damage survives a canceled draw and a deferred submission. Tickets
	// are one-use even when the borrowed address stays the same.
	const auto before=b.front;
	bad=src;
	--bad.pitch;
	assert(!q.begin(bad,1,busy));
	assert(!q.begin(other.src,1,busy) && q.begin(src,1,busy));
	assert(!q.fill(a,{0,0,1,1},0) && !q.cancel(a));
	assert(q.fill(busy,{-2,-2,4,4},0xff123456));
	assert(q.cancel(busy) && !q.cancel(busy));
	assert(q.begin(src,1,busy) && q.fill(busy,{3,3,1,1},0xff896745));
	assert(q.submit(busy) && q.present(dst,1,90,109,10)==Present::Deferred);
	assert(q.present(dst,1,90,108,10)==Present::Invalid);
	assert(q.present(dst,1,270,110,10)==Present::Invalid);
	assert(q.present(other.dst,1,90,110,10)==Present::Invalid);
	assert(!q.reclaim(busy,out) && !q.close() && b.front==before);
	assert(q.cancel(busy) && !q.submit(busy));
	assert(q.begin(src,1,busy) && q.submit(busy));
	assert(q.present(dst,1,90,110,10)==Present::Published);
	assert(!q.reclaim(a,out) && q.reclaim(busy,out) && out.pixels==5);
	b.verify(90);

	assert(q.begin(src,1,a) && q.submit(a));
	assert(q.present(dst,1,90,111,10)==Present::Empty);
	assert(q.reclaim(a,out) && out.result==Present::Empty && !out.pixels);
	// A new mapping at an identical address must invalidate every pixel.
	memset(dst.pixels,0xda,bytes);
	assert(q.begin(src,2,a) && q.submit(a));
	assert(q.present(dst,1,90,120,10)==Present::Invalid);
	assert(q.present(dst,2,90,120,10)==Present::Published);
	assert(q.reclaim(a,out) && out.pixels==pixels);
	b.verify(90);
	assert(!q.begin(src,1,a) && q.begin(other.src,3,a) && q.submit(a));
	assert(q.present(other.dst,3,270,130,10)==Present::Published);
	assert(q.reclaim(a,out) && out.pixels==pixels);
	other.verify(270);
	assert(q.close() && q.close() && !q.begin(src,4,a));
	puts("PASS TL11 tickets, cancellation, deferred and empty frames, mapping generation, surface return and close");
}

using Clock=std::chrono::steady_clock;
void raceCancel()
{
	// Each round has exactly one attempt by the display owner. Cancellation
	// wins only if the reader has not claimed the queued frame. No ordering
	// between these two operations is assumed or required by the test.
	constexpr unsigned frames=128;
	const auto deadline=Clock::now()+std::chrono::seconds(60);
	Buffers b;
	DesktopQueue q;
	std::atomic<unsigned> requested{0},finished{0};
	Present result=Present::Invalid;
	std::thread display([&] {
		for (unsigned i=1;i<=frames;++i) {
			while (requested!=i) {
				assert(Clock::now()<deadline);
				std::this_thread::yield();
			}
			result=q.present(b.dst,1,90,i,1);
			finished=i;
		}
	});
	unsigned canceled=0;
	for (unsigned i=1;i<=frames;++i) {
		Ticket t;
		Receipt receipt{};
		assert(q.begin(b.src,1,t));
		assert(q.fill(t,{int32_t(i),12,1,1024},0xff603006+i) && q.submit(t));
		requested=i;
		if (i%2) std::this_thread::yield();
		const bool won=i<frames && q.cancel(t);
		while (finished!=i) {
			assert(Clock::now()<deadline);
			std::this_thread::yield();
		}
		if (won) {
			assert(result==Present::Empty && !q.reclaim(t,receipt));
			++canceled;
		} else {
			assert(result==Present::Published && q.reclaim(t,receipt));
			assert(receipt.result==Present::Published);
		}
	}
	display.join();
	assert(q.close());
	b.verify(90);
	printf("PASS TL11 cancel vs display, %u tickets, %u canceled, %u published, final image exact\n",
		frames,canceled,frames-canceled);
}

int64_t cpuNs()
{
	timespec t{};
	assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);
	return t.tv_sec*1000000000LL+t.tv_nsec;
}

void timed(unsigned rotation)
{
	// Unpaced host RAM test. Compare work against a 16.667 ms reference
	// budget without pretending to observe panel vblank or dropped frames.
	constexpr unsigned frames=48;
	const auto deadline=Clock::now()+std::chrono::seconds(60);
	Buffers b;
	DesktopQueue q;
	std::vector<int64_t> wall,cpu,stores;
	wall.reserve(frames);
	cpu.reserve(frames);
	stores.reserve(frames);
	std::thread display([&] {
		while (stores.size()<frames) {
			const auto now=Clock::now();
			assert(now<deadline);
			const auto us=std::chrono::duration_cast<std::chrono::microseconds>(
				now.time_since_epoch()).count();
			const int64_t start=cpuNs();
			const auto result=q.present(b.dst,1,rotation,us,1);
			if (result==Present::Published) stores.push_back(cpuNs()-start);
			else {
				assert(result==Present::Empty || result==Present::Deferred);
				std::this_thread::yield();
			}
		}
	});
	for (unsigned i=0;i<frames;++i) {
		const auto start=Clock::now();
		const auto drawing=cpuNs();
		Ticket t;
		Receipt receipt{};
		const bool full=i%4==0;
		const int x=(i*67)%1601,y=(i*47)%1021;
		assert(q.begin(b.src,1,t));
		if (full) assert(q.fill(t,{0,0,width,height},0xffebc002+i));
		assert(q.fill(t,{x,y,320,180},0xff152347+i));
		assert(q.copy(t,x+31,y+17,b.src,{x-1,y-7,289,163}));
		assert(q.copy(t,x,y,b.src,{x+11,y+5,245,124},137));
		cpu.push_back(cpuNs()-drawing);
		assert(q.submit(t));
		while (!q.reclaim(t,receipt)) {
			assert(Clock::now()<deadline);
			std::this_thread::yield();
		}
		wall.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(
			Clock::now()-start).count());
		assert(receipt.result==Present::Published && receipt.pixels==(full ? pixels:320*180));
		b.verify(rotation);
	}
	display.join();
	assert(q.close() && !q.counts().verifiedTiles && q.counts().cpuTiles);
	for (unsigned i=0;i<frames;++i) cpu[i]+=stores[i];
	const auto over=std::count_if(wall.begin(),wall.end(),[](int64_t ns) { return ns>16667000; });
	std::sort(wall.begin(),wall.end());
	std::sort(cpu.begin(),cpu.end());
	const auto us=[](const std::vector<int64_t>& t,unsigned p) {
		return static_cast<long long>(t[(p*t.size()+99)/100-1]/1000);
	};
	printf("PASS TL11 host RAM 2 threads rotation=%u 1920x1200 -> 1200x1920 stride=4800"
		" frames=%u exact=%u full=12 partial=36 begin_to_reclaim_us_p50=%lld p95=%lld"
		" draw_plus_present_cpu_us_p50=%lld p95=%lld over_16667us=%u (unpaced, no retrace)\n",
		rotation,frames,frames,us(wall,50),us(wall,95),us(cpu,50),us(cpu,95),unsigned(over));
}
}
int main()
{
	lifecycle();
	raceCancel();
	timed(90);
	timed(270);
}
