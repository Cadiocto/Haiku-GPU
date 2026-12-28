// SPDX-License-Identifier: MIT
// One Linux process links two real implementations in separate namespaces.
// Only large CPU moves and quarter-turn publication. No device or vblank.
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>

constexpr unsigned W=1920,H=1200;
struct Sample { uint64_t move,rotate,cpu; };

#ifdef MEASURE
#include "N150TiledRenderer.h"
Sample MEASURE(uint8_t* src,uint8_t* dst,unsigned pitch,unsigned angle,unsigned n)
{
	using namespace n150_render;
	using Clock=std::chrono::steady_clock;
	const auto cpu=[]() {
		timespec stamp{};
		assert(!clock_gettime(CLOCK_THREAD_CPUTIME_ID,&stamp));
		return uint64_t(stamp.tv_sec)*1000000000+stamp.tv_nsec;
	};
	const auto ns=[](Clock::duration d) {
		return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(d).count());
	};
	static DesktopQueue q;
	static uint64_t generation=0;
	const auto gen=++generation;
	Surface back{src,pitch*H,W,H,pitch},front{dst,4*W*H,H,W,4*H};
	const int a=n%2,b=1-a;
	const Rect target=n ? Rect{a,a,W-1,H-1}:Rect{0,0,W,H};
	DesktopQueue::Receipt out{};
	const auto prior=q.counts().cpuPixels;
	const auto begin=Clock::now();
	const auto clock=cpu();
	if (n) assert(q.tryBlt(back,front,angle,gen,{b,b,W-1,H-1},a,a,nullptr,1));
	const auto moved=Clock::now();
	assert(q.presentCompleted(back,front,angle,gen,{gen,true},&target,1,out)
		==DesktopQueue::Transfer::Published);
	const auto work=cpu()-clock;
	const auto end=Clock::now();
	assert(out.pixels==uint64_t(target.width)*target.height && !q.traffic().controls);
	assert(!q.counts().verifiedPixels && !q.traffic().cachedScrollPixels);
	assert(q.counts().cpuPixels==q.traffic().cpuScrollPixels
		&& q.counts().cpuPixels-prior==(n ? out.pixels:0));
	return {ns(moved-begin),ns(end-moved),work};
}
#else
extern "C" int __wrap_open(const char*,int,...) { assert(false); return -1; }
Sample before(uint8_t*,uint8_t*,unsigned,unsigned,unsigned);
Sample after(uint8_t*,uint8_t*,unsigned,unsigned,unsigned);

struct Buffer {
	std::vector<uint8_t> bytes;
	uint8_t* data;
	Buffer(size_t length,unsigned phase) : bytes(length+256,0xcd) {
		data=bytes.data()+128-uintptr_t(bytes.data())%64+phase;
	}
	void compare(const Buffer& other) const {
		assert(!memcmp(data-64,other.data-64,bytes.size()-128));
	}
};

static void report(const char* label,unsigned angle,unsigned pad,const std::vector<Sample>& s)
{
	std::vector<uint64_t> move,rotate,total;
	uint64_t cpu=0,wall=0;
	for (size_t i=1;i<s.size();++i) {
		const auto& t=s[i];
		move.push_back(t.move);
		rotate.push_back(t.rotate);
		total.push_back(t.move+t.rotate);
		cpu+=t.cpu;
		wall+=t.move+t.rotate;
	}
	for (auto* values:{&move,&rotate,&total}) std::sort(values->begin(),values->end());
	using U=unsigned long long;
	printf("CPU_RAM %s angle=%u pad=%u full_ns=%llu first_ns=%llu "
		"edits3_ns=%llu n=32 move50_ns=%llu rotation50_ns=%llu "
		"total50_ns=%llu total95_ns=%llu worst_ns=%llu active_cpu_pct=%.2f "
		"cpu_px=2300881 cached_px=0 BLT=LOAD=ioctl=upload_B=read_B=0\n",
		label,angle,pad,U(s[0].rotate),U(s[1].move+s[1].rotate),U(s[3].move+s[3].rotate),
		U(move[15]),U(rotate[15]),U(total[15]),U(total[30]),U(total[31]),100.0*cpu/wall);
}

