// SPDX-License-Identifier: MIT
// Both startup blocks and the compositor are the staged RenkuOS code.
// The Linux model cannot qualify real hardware. It exercises the decisions.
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
	flipRequests=compositorError=0;
	safe=failVideo=failWrite=false;
}
void missing(Desktop& d,unsigned angle)
{
	d.card.fRotation=angle;
#ifdef HAVE_LATE_ROTATION
	if (!angle) d.card.back=RenderingBuffer(H,W,H);
#endif
	d.setting.load(B_ENTRY_NOT_FOUND,{B_NAME_NOT_FOUND,false});
	assert(!d.setting.CompositedDesktop() && d.setting.NoCompositorSetting());
}
void policies(unsigned angle)
{
	for (int scenario=0;scenario<20;++scenario) {
		reset();
		Desktop d;
		missing(d,angle);
		auto& hw=d.card;
		assert(!hw.HWInterface::VerifyDesktopComposition() && !hw.WithoutProfile());
		switch (scenario) {
			case 0: break; // stock stage
			case 1: safe=true; break;
			case 2: failVideo=true; break;
			case 3: hw.doubleBuffer=false; break;
			case 4: d.setting.load(B_OK,{B_OK,false}); break;
			case 5: d.setting.load(B_OK,{B_OK,true}); break;
			case 6: d.setting.load(B_OK,{B_BAD_TYPE,false}); break;
			case 7: d.setting.load(B_ERROR,{B_OK,false}); break;
			case 8: hw.fRotation=0; break;
			case 9: hw.fRotation=180; break;
			case 10: hw.fFlipping=true; break;
			case 11: hw.fPageFlippingWanted=true; break;
			case 12: hw.fDesktopGeneration=0; break;
			case 13: hw.fDesktopGeneration=UINT64_MAX; break;
			case 14: hw.front.pitch=H+1; break;
			case 15: failWrite=true; break;
			case 16: hw.fFloatingOverlaysLock.fail=true; break;
			case 17: hw.back.format=B_RGB32; break;
			case 18: d.setting.load(B_OK,{B_OK,true}); safe=true; break;
			case 19: d.setting.SetCompositedDesktop(false); break;
		}
		const auto before=hw.back.data,panel=hw.front.data;
		const auto setting=d.setting.fCompositedDesktop;
		const auto writes=d.setting.writes;
		if (scenario==0) d.Original();
		else d.Optional();
		assert(d.fCompositor.IsSet()==(scenario==5));
		if (scenario==5) {
			assert(flipRequests==1 && !d.fCompositor->fKeepDesktopPages);
			d.fCompositor->ScreenReleased();
			assert(flipRequests==2);
		}
		assert(!hw.fFrameClient.traffic().attempted && !model.opens && !hw.fVerifiedDesktop);
		assert(before==hw.back.data && panel==hw.front.data);
		assert(d.setting.fCompositedDesktop==setting && d.setting.writes==writes);
	}
	printf("POLICY angle=%u off_stock_saved_safe_mode_no_probe=20\n",angle);
}

void noProof(unsigned angle)
{
	const Failure faults[]={FailOpen,FailAcquire,Alias,BackendLost,NoWrite,LostAfter,NoProof,
		Stale,BadPixel,
#ifdef HAVE_DEFERRED
		Deferred,
#endif
	};
	for (Failure f:faults) {
		reset();
		Desktop d;
		missing(d,angle);
		fault=f;
		std::fill(d.card.back.data.begin(),d.card.back.data.end(),0xffffffffu);
		const auto before=d.card.back.data,panel=d.card.front.data;
		d.Optional();
		const auto& t=d.card.fFrameClient.traffic();
		assert(t.attempted==1 && t.verified==0 && t.committed==0);
		assert(!d.fCompositor.IsSet() && !d.card.fVerifiedDesktop && !flipRequests);
		assert(!d.setting.writes && d.card.back.data==before && d.card.front.data==panel);
		assert(!d.card.fFloatingOverlaysLock.held);
		const auto controls=t.controls;
		fault=NoFailure;
		assert(!d.card.VerifyDesktopComposition() && t.controls==controls);
	}
	reset();
	Desktop d;
	missing(d,angle);
	compositorError=B_NO_MEMORY;
	const auto before=d.card.back.data,panel=d.card.front.data;
	d.Optional();
	assert(!d.fCompositor.IsSet() && !flipRequests && d.card.fFrameClient.traffic().verified==1);
	assert(before==d.card.back.data && panel==d.card.front.data);
	printf("REFUSE angle=%u unqualified=%zu init_failed=1\n",angle,sizeof(faults)/sizeof(faults[0]));
}

