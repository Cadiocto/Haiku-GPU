// SPDX-License-Identifier: MIT
// Two concurrent CPU producers, a serialized compositor and an isolated
// screen in RAM. The reference uses the original unaccelerated CPU bands.
#include "model.h"
#include <time.h>
#ifdef PAIR_CLOCK
#include <sched.h>
#endif
#include <barrier>
#include <thread>
#include "media/Run002YuvDisplay.h"
#include "regions.cpp"
#undef system_time

struct DrawingEngine {
	void _CopyRect(uint8*,uint32,uint32,uint32,int32,int32) const;
};
#include "scroll.inc"

#ifdef ADMISSION_PROBE
bool lostCompletion=false;
#endif
namespace {
constexpr int W=1920,H=1200;
using namespace n150_render;
#ifdef OLD_CLIENT
constexpr bool reuse=false;
#else
constexpr bool reuse=true;
#endif

void scroll(WindowBuffer& w,unsigned n)
{
	// Use a pitched, overlapping source and reverse each axis.
	const int dx[]={7,-7,0,0},dy[]={0,0,5,-5};
	const int x=dx[n%4],y=dy[n%4];
	auto* origin=w.pixels.data()+std::max(-y,0)*w.pitch+std::max(-x,0);
	DrawingEngine()._CopyRect(reinterpret_cast<uint8_t*>(origin),
		w.w-abs(x),w.h-abs(y),4*w.pitch,x,y);
	for (int j=0;j<w.h;++j) {
		uint32* row=w.pixels.data()+j*w.pitch;
		const uint32 color=0xff405060+97*n+j;
		if (x) std::fill_n(row+(x>0 ? 0:w.w+x),abs(x),color);
		else if (j-y<0 || j-y>=w.h) std::fill_n(row,w.w,color);
	}
}

void video(WindowBuffer& w,unsigned n,std::vector<uint8>& raw)
{
	using namespace n150_media;
	const bool ten=n%2;
	const unsigned width=w.w,height=w.h;
	const unsigned pitch=(width+64)*(ten ? 2:1);
	const LinearSurface layout{pitch*height*3/2,0,pitch*height,width,height,pitch,pitch,ten};
	assert(validLinearSurface(layout) && raw.size()>=layout.bytes);
	for (unsigned y=0;y<height*3/2;++y) {
		auto* row=raw.data()+y*pitch;
		for (unsigned x=0;x<width;++x) {
			const auto code=y<height ? 16+(x+y+13*n)%220:64+(3*x+y+7*n)%128;
			if (ten) {
				row[2*x]=uint8_t(((x+n)&3)<<6);
				row[2*x+1]=uint8_t(code);
			} else row[x]=uint8_t(code);
		}
	}
	detail::writeBgra<VideoRotation::None>(raw.data(),layout,SdrMatrix::Limited709,
		reinterpret_cast<uint8_t*>(w.pixels.data()),4*w.pitch);
}

#include "guard.inc"
#ifdef ADMISSION_PROBE
#include "admission.inc"
#endif

#ifdef PAIR_CLOCK
// Assign the same three roles to the same CPUs in both versions. Restore
// the caller mask before each scene so newly created threads inherit it.
struct WorkerCPUs {
	cpu_set_t allowed{};
	int slots[3]{};
	WorkerCPUs() {
		assert(sched_getaffinity(0,sizeof(allowed),&allowed)==0);
		unsigned n=0;
		for (int cpu=0;cpu<CPU_SETSIZE && n<3;++cpu)
			if (CPU_ISSET(cpu,&allowed)) slots[n++]=cpu;
		assert(n==3);
	}
	void pin(unsigned i) const {
		cpu_set_t one{};
		CPU_SET(slots[i],&one);
		assert(sched_setaffinity(0,sizeof(one),&one)==0);
	}
	~WorkerCPUs() { assert(sched_setaffinity(0,sizeof(allowed),&allowed)==0); }
};
#endif

void scene(unsigned angle,unsigned frames,bool lose)
{
	model={};
	AccelerantHWInterface hw;
	hw.fRotation=angle;
	Desktop desktop{&hw};
	auto expected=hw.back;
	auto panel=hw.front.data;
	auto logical=desktop_view(&hw.back),output=desktop_view(&hw.front);
	Window moving{{16,40,960,640,985,0xff121100}};
	Window movie{{906,237,960,540,1008,0xff540100}};
	Compositor::Layer near(&moving),far(&movie);
	Compositor comp{&desktop,&hw.back};
	comp.fBandLayerCount=2;
	comp.fLayers[0]=&near;
	comp.fLayers[1]=&far;
	auto& t=hw.fFrameClient.traffic();
	std::barrier signal(3);
	int64_t videoNs=0,scrollNs=0;
	const auto repeat=[](unsigned n) { return n%16==1; };
#ifdef PAIR_CLOCK
	WorkerCPUs cpus;
#endif
	auto player=std::thread([&]{
#ifdef PAIR_CLOCK
		cpus.pin(1);
#endif
		std::vector<uint8_t> raw(1024*540*3);
		for (unsigned i=0;i<frames;++i) {
			signal.arrive_and_wait();
			const auto stamp=Timer::now();
			if (!(i%2)) video(movie.buffer,i/2,raw);
			videoNs=elapsed(stamp);
			signal.arrive_and_wait();
		}
	});
	auto editor=std::thread([&]{
#ifdef PAIR_CLOCK
		cpus.pin(2);
#endif
		for (unsigned i=0;i<frames;++i) {
			signal.arrive_and_wait();
			const auto stamp=Timer::now();
			if (i && !repeat(i)) scroll(moving.buffer,i);
			scrollNs=elapsed(stamp);
			signal.arrive_and_wait();
		}
	});
#ifdef PAIR_CLOCK
	cpus.pin(0);
#endif
#ifdef ADMISSION_PROBE
	bool previousLate=false;
#endif
	BRegion previous;
	std::vector<uint8> columns;
	for (unsigned i=0;i<frames;++i) {
#ifdef PAIR_CLOCK
		// Both producers are still parked at the barrier until this
		// version has been selected for the next paired frame.
		assert(getchar()=='X');
#endif
		const auto& win=moving.buffer;
		const BRect old=win.Frame();
		const int step=int(i%32);
		const int offset=step<=16 ? step:32-step;
		if (!repeat(i)) {
			moving.buffer.left=16+offset*5;
			moving.buffer.top=40+offset*14;
		}
		signal.arrive_and_wait();
		BRegion damage;
		if (!i) damage.Set(BRect(0,0,W-1,H-1));
		else if (repeat(i)) damage=previous;
		else {
			damage.Set(old);
			damage.Include(win.Frame());
			if (!(i%2)) damage.Include(movie.buffer.Frame());
		}
		previous=damage;
		near.splitOpaque=far.splitOpaque=false;
		near.opaque.Set(win.Frame());
		// Irregular occlusion exposes the video and the background.
		for (int j=0;j<18;++j) {
			const int x=win.left+835+j%4*10,y=win.top+6+j*35;
			near.opaque.Exclude(clipping_rect{x,y,x+94,y+9});
		}
		near.opaque.IntersectWith(&damage);
		near.region=near.opaque;
		far.opaque.Set(movie.buffer.Frame());
		far.opaque.IntersectWith(&damage);
		far.opaque.Exclude(&near.opaque);
		far.region=far.opaque;
		BRegion bg(damage);
		bg.Exclude(&near.opaque);
		bg.Exclude(&far.opaque);
		comp.fBandBackground=&bg;
		std::vector<Rect> dirty;
		for (int j=0;j<damage.CountRects();++j) {
			const auto r=damage.RectAtInt(j);
			dirty.push_back({r.left,r.top,unsigned(r.right-r.left+1),unsigned(r.bottom-r.top+1)});
		}
		const auto wait=Timer::now();
		signal.arrive_and_wait();
		const auto waitNs=elapsed(wait);
		// No producer writes after the second barrier until the next frame.
		const auto before=t;
		const auto service=model;
		Compositor::Layer a=near,b=far;
		Compositor reference{&desktop,&expected};
		reference.fBandLayerCount=2;
		reference.fLayers[0]=&a;
		reference.fLayers[1]=&b;
		const BRegion original(bg);
		reference.fBandBackground=&original;
		auto stock=[&] {
			const auto start=Timer::now();
			reference._DrawBand(damage.Frame(),columns);
			return elapsed(start);
		};
		// Alternate the ordering to limit the bias from a warm reference.
		int64_t stockNs=i%2 ? 0:stock();
#ifdef ADMISSION_PROBE
		assert(!lose);
		blocker=controlled ? (i%16==3 || i%16==10 ? 1 : i%16==6 || i%16==13 ? 2:0) : 0;
		delayWall=delayCpu=0;
		const auto sched0=schedSample();
#endif
		model.drop=lose && i==frames/2;
		struct timespec t0{},t1{};
		const auto submit=Timer::now();
		assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t0)==0);
		{
			BAutolock owner(hw.fFloatingOverlaysLock);
			assert(owner.IsLocked());
			if (!comp._TryDesktopLayers(bg)) comp._DrawBand(damage.Frame(),columns);
		}
		assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t1)==0);
		const auto drawNs=elapsed(submit);
