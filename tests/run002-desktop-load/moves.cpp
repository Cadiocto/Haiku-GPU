// SPDX-License-Identifier: MIT
#include "model.h"
#include <stack>
#include <cassert>
#include <time.h>
#include <cstdlib>

static int64_t now()
{
	return std::chrono::duration_cast<std::chrono::nanoseconds>(Timer::now().time_since_epoch()).count();
}
static int64_t cpu()
{
	timespec t{};
	assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);
	return int64_t(t.tv_sec)*1000000000+t.tv_nsec;
}
#include "moves.inc"
bool moveDeferred;
#ifdef COMPARE_MOVES
bool projectMove;
#endif

namespace {
using namespace n150_render;
constexpr unsigned W=1920,H=1200;
struct Shape { unsigned count,cols; int width,height,dx,dy; };
constexpr Shape layouts[]={
	{2,2,394,270,73,0},{8,4,208,92,19,29},{16,4,141,81,0,23},
	{4,1,576,100,23,37}
};

struct Scene {
	Model state{};
	AccelerantHWInterface hw;
	DrawingEngine e{&hw};
	std::vector<uint32> pixels=hw.back.data,panel=hw.front.data;
	explicit Scene(unsigned angle)
	{
		hw.fRotation=angle;
		for (unsigned i=0;i<pixels.size();++i)
			pixels[i]=hw.back.data[i]=(i+237)*0x717df8a3u;
	}
	~Scene() { model=state; }
	void move(Shape shape,int sign,bool batch,bool timed,unsigned index=0)
	{
		model=state;
		const auto [count,cols,w,h,x,y]=shape;
		const int dx=x*sign,dy=y*sign;
		BRegion src;
		for (unsigned i=0;i<count;++i) {
			const int left=113+int(i%cols)*(w+5),top=97+int(i/cols)*(h+5);
			assert(left+dx>=0 && top+dy>=0 && left+dx+w<=int(W) && top+dy+h<=int(H));
			src.Include(clipping_rect{left,top,left+w-1,top+h-1});
			// External repaint must be visible to this call only.
			hw.back.data[top*W+left]=pixels[top*W+left]^=0x88000089u+i;
		}
		assert(src.CountRects()==int(count));
		const BRegion input(src);
		BRegion damage(src);
		damage.OffsetBy(dx,dy);
		const auto before=pixels;
		std::vector<Rect> dirty;
		for (unsigned i=0;i<count;++i) {
			const auto r=src.RectAtInt(i);
			dirty.push_back({r.left+dx,r.top+dy,unsigned(w),unsigned(h)});
			for (int row=r.top;row<=r.bottom;++row)
				std::copy_n(&before[row*W+r.left],w,&pixels[(row+dy)*W+r.left+dx]);
		}
		hw.invalidations=0;
		hw.dirty.MakeEmpty();
		const auto& t=hw.fFrameClient.traffic();
		const auto old=t;
		lockTotal=longest=0;
		const auto a=now(),b=cpu();
#ifdef COMPARE_MOVES
		projectMove=batch;
		constexpr bool grouped=true;
#else
		const bool grouped=batch;
#endif
		if (grouped) e.CopyRegion(&src,dx,dy);
		else e.CopyBefore(&src,dx,dy);
		const auto ns=cpu()-b,wall=now()-a;
		assert(!hw.hidden && !hw.fFloatingOverlaysLock.held && src==input);
		assert(hw.invalidations==count && hw.dirty==damage);
		assert(hw.back.data==pixels && hw.front.data==panel);
		const unsigned size=count*w*h;
		const unsigned submissions=grouped && count>=2 && count<=16 && size<=W*H/10 ? 1:count;
		if (moveDeferred || model.drop || model.gap) {
			assert(batch && t.attempted==old.attempted+1 && t.verified==old.verified
				&& t.rejected==old.rejected+1 && t.completed==old.completed
				&& t.committed==old.committed);
			assert(t.moveBatches==old.moveBatches && t.moveRects==old.moveRects
				&& t.movePixels==old.movePixels);
			if (moveDeferred)
				assert(t.unavailable==old.unavailable+1 && !t.failed && t.issued==old.issued
					&& model.sequence==state.sequence && model.blits==state.blits && model.open);
			else assert(t.failed==1 && t.issued==old.issued+1 && model.sequence==state.sequence+1
				&& model.blits==state.blits+count && !model.open);
		} else {
			assert(t.issued-old.issued==submissions && t.verified-old.verified==submissions
				&& t.completed-old.completed==submissions && !t.failed);
			assert(!t.layerAttempts && !t.layerInput && !t.layerFrames && !t.layerPixels && !t.keptFrames);
			const unsigned moves=submissions==1 && count>1;
			assert(t.batches-old.batches==moves && t.moveBatches-old.moveBatches==moves
				&& t.moveRects-old.moveRects==moves*count && t.movePixels-old.movePixels==moves*size);
			assert(model.blits-state.blits==count && model.sequence-state.sequence==submissions);
			assert(model.upload-state.upload==4*size && model.download-state.download==4*size);
		}
		if (timed) {
			using T=long long;
			printf("%u,%u,%u,%u,%u,%u,%lld,%lld,%lld,%lld,%lld\n",
				hw.fRotation,count,index,unsigned(batch),submissions,4*size,
				T(wall),T(ns),T(ns-(model.ioctlCpuNs-state.ioctlCpuNs)),T(lockTotal),T(longest));
		}
		state=model;
		DesktopQueue::Receipt receipt{};
		const auto gen=hw.fDesktopGeneration;
		assert(hw.fDesktopQueue.presentCompleted(desktop_view(&hw.back),desktop_view(&hw.front),
			hw.fRotation,gen,{gen,true},dirty.data(),dirty.size(),receipt)==DesktopQueue::Transfer::Published);
		assert(receipt.pixels==size);
		for (const auto& r:dirty)
			for (int j=r.y;j<r.y+h;++j) for (int i=r.x;i<r.x+w;++i)
				panel[hw.fRotation==90 ? i*H+H-1-j:(W-1-i)*H+j]=pixels[j*W+i];
		assert(hw.front.data==panel && hw.back.data==pixels);
	}
};

void rejection(unsigned angle)
{
	Scene s(angle);
	auto& hw=s.hw;
	auto reject=[&](BRegion& src,int dx,int dy) {
		bool cpuOnly=true;
		assert(!hw.TryDesktopMove(&hw.back,src,dx,dy,cpuOnly));
		assert(!cpuOnly && !hw.fFrameClient.traffic().attempted && hw.back.data==s.pixels);
	};
	BRegion region;
	region.Include(clipping_rect{0,0,64,78});
	reject(region,12,10);
	region.Include(clipping_rect{69,0,70,2});
	reject(region,12,10);
	region.Include(clipping_rect{90,0,160,79});
	for (auto dx:{-1,INT32_MIN,INT32_MAX,1760}) reject(region,dx,0);
	for (auto dy:{-1,INT32_MIN,INT32_MAX,1121}) reject(region,0,dy);
	reject(region,0,0);
	hw.fFlipping=true;
	reject(region,7,9);
	hw.fFlipping=false;
	hw.fFloatingOverlaysLock.fail=true;
	reject(region,7,9);
	hw.fFloatingOverlaysLock.fail=false;
	hw.fRotation=0;
	reject(region,7,9);
	hw.fRotation=angle;
	hw.fDesktopGeneration=0;
	reject(region,7,9);
	hw.fDesktopGeneration=1;
	region.Include(clipping_rect{-8,110,80,170});
	reject(region,15,7);
	s.e.fHasRendererOffset=true;
	BRegion clean;
	clean.Include(clipping_rect{0,0,64,78});
	clean.Include(clipping_rect{90,0,160,79});
	s.e.CopyRegion(&clean,12,10);
	assert(!hw.fFrameClient.traffic().attempted && !hw.hidden && hw.invalidations==unsigned(clean.CountRects()));
}
}