static void paired(const std::vector<Sample>& a,const std::vector<Sample>& b)
{
	std::vector<int64_t> delta;
	unsigned wins=0;
	for (size_t i=1;i<a.size();++i) {
		const int64_t old=a[i].move+a[i].rotate;
		const int64_t current=b[i].move+b[i].rotate;
		assert(old>0 && current>0);
		wins+=current<old;
		delta.push_back((current-old)*10000/old);
	}
	std::sort(delta.begin(),delta.end());
	printf("PAIRED unseen=32 faster=%u median_delta_pct=%.2f\n",wins,delta[15]/100.0);
}

int main()
{
	const bool unseen=std::getenv("DOPT_FIRST")!=nullptr;
	for (unsigned pad:{0u,11u}) for (unsigned angle:{90u,270u}) {
		const unsigned pitch=4*W+pad,phase=pad ? 3:0;
		const size_t length=pitch*H;
		Buffer logical(length,phase),panel(4*W*H,phase),source(length,phase);
		Buffer oldBack(length,phase),newBack(length,phase),oldFront(4*W*H,phase),newFront(4*W*H,phase);
		for (unsigned y=0;y<H;++y) for (unsigned x=0;x<W;++x) {
			const auto v=0xff000000u|(y*W+x);
			memcpy(logical.data+y*pitch+4*x,&v,4);
		}
		memcpy(oldBack.data,logical.data,length);
		memcpy(newBack.data,logical.data,length);
		std::vector<Sample> old,newer;
		for (unsigned n=0;n<=32;++n) {
			// Start each measured shift from distinct values, with no
			// previous display or queue feedback. Balance initialization
			// order independently of call order and direction.
			if (n && unseen) {
				for (unsigned y=0;y<H;++y) for (unsigned x=0;x<W;++x) {
					const auto v=0x80000000u|(n<<22)|(y*W+x);
					memcpy(logical.data+y*pitch+4*x,&v,4);
				}
				auto reset=[&](Buffer& b) { memcpy(b.data,logical.data,length); };
				if (n&4) { reset(oldBack); reset(newBack); }
				else { reset(newBack); reset(oldBack); }
			}
			// In the unseen series flip the high byte on the third move.
			// Changing a low coordinate bit could duplicate a source pixel.
			if (n==3) for (auto off:{0u,37*pitch+133*4,(H-2)*pitch+(W-2)*4})
				for (auto* p:{logical.data,oldBack.data,newBack.data}) p[off+(unseen ? 3:0)]^=0x40;
			// Alternate the order independently of scroll direction.
			auto first=[&] { old.push_back(before(oldBack.data,oldFront.data,pitch,angle,n)); };
			auto second=[&] { newer.push_back(after(newBack.data,newFront.data,pitch,angle,n)); };
			if (n%4<2) { first(); second(); } else { second(); first(); }
			memcpy(source.data,logical.data,length);
			const unsigned a=n%2,b=n ? 1-a:0;
			for (unsigned y=0;y<H-unsigned(n!=0);++y) for (unsigned x=0;x<W-unsigned(n!=0);++x) {
				const auto dst=logical.data+(y+a)*pitch+4*(x+a);
				memcpy(dst,source.data+(y+b)*pitch+4*(x+b),4);
				const auto index=angle==90 ? (x+a)*H+H-1-y-a:(W-1-x-a)*H+y+a;
				memcpy(panel.data+4*index,dst,4);
			}
			logical.compare(oldBack);
			logical.compare(newBack);
			panel.compare(oldFront);
			panel.compare(newFront);
		}
		report("before",angle,pad,old);
		report("after",angle,pad,newer);
		if (unseen) paired(old,newer);
	}
	puts("PASS both implementations, all bytes including pitch, holes and 64 byte guards");
}
#endif