#ifdef ADMISSION_PROBE
		const auto sched1=schedSample();
		assert(sched1.wait>=sched0.wait && sched1.slices>=sched0.slices);
#endif
		const int64_t cpuNs=(t1.tv_sec-t0.tv_sec)*1000000000LL+t1.tv_nsec-t0.tv_nsec;
		if (i%2) stockNs=stock();
		assert(hw.back.data==expected.data && hw.front.data==panel);
		const bool fallback=lose && i>=frames/2;
#ifdef ADMISSION_PROBE
		const bool late=t.rejected!=before.rejected;
		const bool keep=reuse && repeat(i) && !previousLate;
		previousLate=late;
		if (late) {
			assert(!keep && !t.invalid && !t.unavailable && !t.failed && i>0);
			assert(drawNs>=TEST_LIMIT_US*1000 && t.attempted==before.attempted+1);
			assert(t.issued==before.issued && t.controls==before.controls && t.completed==before.completed);
			assert(t.submitted==before.submitted && model.sequence==service.sequence);
			assert(t.committed==before.committed && !near.splitOpaque && !far.splitOpaque);
		}
#else
		const bool late=false;
		const bool keep=reuse && repeat(i);
#endif
		const auto kept=t.keptPixels-before.keptPixels;
		assert((t.keptFrames==before.keptFrames+1)==keep && bool(kept)==keep);
		assert((t.verified==before.verified+1)==(!fallback && !keep && !late));
		assert(t.splitFrames==t.verified && t.verified==t.layerFrames);
		assert(t.issued==model.sequence && model.opens==1 && model.closes==unsigned(fallback));
		assert(t.failed==unsigned(fallback) && t.attempted+t.keptFrames==i+1);
		if (!fallback) assert(int64_t(t.uploaded)==model.upload && int64_t(t.downloaded)==model.download);
		if (fallback && !model.drop) assert(model.sequence==service.sequence);
		DesktopQueue::Receipt receipt{};
		const auto rotate=Timer::now();
		assert(hw.fDesktopQueue.presentCompleted(logical,output,angle,1,{1,true},dirty.data(),
			dirty.size(),receipt)==DesktopQueue::Transfer::Published);
		const auto rotateNs=elapsed(rotate);
		uint64_t changed=0,painted=0;
		for (auto r:dirty) for (int y=r.y;y<r.y+int(r.height);++y) {
			for (int x=r.x;x<r.x+int(r.width);++x) {
				const auto pixel=expected.data[y*W+x];
				auto& prior=panel[angle==90?x*H+H-1-y:(W-1-x)*H+y];
				changed+=prior!=pixel;
				prior=pixel;
				++painted;
			}
		}
		assert(hw.front.data==panel && receipt.pixels==painted && (!repeat(i) || !changed));
		const auto accelerated=t.layerPixels-before.layerPixels;
		assert(keep || fallback || late || accelerated+t.splitPixels-before.splitPixels==painted);