uint64_t displayed=0;
void scene(unsigned angle,bool remap)
{
	reset();
	Desktop d,cpu;
	missing(d,angle);
	if (remap) d.setting.load(B_OK,{B_NAME_NOT_FOUND,false});
	auto& hw=d.card;
	for (unsigned i=0;i<hw.back.data.size();++i)
		hw.back.data[i]=cpu.card.back.data[i]=remap
			? 0xffffffffu:0x78564321u^(i*0x3d63e1u);
	const auto& t=hw.fFrameClient.traffic();
	auto panel=hw.front.data;
	model.audit=true;
	d.Optional();
	model.audit=false;
	assert(d.fCompositor.IsSet() && d.fCompositor->fKeepDesktopPages && !flipRequests);
	assert(!d.setting.writes && !d.setting.CompositedDesktop());
	assert(model.opens==1 && model.sequence==1 && model.blits==2);
	assert(t.verified==1 && t.issued==1 && !t.layerFrames && t.pixels==256 && t.committed==1024);
	assert(hw.fVerifiedDesktop==1 && hw.back.data==cpu.card.back.data && hw.front.data==panel);
	auto& c=*d.fCompositor.p;
	c.ScreenReleased();
	assert(!flipRequests && c.damage==BRegion(hw.back.Bounds()));
	Compositor stock(&cpu);
	Window top(&c,85,91,157,150),base(&c,23,17,538,343);
	top.layout(9,true);
	top.next=&base;
	top.alpha=151;
	top.transparent.Set(BRect(99,123,200,189));
	d.list.top=cpu.list.top=&top;
	auto draw=[&](unsigned phase,Failure f) {
		fault=f;
		BRegion damage(BRect(0,0,639,399));
		for (unsigned i=0;i<11;++i)
			damage.Exclude(BRect(22+52*i,35+phase,31+52*i,46+phase));
		BRegion original,shown,moved;
		stock._Stock(damage,moved,&original);
		c._Composite(damage,moved,&shown);
		assert(hw.back.data==cpu.card.back.data && panel==hw.front.data);
		assert(original==shown && original==damage);
		std::vector<Rect> dirty;
		unsigned pixels=0;
		for (int j=0;j<shown.CountRects();++j) {
			const auto r=shown.RectAtInt(j);
			dirty.push_back({r.left,r.top,unsigned(r.right-r.left+1),unsigned(r.bottom-r.top+1)});
			for (int y=r.top;y<=r.bottom;++y) for (int x=r.left;x<=r.right;++x) {
				panel[angle==90 ? x*H+H-1-y:(W-1-x)*H+y]=cpu.card.back.data[y*W+x];
				++pixels;
			}
		}
		DesktopQueue::Receipt out{};
		const auto epoch=hw.fDesktopGeneration;
		assert(hw.fDesktopQueue.presentCompleted(desktop_view(&hw.back),desktop_view(&hw.front),
			angle,epoch,{epoch,true},dirty.data(),dirty.size(),out)==DesktopQueue::Transfer::Published);
		assert(out.pixels==pixels && hw.front.data==panel);
		displayed+=pixels;
	};
	draw(0,NoFailure);
	assert(t.verified==2 && t.layerFrames==1 && t.splitFrames==1 && t.splitPixels>0);
#ifdef HAVE_DEFERRED
	draw(1,Deferred);
	assert(t.issued==2 && t.completed==2 && t.verified==2 && t.unavailable==1 && !t.failed
		&& hw.fVerifiedDesktop==1 && model.open);
#endif
	draw(2,NoFailure);
	assert(t.completed==3 && t.layerFrames==2 && t.splitFrames==2);
	if (remap) ++hw.fDesktopGeneration;
	const auto before=t;
	draw(3,remap ? NoFailure:LostAfter);
	assert(hw.fVerifiedDesktop==UINT64_MAX && t.verified==before.verified
		&& t.splitFrames==before.splitFrames && t.failed==unsigned(!remap));
	if (remap) assert(t.issued==before.issued);
	else assert(t.issued==before.issued+1 && !model.open && model.closes==1);
	const auto controls=t.controls;
	draw(4,NoFailure);
	assert(t.controls==controls && model.opens==1 && d.fCompositor.IsSet());
	assert(!d.setting.writes && !flipRequests && !hw.VerifyDesktopComposition());
	printf("COMPOSE angle=%u split=2 cpu_pixels=%llu loss=%s cpu_continues=1 replay=0\n",
		angle,(unsigned long long)t.splitPixels,remap ? "remap":"lost_reply");
}
#ifdef HAVE_LATE_ROTATION
#include "late.inc"
#include "window-route.inc"
#endif
}
int main()
{
#ifdef HAVE_LATE_ROTATION
	late();
#endif
	for (unsigned angle:{90u,270u}) {
#ifdef HAVE_LATE_ROTATION
		windowRoute(angle);
#endif
		policies(angle);
		noProof(angle);
		scene(angle,false);
		scene(angle,true);
	}
	assert(!model.open);
	printf("HOST_VERIFIED_COMPOSITOR=PASS panel_pixels=%llu IOCTL=WRAPPED SETTINGS_WRITTEN=0 GPU=NOT_RUN\n",
		(unsigned long long)displayed);
}
