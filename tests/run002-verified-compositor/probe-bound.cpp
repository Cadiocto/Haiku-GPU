// SPDX-License-Identifier: MIT
// Staged policy, existing real BView/window dispatch, simulated hardware port.
// The owner callback is an explicit host call. No kernel ownership is modeled.
#include <atomic>
#include <thread>
#include "probe-kit.h"
#include "fault.h"
#include "tree/src/servers/app/N150DesktopRun.h"
Failure fault;

namespace {
using namespace n150_render;

void reset()
{
	assert(!model.open);
	model={};
	fault=NoFailure;
	flipRequests=compositorError=failAllocation=0;
	safe=failVideo=failWrite=false;
}

void setup(Desktop& d,unsigned angle)
{
	d.card.fRotation=angle;
	if (!angle) d.card.back=RenderingBuffer(H,W,H);
	d.setting.load(B_ENTRY_NOT_FOUND,{B_NAME_NOT_FOUND,false});
	assert(!d.setting.CompositedDesktop() && d.setting.NoCompositorSetting());
}

struct Preference {
	int saved=-1;
	void AddBool(const char* key,bool value)
	{
		assert(!strcmp(key,"composited desktop") && saved==-1);
		saved=value;
	}
};

void blocked(AccelerantHWInterface& hw)
{
	const auto before=hw.fFrameClient.traffic();
	const unsigned opens=model.opens;
	const auto color=make_color(31,65,57);
	BRegion boxes(BRect(0,0,319,100));
	boxes.Include(BRect(350,0,719,100));
	bool move=true;
	assert(!hw.TryDesktopBlt(&hw.back,{0,0,800,400},0,0,&color));
	assert(!hw.TryDesktopBlt(&hw.back,{0,0,15,7},0,0,&color));
	assert(!hw.TryDesktopBlt(&hw.back,{0,0,99,31},1,2,nullptr));
	assert(!hw.TryDesktopBatch(&hw.back,boxes,color,nullptr));
	assert(!hw.TryDesktopMove(&hw.back,boxes,0,1,move) && !move);
	assert(!hw.TryWindowBatch({}));
	assert(model.opens==opens && hw.fFrameClient.traffic().attempted==before.attempted);
}

void policies(unsigned angle)
{
	for (int scenario=0;scenario<20;++scenario) {
		reset();
		Desktop d;
		setup(d,angle);
		auto& hw=d.card;
		assert(!hw.HWInterface::VerifyDesktopComposition(1) && !hw.WithoutProfile());
		switch (scenario) {
			case 0: break;
			case 1: d.setting.load(B_OK,{B_OK,true}); break;
			case 2: d.setting.load(B_OK,{B_NAME_NOT_FOUND,false}); break;
			case 3: safe=true; break;
			case 4: failVideo=true; break;
			case 5: hw.doubleBuffer=false; break;
			case 6: d.setting.load(B_OK,{B_OK,false}); break;
			case 7: d.setting.load(B_OK,{B_BAD_TYPE,false}); break;
			case 8: d.setting.load(B_ERROR,{B_OK,false}); break;
			case 9: hw.fRotation=180; break;
			case 10: hw.fFlipping=true; break;
			case 11: hw.fPageFlippingWanted=true; break;
			case 12: hw.fDesktopGeneration=0; break;
			case 13: hw.fDesktopGeneration=UINT64_MAX; break;
			case 14: hw.front.pitch=H+1; break;
			case 15: failWrite=true; break;
			case 16: hw.fFloatingOverlaysLock.fail=true; break;
			case 17: hw.back.format=B_RGB32; break;
			case 18: compositorError=1; break;
			case 19: d.setting.SetCompositedDesktop(false); break;
		}
		const auto panel=hw.front.data,logical=hw.back.data;
		d.Optional();
		const bool eligible=scenario<=2;
		assert(d.fCompositor.IsSet()==eligible && !flipRequests);
		assert(d.PendingCompositionEpoch()==uint64(eligible));
		if (!eligible) assert(!d.VerifyBoundComposition(1));
		assert(!model.opens && !hw.fVerifiedDesktop && !hw.fFrameClient.traffic().attempted);
		assert(hw.front.data==panel && hw.back.data==logical);
		Preference saved;
		d.setting.profile(saved);
		if (scenario==0 || scenario==2) assert(saved.saved==-1);
		if (scenario==1 || scenario==6 || scenario==19) assert(saved.saved==(scenario==1));
		if (eligible) {
			blocked(hw);
			auto* original=d.fCompositor.p;
			LockedDesktopSettings settings{&d,&d.setting};
			settings.SetCompositedDesktop(false);
			assert(d.fCompositor.p==original && !d.PendingCompositionEpoch());
			settings.SetCompositedDesktop(true);
			assert(!d.VerifyBoundComposition(1) && !model.opens && d.setting.writes==2);
		}
	}
	printf("BOUND_POLICY angle=%u cases=20 early_opens=0 early_attempts=0\n",angle);
}

void failure(unsigned angle)
{
	for (auto inject:{FailOpen,FailAcquire,Alias,BackendLost,NoWrite,NoProof,Stale,BadPixel,LostAfter}) {
		reset();
		Desktop d;
		setup(d,angle);
		d.Optional();
		auto& hw=d.card;
		const auto panel=hw.front.data,logical=hw.back.data;
		auto* original=d.fCompositor.p;
		assert(original && !model.opens);
		fault=inject;
		model.audit=true;
		assert(!d.VerifyBoundComposition(1));
		assert(model.opens==1 && !d.PendingCompositionEpoch());
		assert(hw.front.data==panel && hw.back.data==logical);
		fault=NoFailure;
		assert(!d.VerifyBoundComposition(1) && d.fCompositor.p==original);
		blocked(hw);
		assert(d.StopBoundComposition() && d.StopBoundComposition());
	}
	printf("BOUND_FAILURE angle=%u open_acquire_probe=9 no_retry=1 restored=1\n",angle);
}

void race(Desktop& d)
{
	const uint64 epoch=d.PendingCompositionEpoch();
	assert(epoch && !d.VerifyBoundComposition(0) && !d.VerifyBoundComposition(epoch+1));
	d.locked=true;
	assert(!d.PendingCompositionEpoch() && !d.VerifyBoundComposition(epoch));
	d.locked=false;
	d.fDirectScreenLock.fail=true;
	assert(!d.PendingCompositionEpoch() && !d.VerifyBoundComposition(epoch));
	d.fDirectScreenLock.fail=false;
	safe=true;
	assert(!d.PendingCompositionEpoch() && !d.VerifyBoundComposition(epoch));
	safe=false;
	assert(!model.opens);
	const auto panel=d.card.front.data,logical=d.card.back.data;
	bool a=false,b=false;
	model.audit=true;
	std::atomic<unsigned> ready{0};
	auto click=[&]() {
		++ready;
		while (ready.load()!=2) std::this_thread::yield();
		return d.VerifyBoundComposition(epoch);
	};
	std::thread first([&]{ a=click(); });
	std::thread second([&]{ b=click(); });
	first.join();
	second.join();
	assert(a!=b && !d.PendingCompositionEpoch() && !d.VerifyBoundComposition(epoch));
	const auto& t=d.card.fFrameClient.traffic();
	assert(model.opens==1 && t.verified==1 && t.completed==1 && t.pixels==256
		&& t.committed==1024 && d.card.fVerifiedDesktop==epoch);
	assert(d.card.front.data==panel && d.card.back.data==logical);
}

void portrait()
{
	reset();
	Desktop d;
	setup(d,0);
	d.Optional();
	auto* c=d.fCompositor.p;
	assert(c && !model.opens);
	Window window(c,0,0,640,448);
	d.list.top=&window;
	window.card.fWindow=&window;
	BRegion damage(window.card.fBuffer.Frame()),moved,shown;
	c->_Composite(damage,moved,&shown);
	assert(shown==damage && !model.opens && !d.card.fFrameClient.traffic().attempted);
	race(d);
	assert(d.card.fRotation==0 && !d.card.fPendingDesktop && !flipRequests);
	assert(d.card.SetRotation(90)==B_OK && d.card.fPendingDesktop==2);
	blocked(d.card);
	window.card.fBuffer.data[1]=0xffca1c05u;
	c->_Composite(damage,moved,&shown);
	assert(shown==damage && d.card.back.data[1]==0xffca1c05u);
	assert(!d.card.fPendingDesktop && d.card.fVerifiedDesktop==2
		&& d.card.fFrameClient.traffic().verified==2);
	assert(d.StopBoundComposition() && d.fCompositor.p==c);
	printf("BOUND_PORTRAIT probe_px=256 probe_display_writes=0 window_retained=1 turn=90 verified=2\n");
}

void changeMode()
{
	reset();
	Desktop d;
	setup(d,90);
	d.Optional();
	const uint64 epoch=d.PendingCompositionEpoch();
	assert(epoch && d.card.SetRotation(270)==B_OK);
	assert(!d.VerifyBoundComposition(epoch) && !model.opens && d.PendingCompositionEpoch()==epoch+1);
	race(d);
	++d.card.fDesktopGeneration;
	blocked(d.card);
	assert(!d.VerifyBoundComposition(epoch+2));
	assert(d.StopBoundComposition());
	printf("BOUND_MODE pre_click_rotation=1 stale_epoch=REFUSED post_probe_remap=CPU\n");
}

void lifecycle(unsigned angle,bool explicitOn)
{
	reset();
	Desktop d;
	setup(d,angle);
	if (explicitOn) d.setting.load(B_OK,{B_OK,true});
	d.Optional();
	auto& hw=d.card;
	auto* original=d.fCompositor.p;
	assert(original && original->fKeepDesktopPages && !flipRequests && !model.opens);
	auto& c=*original;
	auto& t=hw.fFrameClient.traffic();
	n150_run::Scene scene(true);
	Window window(&c,0,0,scene.w,scene.h);
	d.list.top=&window;
	window.card.fWindow=&window;
	auto& b=window.card.fBuffer;
	DrawState state;
	View view;
	view.fFrame=b.Frame();
	view.fDrawState=&state;
	view.fWindow=&window;
	view.clip.Set(view.fFrame);
	window.fVisibleContentRegion=view.clip;
	Painter painter(window.card.DrawingBuffer(),view.clip);
	DrawingEngine engine{&painter,&window.card};
	window.fDrawingEngine=&engine;
	engine.SetDrawState(&state,0,0);
	Link link;
	Owner owner{&link};
	BView api{&window,&owner,&view,&engine};
	std::vector<uint32> pixels(scene.w*scene.h);
	scene.seed(pixels.data());
	for (unsigned y=0;y<scene.h;++y)
		std::copy_n(&pixels[y*scene.w],scene.w,&b.data[y*b.pitch]);
	auto logical=hw.back.data,panel=hw.front.data;
	auto* data=b.data.data();
	auto publish=[&](BRect box,bool active) {
		assert(d.fCompositor.p==original && data==b.data.data() && window.fDrawingEngine==&engine);
		BRegion damage(box),moved,shown;
		const auto before=t;
		c._Composite(damage,moved,&shown);
		assert(shown==damage && hw.front.data==panel);
		assert(t.layerFrames==before.layerFrames+unsigned(active));
		assert(t.verified==before.verified+unsigned(active));
		const auto r=shown.RectAtInt(0);
		for (int y=r.top;y<=r.bottom;++y) for (int x=r.left;x<=r.right;++x) {
			const bool inside=unsigned(x)<scene.w && unsigned(y)<scene.h;
			const auto p=inside ? pixels[y*scene.w+x]:0xff1725b1u;
			if (inside) assert(b.data[y*b.pitch+x]==p);
			logical[y*W+x]=p;
			panel[angle==90 ? x*H+H-1-y:(W-1-x)*H+y]=p;
		}
		assert(hw.back.data==logical);
		const Rect dirty{r.left,r.top,unsigned(r.right-r.left+1),unsigned(r.bottom-r.top+1)};
		const auto epoch=hw.fDesktopGeneration;
		DesktopQueue::Receipt out{};
		assert(hw.fDesktopQueue.presentCompleted(desktop_view(&hw.back),desktop_view(&hw.front),
			angle,epoch,{epoch,true},&dirty,1,out)==DesktopQueue::Transfer::Published);
		assert(out.pixels==dirty.width*dirty.height && hw.front.data==panel);
	};
	auto change=[&](uint8 red,bool active) {
		const auto before=t;
		painter.high=make_color(red,22,10);
		const auto fallback=painter.stock;
		api.FillRect({0,235,959,240});
		assert(painter.stock==fallback+unsigned(!active));
		assert(t.windowFills==before.windowFills+unsigned(active));
		for (unsigned y=235;y<=240;++y)
			std::fill_n(&pixels[y*scene.w],scene.w,0xff00160au|(unsigned(red)<<16));
	};
	publish(hw.back.Bounds(),false);
	change(37,false);
	publish({0,235,959,240},false);
	assert(!model.opens && !t.attempted);
	race(d);
	change(83,true);
	publish(view.fFrame,true);
	assert(t.verified==3 && t.layerFrames==1 && t.windowFills==1);
	// A genuine overlapping window scroll must change visible pixels
	// independently of the 256-pixel proof, which restored its inputs.
	const auto prior=panel;
	const auto scroll=scene.step(0);
	api.CopyBits({0,0,958,638},{1,1,959,639});
	scene.cpu(pixels.data(),scroll);
	assert(t.windowCopies==1 && t.windowPixels==5760+scroll.pixels());
	publish(view.fFrame,true);
	assert(t.verified==5 && t.layerFrames==2 && panel!=prior);
	if (explicitOn) {
		// Inability to confirm a drain must not leave the independent
		// small-tile path accepting new work.
		hw.fFloatingOverlaysLock.fail=true;
		assert(!d.StopBoundComposition());
		hw.fFloatingOverlaysLock.fail=false;
		assert(!hw.fFrameClient.stopped() && hw.fVerifiedDesktop==1);
		blocked(hw);
		LockedDesktopSettings settings{&d,&d.setting};
		settings.SetCompositedDesktop(false);
	} else {
		// FINISH can be acknowledged before the local owner callback.
		// The separate small-tile route must stay shut in this interval.
		assert(hw.fFrameClient.qualify(N150_FRAME_FINISH));
		assert(!model.open && hw.fFrameClient.stopped());
		blocked(hw);
		hw.fFloatingOverlaysLock.fail=true;
		assert(!d.StopBoundComposition());
		hw.fFloatingOverlaysLock.fail=false;
	}
	assert(d.StopBoundComposition() && d.StopBoundComposition());
	assert(!d.VerifyBoundComposition(1) && !d.PendingCompositionEpoch());
	blocked(hw);
	const auto end=t;
	change(111,false);
	publish(hw.back.Bounds(),false);
	change(224,false);
	publish({0,235,959,240},false);
	assert(t.attempted==end.attempted && t.verified==5 && model.opens==1 && !flipRequests);
	printf("BOUND_LIFECYCLE angle=%u saved_on=%u window=retained first_cpu=1 opens_before=0 "
		"race_winner=1 verified_probe=256 model_fill=5760 model_scroll=612801 model_layers=2 "
		"cpu_frame=2304000 cpu_partial=5760 owner_return=NOT_RUN panel=NOT_RUN\n",
		angle,unsigned(explicitOn));
}
}

int main()
{
	for (unsigned angle:{0u,90u,270u}) {
		policies(angle);
		failure(angle);
	}
	portrait();
	changeMode();
	for (unsigned angle:{90u,270u})
		for (bool saved:{false,true}) lifecycle(angle,saved);
	assert(!model.open);
	printf("HOST_BOUND_WINDOWS=PASS IOCTL=WRAPPED service=MODEL activation=LOCAL_CALL GPU=NOT_RUN\n");
}