#ifdef ADMISSION_PROBE
		printf("%u %u %lld %lld %llu %llu ",blocker,unsigned(late),(long long)delayWall,
			(long long)delayCpu,sched1.wait-sched0.wait,sched1.slices-sched0.slices);
#endif
#ifdef PAIR_CLOCK
		printf("%lld ",(long long)(model.ioctlCpuNs-service.ioctlCpuNs));
#endif
		printf("%u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %lld %lld %lld %lld %lld %lld %lld %lld\n",
			angle,unsigned(lose),i,unsigned(repeat(i)),unsigned(fallback),unsigned(changed),
			unsigned(painted),unsigned(accelerated),unsigned(t.splitRects-before.splitRects),
			unsigned(model.upload-service.upload),unsigned(model.download-service.download),
			model.transfers-service.transfers,model.blits-service.blits,
			unsigned(t.controls-before.controls),unsigned(t.committed-before.committed),
			unsigned(kept),unsigned(t.guardBytes-before.guardBytes),unsigned(t.clearedBytes-before.clearedBytes),
			(long long)videoNs,(long long)scrollNs,(long long)waitNs,(long long)stockNs,
			(long long)drawNs,(long long)(model.ioctlNs-service.ioctlNs),(long long)rotateNs,(long long)cpuNs);
#ifdef PAIR_CLOCK
		fflush(stdout);
#endif
	}
	editor.join();
	player.join();
}
}
int main(int argc,char** argv)
{
#ifdef ADMISSION_PROBE
	if (argc==2 && !strcmp(argv[1],"fault")) {
		auditAdmission();
		return 0;
	}
	assert(argc==3);
	controlled=atoi(argv[2])!=0;
#else
	assert(argc==2);
	auditGuards();
	auditClips();
#endif
	const auto frames=unsigned(atoi(argv[1]));
	assert(frames>=16 && frames<=4096 && frames%16==0);
	for (unsigned angle:{90u,270u}) {
		scene(angle,frames,false);
		assert(!model.open && model.opens==1 && model.closes==1);
#ifndef ADMISSION_PROBE
		scene(angle,16,true);
		assert(!model.open && model.opens==1 && model.closes==1);
#endif
	}
}
