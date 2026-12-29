// SPDX-License-Identifier: MIT
// Real RenkuOS BRegion and staged compositor methods. The device, transport
// and panel are a synchronous Linux RAM model. The clocks exclude the oracle.
#include "model.h"
#include <time.h>
#include "regions.cpp"
#undef system_time

namespace {
using namespace n150_render;
constexpr int W=1920,H=1200,X=347,Y=178,Width=960,Height=540,Stride=985;
constexpr unsigned Pixels=Width*Height;

int64_t cpu()
{
	timespec t{};
	assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);
	return int64_t(t.tv_sec)*1000000000+t.tv_nsec;
}

void run(unsigned angle,bool reuse,bool trimmed,bool mixed,bool dense,unsigned pairs)
{
	model={};
	AccelerantHWInterface hw;
	hw.fRotation=angle;
	Desktop desktop{&hw};
	Compositor compositor{&desktop,&hw.back};
	auto stock=hw.back;
	auto panel=hw.front.data;
	auto logical=desktop_view(&hw.back),screen=desktop_view(&hw.front);
	const auto& traffic=hw.fFrameClient.traffic();
	std::vector<uint8> columns;
	for (unsigned count=1;count<=16;++count) {
		// One untouched column between spans prevents BRegion from merging
		// them. The work per frame is independent of the number of spans.
		Window win{{X,Y,Width+int(count)-1,Height,Stride,0xff121100}};
		BRegion active;
		std::vector<Rect> dirty;
		for (unsigned i=0;i<count;++i) {
			const auto x=X+int(i*Width/count+i);
			const auto w=int((i+1)*Width/count-i*Width/count);
			active.Include(clipping_rect{x,Y,x+w-1,Y+Height-1});
			dirty.push_back({x,Y,unsigned(w),Height});
		}
		assert(active.CountRects()==int(count));
		Compositor::Layer layer(&win);
		compositor.fBandLayerCount=1;
		compositor.fLayers[0]=&layer;
		for (unsigned frame=0;frame<=pairs*2;++frame) {
			// The driver schedules the matching frame in the other process
			// before advancing. Include warm-up in the first request.
			if (frame!=1) assert(getchar()=='X');
			// Two edits then two repeats. Each kind of edit occurs both
			// after another submission and after an unchanged frame.
			const bool repeat=frame && (frame-1)%4>=2;
			const unsigned profile=dense ? 3:frame ? (frame-1)/4%4:0;
			constexpr unsigned heights[]={1,32,375,Height};
			const unsigned changed=mixed ? heights[profile]:1;
			if (frame && !repeat) {
				if (mixed) {
					// One interior edit, a 32-row stripe, two distant edits
					// spanning 375 rows, or every visible source pixel.
					const auto flip=[&](int row) {
						win.buffer.pixels[row*Stride+(frame%4==1 ? 3:win.buffer.w-4)]^=0x100u;
					};
					if (profile==0) flip(271);
					else if (profile==2) { flip(73); flip(447); }
					else {
						const int start=profile==1 ? 229:0;
						for (int y=start;y<start+int(changed);++y)
							for (int x=0;x<win.buffer.w;++x)
								win.buffer.pixels[y*Stride+x]^=0x010101u;
					}
				} else {
					// Alternate the first and last visible bytes.
					const bool last=frame%8==1 || frame%8==6;
					win.buffer.pixels[last ? (Height-1)*Stride+win.buffer.w-1:0]^=last ? 0x80000000u:1u;
				}
			}
			BRegion bg;
			layer.region=layer.opaque=active;
			layer.splitOpaque=false;
			compositor.fBandBackground=&bg;
			Compositor::Layer copy=layer;
			Compositor reference{&desktop,&stock};
			reference.fBandLayerCount=1;
			reference.fLayers[0]=&copy;
			reference.fBandBackground=&bg;
			reference._DrawBand(active.Frame(),columns);
			const auto before=traffic;
			const auto service=model;
			const auto begin=Timer::now();
			const auto start=cpu();
			{
				BAutolock owner(hw.fFloatingOverlaysLock);
				assert(owner.IsLocked() && compositor._TryDesktopLayers(bg));
			}
			const auto drawCpu=cpu()-start;
			const auto draw=elapsed(begin);
			const bool kept=repeat && reuse;
			const unsigned issued=!kept;
			assert(hw.back.data==stock.data && hw.front.data==panel);
			assert(traffic.keptFrames==before.keptFrames+kept && traffic.keptPixels==before.keptPixels+kept*Pixels);
			assert(traffic.verified==before.verified+issued && traffic.verified==model.sequence);
			assert(traffic.issued==traffic.verified && !traffic.splitFrames && !traffic.failed);
			// The warm-up establishes a matching, clean band.
			const unsigned bytes=issued*(trimmed && frame ? Width*changed:Pixels)*4;
			assert(traffic.committed==before.committed+bytes && traffic.layerInput==before.layerInput+bytes);
			assert(traffic.layerPixels==before.layerPixels+bytes/4);
			assert(model.upload==service.upload+bytes && model.download==service.download+bytes);
			assert(model.blits==service.blits+issued*count && traffic.controls==traffic.verified+1);
			DesktopQueue::Receipt receipt{};
			const auto presented=Timer::now();
			const auto presentStart=cpu();
			assert(hw.fDesktopQueue.presentCompleted(logical,screen,angle,1,{1,true},
				dirty.data(),dirty.size(),receipt)==DesktopQueue::Transfer::Published);
			const auto rotateCpu=cpu()-presentStart;
			const auto rotate=elapsed(presented);
			// Independent rotation oracle, also guarding the untouched gaps.
			for (auto r:dirty) for (int y=Y;y<Y+Height;++y)
				for (int x=r.x;x<r.x+int(r.width);++x) {
					const auto expected=win.buffer.pixels[(y-Y)*Stride+x-X];
					assert(stock.data[y*W+x]==expected);
					panel[angle==90?x*H+H-1-y:(W-1-x)*H+y]=expected;
				}
			assert(receipt.pixels==Pixels && hw.front.data==panel);
			if (!frame) continue; // untimed warm-up for each geometry
			printf("%u %u %u %u %u %u %u %u %u %u %lld %lld %lld %lld %lld %lld\n",
				angle,count,frame,unsigned(traffic.keptFrames-before.keptFrames),
				unsigned(traffic.controls-before.controls),model.blits-service.blits,
				model.transfers-service.transfers,unsigned(model.upload-service.upload),
				unsigned(model.download-service.download),unsigned(receipt.pixels),
				(long long)draw,(long long)drawCpu,(long long)(model.ioctlNs-service.ioctlNs),(long long)rotate,
				(long long)(model.ioctlCpuNs-service.ioctlCpuNs),(long long)rotateCpu);
			assert(fflush(stdout)==0);
		}
	}
}
}

int main(int argc,char** argv)
{
	assert(argc==4);
	const bool dense=!strcmp(argv[3],"dense");
	const bool mixed=dense || !strcmp(argv[3],"mixed");
	assert(mixed || !strcmp(argv[3],"edges"));
	const bool trimmed=!strcmp(argv[1],"new");
	const bool reuse=trimmed || !strcmp(argv[1],"band");
	assert(reuse || !strcmp(argv[1],"old"));
	const unsigned pairs=atoi(argv[2]);
	assert(pairs>=2 && pairs<=64 && !(pairs%2));
	for (unsigned angle:{90u,270u}) {
		run(angle,reuse,trimmed,mixed,dense,pairs);
		assert(!model.open && model.opens==1 && model.closes==1);
	}
}
