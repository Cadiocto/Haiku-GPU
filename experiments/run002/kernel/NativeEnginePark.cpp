// SPDX-License-Identifier: MIT
// Intel Gen12LP register definitions and stop protocol cross-checked against
// Linux v6.16 i915 intel_engine_cs.c, intel_engine_regs.h, intel_uncore.c,
// intel_gt_regs.h, uc/intel_guc_reg.h. No warm scheduler takeover.
#include <KernelExport.h>
#include <kernel.h>
#include <vm/vm_page.h>
#include "NativeEnginePark.h"
#include "BcsCsb.h"
#include "BcsDeviceState.h"
#include "NativeMmioPage.h"

namespace n150_copy {
namespace {
struct Engine { uint32_t base,request,ack; };
// BCS0, RCS0, VCS0, VCS2, VECS0. Only fused-in media instances are touched.
constexpr Engine kEngines[]={{0x22000,0,0x130044},{0x2000,0,0xd84},
	{0x1c0000,0xa540,0xd50},{0x1d0000,0xa548,0xd58},{0x1c8000,0xa560,0xd70}};
constexpr uint32_t kStop=1u<<8,kIdle=1u<<9;
// Bound both time and attempts. Validate the completion sample after MMIO.
constexpr unsigned kWaitUs=20000,kDelayUs=5,kPolls=kWaitUs/kDelayUs;
struct ParkWait {
	TransitionClock& clock;
	const uint64_t start=uint64_t(system_time());
	bool valid() { return clock.observe(start) && start<=uint64_t(INT64_MAX)-kWaitUs; }
	bool sample()
	{
		const auto now=uint64_t(system_time());
		return clock.observe(now) && now-start<kWaitUs;
	}
};
bool ack(uint32_t value,bool set)
{
	return value!=UINT32_MAX && !(value&0x8000) && bool(value&1)==set;
}
}

bool NativeEnginePark::map(DmaRange bar,uint32_t off,bool writable)
{
	if (!fHeld || !fHeld(fEpoch) || fCount>=sizeof(fPages)/sizeof(Page)
		|| (off&(B_PAGE_SIZE-1)) || bar.bytes!=kGen12BarBytes
		|| bar.bytes<B_PAGE_SIZE || !bar.start || (bar.start&(bar.bytes-1))
		|| bar.start>kVaLimit-bar.bytes || off>bar.bytes-B_PAGE_SIZE)
		return false;
	for (unsigned i=0;i<fCount;++i)
		if (fPages[i].offset==off) return false;
	const auto* p=vm_lookup_page((bar.start+off)/B_PAGE_SIZE);
	if (p && p->State()!=PAGE_STATE_UNUSED) return false;
	void* view=nullptr;
	const auto id=map_physical_memory("n150 leased GT control",bar.start+off,
		B_PAGE_SIZE,B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,
		B_KERNEL_READ_AREA|(writable ? B_KERNEL_WRITE_AREA : 0),&view);
	if (id<0) return false;
	// Keep a successful area handle even when the kernel returns a null view,
	// so begin()'s no-touch rollback can still release the partial mapping.
	fPages[fCount++]={off,id,static_cast<volatile uint32_t*>(view),writable};
	return view!=nullptr;
}
uint32_t NativeEnginePark::read(uint32_t reg) const
{
	if ((reg&3) || reg>kGen12BarBytes-sizeof(uint32_t)) return UINT32_MAX;
	const uint32_t page=reg&~(uint32_t(B_PAGE_SIZE)-1);
	unsigned index=0;
	if (!nativeMmioDwordIndex(page,reg,B_PAGE_SIZE,index)
		|| index>=B_PAGE_SIZE/sizeof(uint32_t)) return UINT32_MAX;
	for (unsigned i=0;i<fCount;++i)
		if (fPages[i].offset==page && fPages[i].area>=0 && fPages[i].words)
			return fPages[i].words[index];
	return UINT32_MAX;
}
bool NativeEnginePark::write(uint32_t reg,uint32_t value)
{
	if ((reg&3) || reg>kGen12BarBytes-sizeof(uint32_t) || !safe()) return false;
	const uint32_t page=reg&~(uint32_t(B_PAGE_SIZE)-1);
	unsigned index=0;
	if (!nativeMmioDwordIndex(page,reg,B_PAGE_SIZE,index)
		|| index>=B_PAGE_SIZE/sizeof(uint32_t)) return false;
	for (unsigned i=0;i<fCount;++i)
		if (fPages[i].offset==page && fPages[i].area>=0
			&& fPages[i].words && fPages[i].writable) {
			// safe() consults the owner. It may have observed a loss after
			// the initial check. No callbacks between this proof and store.
			if (fImage.epoch && value==(kStop<<16) && reg==0x2209c
				&& (!quiescent(0,true) || !original())) return false;
			fPages[i].words[index]=value;
			return true;
		}
	return false;
}
bool NativeEnginePark::safe() const
{
	if (fLost || !fHeld || !fHeld(fEpoch) || gKernelShutdown
		|| !ack(read(0x130044),true) || !ack(read(0xd84),true)) return false;
	const uint32_t guc=read(0xc000),dma=read(0xc314);
	return guc!=UINT32_MAX && (guc&1) && dma!=UINT32_MAX && !(dma&1)
		&& read(0x913c)==fFuse.geometryDss && read(0x9140)==fFuse.mediaDisable;
}
bool NativeEnginePark::wake(unsigned i,bool set)
{
	const auto r=kEngines[i];
	if (!r.request || !safe() || !ack(read(r.ack),!set)) return false;
	ParkWait wait{fClock};
	if (!wait.valid()) return false;
	if (set) fWake|=1u<<i;
	if (!write(r.request,0x10000|unsigned(set))) return false;
	for (unsigned poll=0;poll<kPolls;++poll) {
		if (!wait.sample() || !safe()) break;
		const auto observed=read(r.ack);
		if (observed==UINT32_MAX || (observed&0x8000)) return false;
		if (ack(observed,set)) {
			if (!wait.sample()) return false;
			if (!set) fWake&=~(1u<<i);
			return true;
		}
		if (poll+1<kPolls) snooze(kDelayUs);
	}
	return false;
}
// Read through the parked platform mapping, independent of the copy
// module's mapping. Never take a replacement baseline on the way back.
bool NativeEnginePark::original() const
{
	return fImage.matches(fEpoch,fPhase,[this](uint32_t r){ return read(r); });
}
bool NativeEnginePark::saveOriginal(uint64_t e)
{
	using O=BcsOriginal;
	if (fSampled || fImage.epoch || fRetired.epoch) return false;
	fSampled=true;
	if (!e || e!=fEpoch || !held(true)) return fImage.reject(O::Capture,O::Image);
	BcsOriginal next{};
	next.epoch=e;
	next.stop=(fStop&1) ? 0u:kStop;
	next.graphics=read(0x2229c);
	next.status=read(0x22234);
	next.ring={read(0x22038),read(0x22034),read(0x22030),read(0x2203c)};
	next.entry=fImage.entry;
	next.entryMask=read(0x22098);
	const bool cold=next.entry.epoch!=0;
	if (next.graphics==UINT32_MAX || next.status==UINT32_MAX || !next.ring.disabledEmpty()
		|| (cold ? !next.entry.matches(e,next.graphics,next.status,next.stop,next.ring)
			: !(next.graphics&8) || !(next.status&1)))
		return fImage.reject(O::Capture,O::Engine);
	next.hws=read(0x22080);
	next.cursor=read(0x223a0)&0xffff;
	if (cold) {
		next.coldSnapshot=next.cursor | (1u<<16) | ((next.status&1u)<<17)
			| (uint32_t(next.entryMask==UINT32_MAX)<<18);
		fImage.coldSnapshot=next.coldSnapshot;
	}
	if (next.hws&4095) return fImage.reject(O::Capture,O::Hws);
	if (!CsbCursor::capture(next.cursor,cold,next.status&1))
		return fImage.reject(O::Capture,O::Csb);
	for (unsigned i=0;i<16;++i) {
		next.sq[i]=read(0x22510+4*i);
		if (next.sq[i]==UINT32_MAX || (!(i&1) && (next.sq[i]&1)))
			return fImage.reject(O::Capture,O::Sq);
	}
	const RingRegisters again{read(0x22038),read(0x22034),read(0x22030),read(0x2203c)};
	if (!held(true) || next.graphics!=read(0x2229c) || next.status!=read(0x22234)
		|| !next.ring.same(again)) return fImage.reject(O::Capture,O::Engine);
	if (!next.matches(e,O::Capture,[this](uint32_t r){ return read(r); })) {
		fImage.fault=next.fault;
		return false;
	}
	if (cold && !adopt(next)) return fImage.reject(O::Activate,O::Engine);
	next.epoch=0;
	fImage=next;
	fImage.epoch=e;
	fPhase=O::Activate;
	return true;
}
// One masked GFX_MODE store on BCS0 only, with every present engine
// stopped. Do not retry an uncertain post, clear CTL, or switch back to
// Legacy. The provider keeps the idle Execlists engine until shutdown.
bool NativeEnginePark::adopt(BcsOriginal& image)
{
	using O=BcsOriginal;
	constexpr uint32_t reg=0x2229c,enable=8;
	volatile uint32_t *mode=nullptr,*mask=nullptr,*csb=nullptr;
	for (unsigned i=0;i<fCount;++i) {
		const Page& p=fPages[i];
		unsigned index=0;
		if (p.area>=0 && p.words && p.writable
			&& nativeMmioDwordIndex(p.offset,reg,B_PAGE_SIZE,index)) {
			mode=p.words+index;
			if (nativeMmioDwordIndex(p.offset,0x22098,B_PAGE_SIZE,index)) mask=p.words+index;
			if (nativeMmioDwordIndex(p.offset,0x223a0,B_PAGE_SIZE,index)) csb=p.words+index;
		}
	}
	ParkWait wait{fClock};
	if (!mode || !mask || !csb || !wait.valid() || !held(true)) return false;
	const auto unchanged=[&] {
		const RingRegisters r{read(0x22038),read(0x22034),read(0x22030),read(0x2203c)};
		if (!image.ring.same(r)) { fImage.switchFailure=O::Ring; return false; }
		if (!image.matches(fEpoch,O::Activate,[this](uint32_t off){ return read(off); })) {
			fImage.fault=image.fault;
			fImage.switchFailure=O::Preimage;
			return false;
		}
		return quiescent(0,true);
	};
	// system_time and held() may observe revocation. Sample both
	// before the final work permission. Only UC reads follow it.
	if (!wait.sample() || !held(true)) return false;
	if (!fAdmit || !fAdmit(fEpoch)) { fImage.switchFailure=O::Revoked; return false; }
	const auto neighbours=[&] {
		for (unsigned i=1;i<5;++i)
			if ((fPresent&(1u<<i)) && !quiescent(i,true)) return false;
		return true;
	};
	if (!neighbours() || !unchanged() || read(reg)!=image.graphics
		|| read(0x22234)!=image.status || *mask!=image.entryMask) return false;
	// Gen12 BCS_HWSTAM (not a masked-write register). Block interrupts
	// from writing the inherited HWSP before enabling Execlists. All
	// ones is a valid mask, corroborated by adjacent live UC reads.
	fImage.adoption=O::Issued;
	fImage.entryMask=image.entryMask;
	if (image.entryMask!=UINT32_MAX) *mask=UINT32_MAX;
	if (*mask!=UINT32_MAX || read(reg)!=image.graphics || !neighbours() || !unchanged()
		|| read(0x22234)!=image.status || *mask!=UINT32_MAX) {
		fLost=true;
		fImage.switchFailure=O::Preimage;
		return fImage.reject(O::Activate,O::Hws);
	}
	*mode=(enable<<16)|enable;
	const uint32_t post=*mode;
	if (post==UINT32_MAX || !(post&enable)) {
		fImage.switchFailure=O::NoAck;
		fLost=true;
		return false;
	}
	image.adoption=O::Confirmed;
	image.graphics|=enable;
	// An EQ that was undefined/zero in Legacy must now be *invalid*
	// (bit 0 set). No other new status bits are accepted.
	image.status|=1;
	for (unsigned i=0;i<kPolls;++i) {
		if (!wait.sample() || !safe()) break;
		if (*mask!=UINT32_MAX) {
			fImage.switchFailure=O::Preimage;
			fLost=true;
			return fImage.reject(O::Activate,O::Hws);
		}
		if (read(reg)!=image.graphics) { fImage.switchFailure=O::NoAck; break; }
		fImage.switchFailure=O::Status;
		if (!unchanged() || !held(true)) break;
		const auto eq=read(0x22234);
		if (eq==image.status) {
			// Exclusive cold adoption only. The firmware cursor was
			// sampled before GFX_MODE and is still unchanged. Initialize
			// the owner's baseline while all engines remain stopped.
			const auto ready=[&] {
				if (!wait.sample()) { fImage.switchFailure=O::Expired; return false; }
				if (!held(true)) return false;
				if (!fAdmit(fEpoch)) { fImage.switchFailure=O::Revoked; return false; }
				if (!neighbours() || !unchanged()) return false;
				if (read(reg)!=image.graphics) { fImage.switchFailure=O::NoAck; return false; }
				if (read(0x22234)!=eq) return false;
				const auto maskPost=*mask;
				if (maskPost!=UINT32_MAX || (*csb&0xffff)!=image.cursor) {
					fImage.switchFailure=O::Preimage;
					return fImage.reject(O::Activate,maskPost!=UINT32_MAX ? O::Hws:O::Csb);
				}
				return true;
			};
			if (!ready()) break;
			*csb=CsbCursor::command;
			const uint32_t seed=*csb&0xffff;
			fImage.cursor=seed;
			fImage.coldSnapshot|=O::seedSample;
			if (!CsbCursor::seeded(seed,image.cursor)) {
				fImage.switchFailure=O::Preimage;
				fLost=true;
				return fImage.reject(O::Activate,O::Csb);
			}
			image.cursor=seed;
			image.coldSnapshot|=O::seedSample;
			if (!ready()) break;
			return true;
		}
		if (eq!=image.entry.status || i+1==kPolls) break;
		snooze(kDelayUs);
	}
	fLost=true;
	return false;
}
bool NativeEnginePark::sealReturn(uint64_t e)
{
	fPhase=BcsOriginal::Vtd;
	if (!e || e!=fEpoch || fSealed || !fRetired.valid(e) || fOriginalMode
		|| !held(true) || !original()) return false;
	fSealed=true;
	return held(true);
}
bool NativeEnginePark::quiescent(unsigned i,bool stopped) const
{
	const auto b=kEngines[i].base;
	if (!ack(read(kEngines[i].ack),true)) return false;
	const BcsDeviceState state{read(b+0x234),read(b+0x29c),read(b+0x9c),
		read(b+0x3c),read(b+0xb0),read(b+0xb8)};
	const RingRegisters ring{read(b+0x38),read(b+0x34),read(b+0x30),state.ringCtl};
	// A second independent sample is mandatory even on a previously
	// stopped engine. Only the exact retired BCS0 may retain VALID.
	const BcsDeviceState next{read(b+0x234),read(b+0x29c),read(b+0x9c),
		read(b+0x3c),read(b+0xb0),read(b+0xb8)};
	const RingRegisters other{read(b+0x38),read(b+0x34),read(b+0x30),next.ringCtl};
	if (!state.same(next) || !ring.same(other) || !state.inactive()
		|| (stopped && !(state.miMode&kStop))) return false;
	if (!i && fImage.adoption>=BcsOriginal::Confirmed && read(0x22098)!=UINT32_MAX)
		return fImage.reject(fPhase,BcsOriginal::Hws);
	if (i==0 && fRetired.epoch)
		return (!fSealed || original()) && fRetired.valid(fEpoch)
			&& fRetired.matches(state,ring,fOriginalMode);
	if (!i && fImage.epoch && (!original() || !fImage.ring.same(ring)
		|| state.graphicsMode!=fImage.graphics || state.elsq!=fImage.status))
		return fImage.reject(fPhase,BcsOriginal::Engine);
	return ring.disabledEmpty();
}
bool NativeEnginePark::stop(unsigned i,bool set)
{
	const auto reg=kEngines[i].base+0x9c;
	if (!safe() || !quiescent(i,!set)) return false;
	const uint32_t before=read(reg);
	if (before==UINT32_MAX) return false;
	if (set && !i && fImage.epoch) {
		const auto expected=fRetired.epoch && !fOriginalMode ? 0u:fImage.stop;
		if ((before&kStop)!=expected) {
			fLost=true;
			return fImage.reject(fPhase,BcsOriginal::Stop);
		}
	}
	if (set && (before&kStop)) {
		// During the first return, STOP must be acquired here. It was
		// necessarily clear while the owner was executing this context.
		if (!i && fRetired.epoch && !fOriginalMode) return false;
		return quiescent(i,true);
	} // preserve existing STOP
	ParkWait wait{fClock};
	if (!wait.valid()) return false;
	// The clock read may itself be the first boundary to expose drift.
	// Keep every STOP we still own if BCS0 has lost its preimage.
	if (!set && fImage.epoch && (!quiescent(0,true) || read(reg)!=before || !(before&kStop)))
		return fImage.reject(fPhase,BcsOriginal::Stop);
	if (set) fStop|=1u<<i;
	if (!write(reg,(kStop<<16)|(set?kStop:0))) return false;
	for (unsigned poll=0;poll<kPolls;++poll) {
		if (!wait.sample() || !safe()) break;
		const auto mode=read(reg);
		if (mode==UINT32_MAX) return false;
		if ((mode&kIdle) && bool(mode&kStop)==set) {
			if (read(reg)!=mode || !quiescent(i,set) || !wait.sample()) return false;
			if (!set) fStop&=~(1u<<i);
			return true;
		}
		if (poll+1<kPolls) snooze(kDelayUs);
	}
	return false;
}

bool NativeEnginePark::begin(const NativeScanoutInfo& scan,uint64_t epoch,bool (*owner)(uint64_t),
	n150_platform_status& status,const BcsReturn* retired)
{
	const auto bar=scan.bar0;
	if (fCount || fLost || !owner || !epoch || !owner(epoch)
		|| (fImage.epoch && epoch!=fImage.epoch)) return false;
	if (retired) {
		if (fRetired.epoch || !retired->valid(epoch) || !fImage.sameEpoch(epoch,fPhase)
			|| retired->oldGraphics!=(fImage.graphics&8) || retired->graphics!=fImage.graphics
			|| retired->oldStop!=fImage.stop || !retired->before.same(fImage.ring)) return false;
		fRetired=*retired;
	} else if (fRetired.epoch && (epoch!=fRetired.epoch || !fOriginalMode))
		return false;
	fHeld=owner; fEpoch=epoch; status.phase=N150_GT;
	// A failed acquisition before STOP can be rolled back: finish() reverses
	// any media wake requests already completed, then removes only mappings.
	// Once a request/STOP becomes uncertain fLost prevents this cleanup.
	const auto fail=[this]() { (void)finish(); return false; };
	// 0xD84/0xD50/0xD58/0xD70 are in BAR page zero (0x0000-0x0fff),
	// not page 0xD000. The separate 0x130044 acknowledgement is on 0x130000.
	if (!map(bar,0,false) || !map(bar,0x130000,false) || !map(bar,0x9000,false)
		|| !map(bar,0xc000,false) || !map(bar,0xa000,true)
		|| !ack(read(0x130044),true) || !ack(read(0xd84),true)) return fail();
	fFuse={read(0x913c),read(0x9140)};
	Topology46d4 topo{};
	if (!topology46d4(uint16_t(scan.pciIdentity>>16),uint16_t(scan.pciSubsystem),
		uint16_t(scan.pciSubsystem>>16),scan.revision,epoch,fFuse,
		{read(0x913c),read(0x9140)},topo) || !topo.canStageRcs()
		|| !topo.vcsPresent(0)) return fail();
	fPresent=7u|(topo.vcsPresent(2)?8u:0)|(topo.vecsPhysical?16u:0);
	status.engines=fPresent;
	status.phase=N150_GUC;
	if (!safe()) return fail();
	for (unsigned i=0;i<5;++i) {
		if (!(fPresent&(1u<<i))) continue;
		status.failedEngine=i+1;
		if (!map(bar,kEngines[i].base,true)) return fail();
		if (i>=2) {
			status.phase=N150_MEDIA_WAKE;
			if (!ack(read(kEngines[i].ack),false)) return fail();
			if (!wake(i,true)) {
				// No uncertain request when admission failed before the store.
				if (!(fWake&(1u<<i))) return fail();
				fLost=true;
				return false;
			}
		}
		status.phase=N150_PARK;
		if (!safe() || !quiescent(i,false)) {
			// A media wake was already issued. Without a fresh idle proof,
			// do not drop its request or unmap the corresponding control pages.
			if (i>=2 && (fWake&(1u<<i))) { fLost=true; return false; }
			return fail();
		}
	}
	for (unsigned i=0;i<5;++i) {
		if (!(fPresent&(1u<<i))) continue;
		status.failedEngine=i+1;
		if (!stop(i,true)) {
			if (!(fStop&(1u<<i))) return fail();
			fLost=true;
			return false;
		}
	}
	fArmed=true;
	status.failedEngine=0;
	if (!held(true)) { fLost=true; return false; }
	status.parked=1;
	status.phase=N150_PARKED;
	return true;
}
bool NativeEnginePark::held(bool includeCopy) const
{
	if (!fArmed || !safe()) return false;
	for (unsigned i=includeCopy?0:1;i<5;++i)
		if ((fPresent&(1u<<i)) && !quiescent(i,true)) return false;
	return safe();
}
bool NativeEnginePark::finish()
{
	if (fLost || (fArmed && !held(true))) return false;
	const bool verifyStop=fArmed && fImage.epoch;
	if (verifyStop && fPhase==BcsOriginal::Vtd) fPhase=BcsOriginal::Resume;
	if (fArmed && fRetired.epoch && !fOriginalMode) {
		if (!fSealed) { fLost=true; return false; }
		// Neither CTL outcome authorizes a return to Legacy. oldGraphics
		// is the adopted working baseline, not the pre-adoption sample.
		if (fRetired.oldGraphics!=8) { fLost=true; return false; }
		fOriginalMode=true;
		if (!held(true)) { fLost=true; return false; }
		if (fRetired.oldStop) fStop&=~1u;
	}
	fArmed=false;
	for (unsigned i=5;i-->0;)
		if ((fStop&(1u<<i)) && !stop(i,false)) {
			if (verifyStop) fImage.reject(fPhase,BcsOriginal::Stop);
			fLost=true;
			return false;
		}
	for (unsigned n=5;n>2;--n) {
		const unsigned i=n-1;
		if ((fWake&(1u<<i)) && (!quiescent(i,false) || !wake(i,false))) {
			fLost=true;
			return false;
		}
	}
	if (verifyStop && (!safe() || !quiescent(0,fImage.stop!=0)
		|| (read(0x2209c)&kStop)!=fImage.stop)) {
		fImage.reject(fPhase,BcsOriginal::Stop);
		fLost=true;
		return false;
	}
	while (fCount) {
		if (delete_area(fPages[fCount-1].area)!=B_OK) return false;
		--fCount;
	}
	if (verifyStop && fSealed && fOriginalMode && fImage.adoption==BcsOriginal::Confirmed)
		fImage.adoption=(fRetired.after.ctl&1) ? BcsOriginal::Closed1:BcsOriginal::Closed0;
	fHeld=nullptr; fEpoch=0; fPresent=0;
	return true;
}
}