int main(int argc,char** argv)
{
	assert(argc==2);
	const int n=std::atoi(argv[1]);
	assert(n>=0 && n<=1000);
	if (n) puts("rotation,count,index,batch,requests,bytes_one_way,wall_ns,cpu_ns,client_ns,total_lock_ns,max_lock_ns");
	for (const auto angle:{90u,270u}) {
		for (const auto& shape:layouts) {
			Scene old(angle),batch(angle);
			old.state.audit=batch.state.audit=!n;
			for (int index=0;index<=std::max(n,2);++index) {
				const int sign=index%4<2 ? 1:-1;
				for (int j=0;j<2;++j) {
					const bool use=(index+j)%2;
					(use ? batch:old).move(shape,sign,use,n && index,index);
				}
				assert(old.pixels==batch.pixels && old.panel==batch.panel);
			}
		}
		if (n) continue;
		rejection(angle);
		{
			Scene s(angle);
			s.move({17,5,121,54,23,19},-1,true,false);
			s.move({4,1,577,100,23,37},1,true,false);
			s.move({4,1,1183,219,23,37},1,true,false);
			s.move({1,1,490,320,0,24},1,true,false);
		}
		// Reuse a clean scratch pair, then corrupt an uncovered source
		// edge, a covered source pixel, or the inter-clip gap.
		for (int sign:{-1,1}) for (unsigned x:{113u,506u,509u,905u}) {
			Scene s(angle);
			s.state.audit=true;
			s.move(layouts[1],1,true,false);
			s.state.gap=true;
			s.state.gapFromEnd=N150_FRAME_BYTES-1-4*(W*97+x);
			s.move(layouts[0],sign,true,false);
		}
		for (unsigned failure=0;failure<4;++failure) {
			Scene s(angle);
			s.state.audit=true;
			moveDeferred=failure==0;
			s.state.drop=failure==1;
			s.state.gap=failure>=2;
			s.state.gapFromEnd=failure==2 ? 0:N150_FRAME_BYTES-1-4*(W*(97+29)+113+19);
			s.move(layouts[1],1,true,false);
			if (moveDeferred) {
				moveDeferred=false;
				s.move(layouts[1],-1,true,false);
				assert(s.state.opens==1 && s.state.sequence==1);
			}
		}
	}
	if (!n) puts("PASS CopyRegion real BRegion angles=90,270 counts=1,2,4,8,16,17 "
		"dense=stock_route gaps=checked projected_staging=checked CPU_fallback=24 deferred_repaint=2 GPU=NOT_RUN");
}
