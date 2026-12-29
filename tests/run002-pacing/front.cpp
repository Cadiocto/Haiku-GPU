// SPDX-License-Identifier: MIT
// Actual staged dispatch, front copy and reporting on a fake clock and RAM panel.
#include "drawing.inc"
#include <cassert>
#include <cstdio>

using status_t=int;
constexpr int B_BUSY=-2,B_BAD_VALUE=-3;
struct HWInterface {
	virtual status_t _CopyBackToFront(BRegion&) { ++stock; return B_OK; }
	status_t PresentDesktopDamage(const BRegion& damage,bool pending) {
		++paths[pending];
		for (int i=0;i<damage.pieces;++i) {
			BRegion part;
			part.spans[0]=damage.spans[i];
			sample+=37;
			int result=_CopyBackToFront(part);
			if (result!=B_OK) return result;
		}
		return B_OK;
	}
	unsigned paths[2]{},stock=0;
};
struct Pending {
	void Include(const BRegion*) {}
	void Include(clipping_rect) {}
};
struct TimedCard:HWInterface,AccelerantHWInterface {
	Pending fPendingCursorDamage;
	clipping_rect _CursorFrame() const { return {}; }
	bool fFramePending=false;
	uint64_t fFrontStores=0,fFrontFallbacks=0;
	status_t PresentDesktopDamage(const BRegion&,bool);
	status_t _CopyBackToFront(BRegion&) override;
};
#define AccelerantHWInterface TimedCard
#include "front.inc"
#undef AccelerantHWInterface

int main()
{
	TimedCard card;
	BRegion region;
	region.pieces=2;
	region.spans[0]={8,12,39,27};
	region.spans[1]={41,7,44,17};
	for (int i=1;i<=360;++i) {
		sample=16667*i;
		assert(card.PresentDesktopDamage(region,i%2)==B_OK);
		assert(card.fFrontSampler.accepted==unsigned(i));
		if (i%120==0) card.ReportDesktopTraffic();
	}
	const auto& s=card.fFrontSampler;
	assert(s.generation==1 && s.angle==90 && s.pixels==360*(512+44));
	auto r=s.report();
	assert(r.n==120 && r.first==16667*241+74 && r.last==16667*360+74);
	assert(r.elapsed.p50==74 && r.elapsed.p99==74 && r.gap.p95==16667);
	assert(card.paths[0]==180 && card.paths[1]==180 && !card.stock);
	BRegion bad=region;
	bad.spans[1].bottom=1201;
	assert(card.PresentDesktopDamage(bad,true)==B_BUSY);
	assert(s.failed==1 && s.partial==512 && s.accepted==360);
	card.fFramePending=true;
	assert(card.PresentDesktopDamage(region,false)==B_BUSY);
	assert(s.failed==2 && s.partial==512 && s.accepted==360);
	card.fFramePending=false;
	BRegion empty;
	empty.MakeEmpty();
	assert(card.PresentDesktopDamage(empty,false)==B_OK);
	assert(s.empty==1 && s.accepted==360);
	++card.fDesktopGeneration;
	card.fRotation=270;
	assert(card.PresentDesktopDamage(region,true)==B_OK);
	assert(s.generation==2 && s.angle==270 && s.accepted==1 && s.pixels==556
		&& !s.failed && !s.partial && s.report().n==1 && !s.report().gap.p99);
	card.fFrontSampler.record(2,270,sample,sample+5,1200,true,true);
	assert(s.fallback==1 && s.partial==1200 && s.accepted==1);
	card.fFrontSampler.record(2,270,0,1,1,true,false);
	assert(s.failed==1 && s.accepted==1 && !s.report().gap.p99);
	puts("PASS both compositor paths, 360 regions, partial refusal, busy, empty, new binding and fallback. RAM only.");
}
