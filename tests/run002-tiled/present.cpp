// SPDX-License-Identifier: MIT
#include "N150TiledRenderer.h"
#include <algorithm>
#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <sys/mman.h>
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
using Transfer=DesktopQueue::Transfer;
void completed()
{
	Buffers b;
	DesktopQueue q;
	Receipt out{Present::Invalid,721};
	const Rect first{0,0,width,height};
	const Rect damage[]={{5,8,121,13},{64,8,121,13},{5,21,10,7},{175,21,10,7}};
	// An uncertain producer must never trigger even a stock CPU read.
	auto* locked=mmap(nullptr,bytes,PROT_NONE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
	assert(locked!=MAP_FAILED);
	Surface held{static_cast<uint8_t*>(locked),bytes,width,height,width*4};
	const auto original=b.front;
	assert(q.presentCompleted(held,b.dst,90,1,{1,false},&first,1,out)==Transfer::Held);
	assert(q.presentCompleted(held,b.dst,90,2,{1,true},&first,1,out)==Transfer::Held);
	assert(q.presentCompleted(held,b.dst,90,1,{1,true},&first,1,out)==Transfer::Held);
	assert(q.presentCompleted(held,b.dst,180,2,{2,false},&first,1,out)==Transfer::Held);
	assert(!q.canReadCompleted(held,b.dst,90,2,{2,false}));
	assert(q.presentCompleted(held,b.dst,90,2,{2,false},nullptr,0,out)==Transfer::Held);
	assert(!munmap(locked,bytes));
	auto bad=b.dst;
	bad.pixels=b.src.pixels;
	assert(q.presentCompleted(b.src,bad,90,2,{2,true},&first,1,out)==Transfer::Held);
	assert(q.presentCompleted(b.src,b.dst,180,2,{2,true},&first,1,out)==Transfer::Fallback);
	const Rect invalid[]={{2,2,2,2},{1919,1199,2,1}};
	assert(q.presentCompleted(b.src,b.dst,90,2,{2,true},invalid,2,out)==Transfer::Held);
	assert(q.presentCompleted(b.src,b.dst,180,2,{2,true},invalid,2,out)==Transfer::Held);
	assert(b.front==original && out.pixels==721);
	for (unsigned rotation:{90,270}) {
		const uint64_t gen=rotation==90 ? 2:3;
		auto expected=original;
		b.front=original;
		b.dst.pixels=b.front.data()+7;
		// First update in a new binding has a software cursor hole.
		// It is unsafe to expand this to the full screen.
		assert(q.presentCompleted(b.src,b.dst,rotation,gen,{gen,true},damage,4,out)
			==Transfer::Published);
		assert(out.pixels==180*13+2*10*7);
		for (unsigned y=8;y<28;++y) for (unsigned x=5;x<185;++x) {
			if (y>=21 && x>=15 && x<175) continue;
			const auto dx=rotation==90 ? height-1-y:y,dy=rotation==90 ? x:width-1-x;
			memcpy(expected.data()+7+stride*dy+dx*4,b.src.pixels+pitch*y+x*4,4);
		}
		assert(b.front==expected);
		assert(q.presentCompleted(b.src,b.dst,360-rotation,gen,{gen,true},&first,1,out)
			==Transfer::Held);
		assert(b.front==expected);
	}
	// The first store overwrites both descriptors. The second piece must
	// use its checked coordinates, never the overwritten bytes.
	struct Pair { Rect part[2]; };
	b.dst.pixels=b.front.data();
	auto* list=new(b.dst.pixels) Pair{{{0,1192,1,8},{1,1199,1,1}}};
	assert(q.presentCompleted(b.src,b.dst,90,4,{4,true},list->part,2,out)==Transfer::Published);
	assert(out.pixels==9 && out.generation==4 && !out.ticket.owner);
	assert(!memcmp(b.dst.pixels+stride,b.src.pixels+1199*pitch+4,4));
	Ticket t;
	assert(!q.begin(b.src,5,t) && !q.open() && q.close());
	assert(q.presentCompleted(b.src,b.dst,90,4,{4,true},&first,1,out)==Transfer::Held);
	puts("PASS TL12 external CPU completion, PROT_NONE unknown/stale, alias, atomic rejection,"
		" cursor hole + overlapping damage and 90/270 generation changes");
}

// Reference the pinned HWInterface::_CopyToFrontRotated traversal for a
// full-screen frame. Use memcpy for the potentially unaligned host fixture.
void stock(Surface src,Surface dst,unsigned rotation)
{
	uint32_t tile[16][256];
	for (unsigned top=0;top<width;top+=16) for (unsigned left=0;left<height;left+=256) {
		const unsigned count=std::min(256u,height-left);
		for (unsigned i=0;i<16;++i) {
			const auto x=rotation==90 ? top+i:width-1-top-i;
			const auto y=rotation==90 ? height-1-left:left;
			const auto* line=src.pixels+y*src.pitch+x*4;
			const auto step=rotation==90 ? -ptrdiff_t(src.pitch):ptrdiff_t(src.pitch);
			for (unsigned j=0;j<count;++j) memcpy(&tile[i][j],line+j*step,4);
		}
		for (unsigned i=0;i<16;++i)
			memcpy(dst.pixels+(top+i)*stride+left*4,tile[i],count*4);
	}
}

void transferTiming(unsigned rotation)
{
	Buffers b;
	Bytes expected=b.front;
	b.dst.pixels=b.front.data();
	auto baseline=b.dst;
	baseline.pixels=expected.data();
	// Match the packed logical pitch of MallocBuffer and aligned pixels.
	b.src.pitch=width*4;
	b.src.pixels=b.logical.data();
	for (size_t i=0;i<bytes;++i) b.src.pixels[i]=uint8_t(i*17+(i>>13)+(i>>7));
	DesktopQueue q;
	Receipt out{};
	const Rect all{0,0,width,height};
	constexpr unsigned frames=32;
	std::vector<int64_t> oldTimes,newTimes;
	const auto sample=[](auto fn) {
		const auto start=Clock::now();
		fn();
		return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
	};
	for (unsigned i=0;i<frames;++i) {
		b.src.pixels[(i*79337)%bytes]^=0x75;
		const auto before=[&] { stock(b.src,baseline,rotation); };
		if (i%2) oldTimes.push_back(sample(before));
		newTimes.push_back(sample([&] {
			assert(q.presentCompleted(b.src,b.dst,rotation,1,{1,true},&all,1,out)
				==Transfer::Published);
		}));
		if (!(i%2)) oldTimes.push_back(sample(before));
		assert(out.pixels==pixels && expected==b.front);
	}
	assert(q.close());
	std::sort(oldTimes.begin(),oldTimes.end());
	std::sort(newTimes.begin(),newTimes.end());
	printf("PASS TL12 host RAM rotation=%u full frames=%u exact=%u"
		" stock_loop_us_p50=%lld p95=%lld completed_us_p50=%lld p95=%lld (no retrace)\n",
		rotation,frames,frames,(long long)oldTimes[15]/1000,(long long)oldTimes[30]/1000,
		(long long)newTimes[15]/1000,(long long)newTimes[30]/1000);
}

// Move, scroll and resize one window under a moving cursor. The reference
// adapter still uses the general union by repeating a rectangle. Verify
// against an independently updated expected front after each presentation.
void windowTiming(unsigned rotation)
{
	Buffers b;
	b.dst.pixels=b.front.data();
	b.src.pitch=width*4;
	b.src.pixels=b.logical.data();
	auto expected=b.front,oldFront=b.front;
	auto baseline=b.dst;
	baseline.pixels=oldFront.data();
	DesktopQueue oldQueue,newQueue;
	TiledRenderer drawing;
	constexpr unsigned frames=48;
	std::vector<int64_t> oldTimes,newTimes;
	const auto sample=[](auto fn) {
		const auto start=Clock::now();
		fn();
		return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
	};
	for (unsigned i=0;i<frames;++i) {
		const unsigned w=590+i*11%333,h=332+i*17%310;
		const unsigned x=13*i%997,y=27*i%552;
		const unsigned u=65+i*53%(w-120),v=74+i*23%(h-128);
		constexpr unsigned cw=19,ch=23;
		const auto region=[](unsigned a,unsigned b,unsigned c,unsigned d) {
			return Rect{int(a),int(b),c,d};
		};
		Rect pieces[]={region(x,y,w,v),region(x,y+v,u,ch),
			region(x+u+cw,y+v,w-u-cw,ch),region(x,y+v+ch,w,h-v-ch),region(x,y,w,v)};
		assert(drawing.fill(b.src,region(x,y,w,h),0xff632401+i));
		assert(drawing.fill(b.src,region(x+13,y+9,w/2,h/2),0xffee8f52+i));
		assert(drawing.copy(b.src,x+11,y+7,b.src,region(x,y,w-11,h-7)));
		const auto transfer=[&](DesktopQueue& q,Surface front,size_t count,
				std::vector<int64_t>& times) {
			Receipt receipt{};
			times.push_back(sample([&]{
				assert(q.presentCompleted(b.src,front,rotation,1,{1,true},pieces,count,receipt)
					==Transfer::Published);
			}));
			assert(receipt.result==Present::Published && receipt.pixels==w*h-cw*ch);
		};
		if (i%2) transfer(oldQueue,baseline,5,oldTimes);
		transfer(newQueue,b.dst,4,newTimes);
		if (!(i%2)) transfer(oldQueue,baseline,5,oldTimes);
		for (unsigned j=y;j<y+h;++j) for (unsigned k=x;k<x+w;++k) {
			if (k>=x+u && k<x+u+cw && j>=y+v && j<y+v+ch) continue;
			const auto dst=rotation==90 ? k*height+height-1-j : (width-1-k)*height+j;
			memcpy(expected.data()+dst*4,b.src.pixels+(j*width+k)*4,4);
		}
		assert(b.front==expected && oldFront==expected);
	}
	assert(!drawing.counts().verifiedTiles && drawing.close() && newQueue.close() && oldQueue.close());
	std::sort(oldTimes.begin(),oldTimes.end());
	std::sort(newTimes.begin(),newTimes.end());
	const auto over=std::count_if(newTimes.begin(),newTimes.end(),[](int64_t n){return n>16667000;});
	printf("PASS TL12 moving window CPU rotation=%u frames=%u exact=%u pitch=4800"
		" union_us_p50=%lld p95=%lld disjoint_us_p50=%lld p95=%lld over_16667us=%u"
		" (host RAM, presentation copy only)\n",rotation,frames,frames,
		(long long)oldTimes[23]/1000,(long long)oldTimes[45]/1000,
		(long long)newTimes[23]/1000,(long long)newTimes[45]/1000,unsigned(over));
}

void scrollTiming()
{
	// Compare overlapping scrolls against the prior snapshot + 64x32 tile
	// fallback. Use an odd pitch and compare the entire backing including
	// all padding. The timed operation includes snapshot allocation.
	constexpr unsigned frames=32,w=width-13,h=height-7;
	Buffers b;
	for (size_t i=0;i<b.logical.size();++i) b.logical[i]=uint8_t(i*17+(i>>13)+(i>>7));
	auto expected=b.logical;
	std::vector<int64_t> oldTimes,newTimes;
	TiledRenderer renderer;
	for (unsigned i=0;i<frames;++i) {
		const unsigned x=(i&1) ? 13:0,y=(i&2) ? 7:0;
		const auto baseline=[&] {
			const auto start=Clock::now();
			auto* tmp=static_cast<uint8_t*>(malloc(w*h*4));
			assert(tmp);
			for (unsigned row=0;row<h;++row)
				memcpy(tmp+row*w*4,expected.data()+3+(row+7-y)*pitch+(13-x)*4,w*4);
			for (unsigned top=0;top<h;top+=32) for (unsigned left=0;left<w;left+=64)
				for (unsigned row=top;row<std::min(h,top+32);++row)
					memcpy(expected.data()+3+(row+y)*pitch+(left+x)*4,
						tmp+(row*w+left)*4,std::min(w-left,64u)*4);
			free(tmp);
			oldTimes.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(
				Clock::now()-start).count());
		};
		if (i%2) baseline();
		const auto start=Clock::now();
		assert(renderer.copy(b.src,x,y,b.src,{int(13-x),int(7-y),w,h}));
		newTimes.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(
			Clock::now()-start).count());
		if (!(i%2)) baseline();
		assert(expected==b.logical);
	}
	assert(renderer.counts().cpuPixels==uint64_t(w)*h*frames && !renderer.counts().verifiedTiles);
	assert(renderer.counts().cpuTiles==uint64_t((w+63)/64)*((h+31)/32)*frames);
	std::sort(oldTimes.begin(),oldTimes.end());
	std::sort(newTimes.begin(),newTimes.end());
	printf("PASS TL12 CPU scroll host RAM frames=%u exact=%u snapshot_bytes=%u -> 0"
		" tiled_snapshot_us_p50=%lld p95=%lld directional_us_p50=%lld p95=%lld\n",
		frames,frames,w*h*4,(long long)oldTimes[15]/1000,(long long)oldTimes[30]/1000,
		(long long)newTimes[15]/1000,(long long)newTimes[30]/1000);
}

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
	completed();
	scrollTiming();
	transferTiming(90);
	transferTiming(270);
	windowTiming(90);
	windowTiming(270);
	lifecycle();
	raceCancel();
	timed(90);
	timed(270);
}
