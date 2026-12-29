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
#ifdef N150_DESKTOP_SESSION
			if (fPause.retired.epoch && value==(kStop<<16)
				&& (!quiescent(0,true) || !powerState())) return false;
#endif
			fPages[i].words[index]=value;
			return true;
		}
	return false;
}
bool NativeEnginePark::safe() const
{
	return !fLost && fHeld && fHeld(fEpoch) && powerState();
}
// This final gate runs after the last callback, right up to a UC store.
bool NativeEnginePark::peersStopped() const
{
	if (!powerState()) return false;
	for (unsigned i=1;i<5;++i) {
		if (!(fPresent&(1u<<i))) continue;
		if ((i>=2 && !ack(read(kEngines[i].ack),true)) || !quiescent(i,true)) return false;
	}
	return true;
}
bool NativeEnginePark::powerState() const
{
	if (fLost || gKernelShutdown
		|| !ack(read(0x130044),true) || !ack(read(0xd84),true)) return false;
	// Gen12LP GEN12_RING_FAULT_REG is on the read-only GT page. No
	// clearing of inherited or new faults, including during recovery.
	const auto step=fGtPhase==GtFault::Park ? fImage.gt.returnStep:fGtPhase;
	const bool gt=fImage.gt.observe(step,read(GtFault::reg));
	// The initial cache park precedes the client BAR and activation.
	// Sample both witnesses even if the other faults in the same interval.
	const bool ctl=!fBcsMapped || resetState(step);
	if (!gt || !ctl) return false;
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
	next.gt=fImage.gt;
	next.ctl=fImage.ctl;
	next.epoch=0;
	fImage=next;
	fImage.epoch=e;
	fPhase=O::Activate;
	fGtPhase=GtFault::Bind;
	return true;
}
// Only under live forcewake and a mapped BCS0 page. Advance ownership
// at *each* observation, before consulting time or another callback.
// The right to clear bit 0 is lost as soon as it is observed deasserted.
bool NativeEnginePark::resetState(GtFault::Phase step) const
{
	auto& guard=fImage.ctl;
	const auto value=read(ResetGuard::reg);
	if (!guard.observe(step,value,fOwnsRequest)) return false;
	if (!(value&1u)) fOwnsRequest=false;
	if (value&2u) fAwaitReady=false;
	if ((value&3u)==1 && !fAwaitReady && !fClearing)
		return guard.reject(step,ResetGuard::Unstable,value);
	const auto domain=read(ResetGuard::domain);
	if (!domain) { fDomainPending=false; return true; }
	return (fDomainPending && domain==4)
		|| guard.reject(step,ResetGuard::Domain,domain);
}
bool NativeEnginePark::resetIdle() const
{
	const auto msg=read(0x800c);
	return resetState(fGtPhase) && !fOwnsRequest && msg!=UINT32_MAX
		&& !(msg&(msg>>16)&0x3e00);
}
// 46D4 BCS0 only, before any private translation. Linux i915
// Wa_22011802037, gen8_engine_reset_prepare(), gen6_hw_domain_reset().
// No global GT reset, ring enable, or retry of an uncertain store.
bool NativeEnginePark::resetCopy(BcsOriginal& image,uint64_t startTime)
{
	using O=BcsOriginal;
	constexpr uint32_t gfx=0x2229c,mi=0x2209c,ctl=0x220d0,gdrst=0x941c;
	constexpr uint32_t prefetch=0x400,blt=4;
	ParkWait wait{fClock,startTime};
	const auto phase=[&](uint32_t n) {
		fGtPhase=n<4 ? GtFault::Handshake : n==4 ? GtFault::Round1
			: n==5 ? GtFault::Round2 : GtFault::Stabilize;
		image.coldSnapshot=(image.coldSnapshot&0xfffff)|(n<<20);
		fImage.coldSnapshot=image.coldSnapshot;
	};
	const auto powered=[&] { return safe() && peersStopped(); };
	const auto permit=[&] {
		if (!wait.sample()) { fImage.switchFailure=O::Expired; return false; }
		if (!powered()) return false;
		if (!wait.sample()) { fImage.switchFailure=O::Expired; return false; }
		if (!fAdmit(fEpoch)) { fImage.switchFailure=O::Revoked; return false; }
		return peersStopped();
	};
	const auto quiet=[&] {
		const uint32_t msg=read(0x800c);
		return msg!=UINT32_MAX && !(msg&(msg>>16)&0x3e00);
	};
	const auto unmodified=[&](bool stopped=true) {
		const RingRegisters r{read(0x22038),read(0x22034),read(0x22030),read(0x2203c)};
		if (!image.ring.same(r)) { fImage.switchFailure=O::Ring; return false; }
		if (!image.matches(fEpoch,O::Activate,[this](uint32_t off){ return read(off); })) {
			fImage.switchFailure=O::Preimage;
			fImage.fault=image.fault;
			return false;
		}
		if (read(0x22098)!=image.entryMask) {
			fImage.switchFailure=O::Preimage;
			return fImage.reject(O::Activate,O::Hws);
		}
		return quiescent(0,stopped) && read(0x22234)==image.status;
	};
	// Once REQUEST has been observed clear, no later observation may
	// restore our ownership. Never clear another actor's request.
	auto& guard=fImage.ctl;
	const auto stable=[&](uint32_t bits) {
		if (!resetState(fGtPhase)) return false;
		return (guard.raw&7)==bits || guard.reject(fGtPhase,ResetGuard::Unstable,guard.raw);
	};
	const auto poll=[&](uint32_t reg,uint32_t mask,uint32_t expected,unsigned us) {
		const auto start=fClock.last();
		for (unsigned i=0;i<kPolls;++i) {
			if (!powered()) return false;
			// powered() includes a checked CTL read. Never use a second
			// unclassified read as the basis for cancellation.
			const uint32_t v=reg==ctl ? guard.raw:read(reg);
			if (reg==gdrst && v && (!fDomainPending || v!=blt))
				return guard.reject(fGtPhase,ResetGuard::Domain,v);
			if (v==UINT32_MAX) return false;
			if (reg==gdrst && !v) fDomainPending=false;
			if (reg==ctl && expected==2 && (v&2)) fAwaitReady=false;
			const bool timely=wait.sample() && fClock.last()-start<us;
			// Observe again immediately after the clock callback, including
			// the completion of BOTH GDRST rounds and deadline crossings.
			if (!powerState()) return false;
			if (!timely) {
				if (reg==gdrst && fDomainPending)
					guard.reject(fGtPhase,ResetGuard::Domain,blt);
				fImage.switchFailure=O::Expired;
				return false;
			}
			if ((v&mask)==expected) {
				if (reg==ctl && (guard.raw&mask)!=expected)
					return guard.reject(fGtPhase,ResetGuard::Unstable,guard.raw);
				return true;
			}
			snooze(kDelayUs);
		}
		if (reg==gdrst && fDomainPending)
			guard.reject(fGtPhase,ResetGuard::Domain,blt);
		fImage.switchFailure=O::Expired;
		return false;
	};
	// Resolve exactly the four UC destinations in the owner's private mappings.
	volatile uint32_t *mode=nullptr,*stop=nullptr,*request=nullptr,*domain=nullptr;
	for (unsigned i=0;i<fCount;++i) {
		const Page& p=fPages[i];
		if (p.area<0 || !p.words || !p.writable) continue;
		unsigned at=0;
		if (nativeMmioDwordIndex(p.offset,gfx,B_PAGE_SIZE,at)) mode=p.words+at;
		if (nativeMmioDwordIndex(p.offset,mi,B_PAGE_SIZE,at)) stop=p.words+at;
		if (nativeMmioDwordIndex(p.offset,ctl,B_PAGE_SIZE,at)) request=p.words+at;
		if (nativeMmioDwordIndex(p.offset,gdrst,B_PAGE_SIZE,at)) domain=p.words+at;
	}
	phase(1);
	if (!mode || !stop || !request || !domain || !permit()
		|| !unmodified() || *mode!=image.graphics || !resetIdle()) return false;
	fImage.adoption=O::Issued;
	fImage.switchFailure=O::Status;
	phase(2);
	if (!(image.graphics&prefetch)) *mode=(prefetch<<16)|prefetch;
	const auto halted=image.graphics|prefetch;
	if (!poll(gfx,UINT32_MAX,halted,1000) || !permit() || !unmodified()
		|| *mode!=halted || !resetIdle()) return false;
	phase(3);
	// READY is the acknowledgement. Never take over a pending request.
	if (!resetIdle()) return false;
	fOwnsRequest=!(guard.raw&2);
	fAwaitReady=fOwnsRequest;
	if (fOwnsRequest) *request=0x10001;
	if (!poll(ctl,6,2,700)) {
		// Cancel only our still-pending, unambiguous timed-out handshake.
		// No GDRST was posted. Keep the primary failure and quarantine.
		const auto first=fImage.switchFailure;
		const auto last=guard.raw;
		if (fAwaitReady && fOwnsRequest && first==O::Expired && permit()
			&& quiet() && unmodified() && *mode==halted && stable(1) && fOwnsRequest) {
			fClearing=true;
			*request=0x10000;
			(void)poll(ctl,5,0,700);
		}
		if (first==O::Expired) guard.reject(fGtPhase,ResetGuard::Unstable,last);
		fImage.switchFailure=first;
		return false;
	}
	const auto resetImage=[&](bool pin) {
		// A fully cleared tuple is a possible domain reset result.
		// A disabled but different ring or a partially replaced SQ
		// is not. Do not mask an intermediate change with reset #2.
		const RingRegisters first{read(0x22038),read(0x22034),read(0x22030),read(0x2203c)};
		const auto gfx1=*mode,eq=read(0x22234),hws=read(0x22080);
		const auto ptr=read(0x223a0)&0xffff,mask=read(0x22098);
		if (!quiescent(0,false) || (!first.same(image.ring) && !first.same({}))
			|| ((gfx1&~prefetch) && (gfx1&~prefetch)!=(image.graphics&~prefetch))
			|| (eq!=image.status && eq!=0 && eq!=1)
			|| (hws && hws!=image.hws) || (mask && mask!=image.entryMask)
			|| (ptr && ptr!=0x7007 && ptr!=image.cursor)) return false;
		bool same=true,zero=true;
		for (unsigned i=0;i<16;++i) {
			const auto v=read(0x22510+4*i);
			same&=v==image.sq[i];
			zero&=!v;
		}
		if (!same && !zero) return false;
		for (unsigned i=0;i<16;++i)
			if (read(0x22510+4*i)!=(same ? image.sq[i]:0)) return false;
		if (!first.same({read(0x22038),read(0x22034),read(0x22030),read(0x2203c)})
			|| *mode!=gfx1 || read(0x22234)!=eq || read(0x22080)!=hws
			|| (read(0x223a0)&0xffff)!=ptr || read(0x22098)!=mask) return false;
		if (pin) {
			image.ring=first;
			image.graphics=gfx1;
			image.status=eq;
			image.hws=hws;
			image.entryMask=mask;
			image.cursor=ptr;
			if (zero) for (auto& word:image.sq) word=0;
		}
		return true;
	};
	// The single READY handshake covers both pre-MTL domain cycles.
	// Only the confirmed first reset may also have cleared READY.
	for (unsigned round=0;round<2;++round) {
		phase(4+round);
		if (!permit() || !quiet() || !resetState(fGtPhase)) return false;
		if (!round) {
			if (!unmodified() || *mode!=halted) return false;
		} else {
			if (!resetImage(false)) return false;
		}
		if (!resetState(fGtPhase)) return false;
		const auto bits=guard.raw&7;
		auto& obs=fImage.reset;
		(round ? obs.ctl2:obs.ctl1)=bits;
		obs.valid|=1u<<round;
		if (bits!=3 && bits!=2 && !(round && !bits))
			return guard.reject(fGtPhase,ResetGuard::Unstable,guard.raw);
		if (!quiet() || !stable(bits)) return false;
		fDomainPending=true;
		*domain=blt;
		if (!poll(gdrst,UINT32_MAX,0,2000) || fDomainPending
			|| !resetState(fGtPhase)) return false;
	}
	phase(6);
	const auto since=fClock.last();
	for (unsigned n=0;fClock.last()-since<50;++n) {
		if (n==128 || !wait.sample()) { fImage.switchFailure=O::Expired; return false; }
		if (!powerState()) return false;
		snooze(kDelayUs);
	}
	if (!permit() || !quiet() || !resetState(fGtPhase)) return false;
	const auto finalCtl=guard.raw&7;
	if (!stable(finalCtl)) return false;
	phase(7);
	if (fOwnsRequest) {
		fClearing=true;
		*request=0x10000;
	}
	if (!poll(ctl,5,0,700)) {
		if (fImage.switchFailure==O::Expired)
			guard.reject(fGtPhase,ResetGuard::Unstable,guard.raw);
		return false;
	}
	fClearing=false;
	if (!permit() || !resetIdle() || !quiescent(0,false)) return false;
	// Only confirmed reset may clear the inherited disabled objects.
	// Keep the firmware snapshot separate. Never adopt another nonzero
	// HWS, SQ, ring base or arbitrary cursor. Pin before reasserting STOP.
	phase(8);
	const auto cursor=read(0x223a0)&0xffff;
	fImage.reset.resetCsb=cursor;
	fImage.reset.valid|=4;
	if (cursor!=image.cursor && cursor!=0 && cursor!=0x7007) {
		fImage.switchFailure=O::Preimage;
		return fImage.reject(O::Activate,O::Csb);
	}
	if (!resetImage(true) || image.cursor!=cursor) return false;
	const auto now=image.graphics,eq=image.status;
	if (!permit() || !resetIdle() || *mode!=now || read(0x22234)!=eq
		|| !quiescent(0,false) || !unmodified(false)) return false;
	if (!(*stop&kStop)) *stop=(kStop<<16)|kStop;
	if (!poll(mi,kStop|kIdle,kStop|kIdle,1000) || !permit() || *mode!=now
		|| !resetIdle() || !unmodified()) return false;
	phase(9);
	fGtPhase=GtFault::Mode;
	return true;
}

// One masked GFX_MODE enable on BCS0 only, with every present engine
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
	const auto neighbours=[&] { return peersStopped() && resetIdle(); };
	if (!peersStopped() || !unchanged() || read(reg)!=image.graphics
		|| read(0x22234)!=image.status || *mask!=image.entryMask) return false;
	// Gen12 BCS_HWSTAM (not a masked-write register). Block interrupts
	// from writing the inherited HWSP before enabling Execlists. All
	// ones is a valid mask, corroborated by adjacent live UC reads.
	fFirmware=image;
	fImage.entryMask=image.entryMask;
	if (!resetCopy(image,wait.start)) {
		if (fImage.adoption==O::Issued) fLost=true;
		return false;
	}
	if (!wait.sample() || !held(true) || !fAdmit(fEpoch) || !neighbours() || !unchanged()
		|| read(reg)!=image.graphics || read(0x22234)!=image.status || *mask!=image.entryMask) {
		fLost=true;
		return false;
	}
	if (image.entryMask!=UINT32_MAX) *mask=UINT32_MAX;
	image.workingMask=*mask;
	fImage.reset.postMask=image.workingMask;
	fImage.reset.valid|=8;
	if (!O::masked(image.entryMask,image.workingMask) || read(reg)!=image.graphics
		|| !wait.sample() || !fAdmit(fEpoch) || !neighbours() || !unchanged()
		|| read(0x22234)!=image.status || *mask!=image.workingMask || read(reg)!=image.graphics) {
		fLost=true;
		if (fImage.gt.failed() || fImage.ctl.failed()) return false;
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
	const auto priorEq=image.status;
	image.status|=1;
	// Only the mode-change boundary can expose the wider reset pointer.
	// An entry 0xf00f is still rejected. Pin all bits before the first seed.
	if (!wait.sample() || !safe() || !neighbours()) { fLost=true; return false; }
	fGtPhase=GtFault::Seed;
	const auto resetPtr=image.cursor;
	const auto switched=*csb&0xffff;
	fImage.reset.modeCsb=switched;
	fImage.reset.valid|=16;
	if (switched!=image.cursor && switched!=0xf00f && switched!=0) {
		fLost=true;
		fImage.switchFailure=O::Preimage;
		return fImage.reject(O::Activate,O::Csb);
	}
	image.cursor=switched;
	for (unsigned i=0;i<kPolls;++i) {
		if (!wait.sample() || !safe()) break;
		if (*mask!=image.workingMask) {
			fImage.switchFailure=O::Preimage;
			fLost=true;
			return fImage.reject(O::Activate,O::Hws);
		}
		if (read(reg)!=image.graphics) { fImage.switchFailure=O::NoAck; break; }
		fImage.switchFailure=O::Status;
		const auto ptr=*csb&0xffff;
		if (ptr!=image.cursor) {
			fImage.reset.modeCsb=ptr;
			if (image.cursor!=resetPtr || (ptr!=0 && ptr!=0xf00f)) {
				fImage.switchFailure=O::Preimage;
				fLost=true;
				return fImage.reject(O::Activate,O::Csb);
			}
			image.cursor=ptr;
		}
		if (!unchanged() || !held(true)) break;
		const auto eq=read(0x22234);
		if (eq==image.status) {
			// Exclusive cold adoption only. The firmware cursor was
			// kept separately from the stopped post-mode sample. Initialize
			// the owner's baseline while all engines remain stopped.
			const auto ready=[&] {
				if (!wait.sample()) { fImage.switchFailure=O::Expired; return false; }
				if (!held(true)) return false;
				if (!fAdmit(fEpoch)) { fImage.switchFailure=O::Revoked; return false; }
				if (!neighbours() || !unchanged()) return false;
				if (read(reg)!=image.graphics) { fImage.switchFailure=O::NoAck; return false; }
				if (read(0x22234)!=eq) return false;
				const auto maskPost=*mask;
				if (maskPost!=image.workingMask || (*csb&0xffff)!=image.cursor) {
					fImage.switchFailure=O::Preimage;
					return fImage.reject(O::Activate,maskPost!=image.workingMask ? O::Hws:O::Csb);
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
			image.reset=fImage.reset;
			return true;
		}
		if ((eq && eq!=priorEq) || i+1==kPolls) break;
		snooze(kDelayUs);
	}
	fLost=true;
	return false;
}
bool NativeEnginePark::sealReturn(uint64_t e)
{
	fPhase=BcsOriginal::Vtd;
	fGtPhase=GtFault::Return;
	if (!e || e!=fEpoch || fSealed || !fRetired.valid(e) || fOriginalMode
		|| !held(true) || !original()) return false;
	fSealed=true;
	return held(true);
}
bool NativeEnginePark::quiescent(unsigned i,bool stopped,BcsDeviceState* video) const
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
	bool submitted=i==0 && fRetired.epoch;
#ifdef N150_DESKTOP_SESSION
	submitted=submitted || (i==0 && fPause.retired.epoch) || (i==2 && fVideo.epoch)
		|| (i==1 && fRender.epoch);
#endif
	if (!state.same(next) || !ring.same(other) || !state.inactive(submitted)
		|| (stopped && !(state.miMode&kStop))) return false;
	// Only the caller that also passed the full ring check may publish
	// this pair. Do not copy any address or borrow the hardware page.
	if (video && (i==1 || i==2) && stopped) *video=state;
#ifdef N150_DESKTOP_SESSION
	if (i==1 && fRender.epoch)
		return fRender.matches(fEpoch,[this](uint32_t r){return read(r);});
	if (i==2 && fVideo.epoch) {
		// EL_STATUS can retain an active-to-idle reason after the VD0
		// context was evicted. Never infer that proof from a live ring.
		if (!fVideo.valid(fEpoch) || state.elsq!=fVideo.status || !(state.graphicsMode&8)
			|| ring.ctl || ring.start!=fVideo.start || ring.head!=fVideo.tail
			|| ring.tail!=fVideo.tail || read(b+0x80) || (read(b+0x3a0)&0xffff)
			|| (read(b+0xd0)&5)) return false;
		for (unsigned j=0;j<16;++j) if (read(b+0x510+4*j)) return false;
		return true;
	}
	if (!i && fPause.retired.epoch)
		return !fImage.epoch && !fRetired.epoch
			&& fPause.retired.matches(state,ring,false)
			&& fPause.matches(fEpoch,[this](uint32_t r){return read(r);});
#endif
	if (!i && fImage.adoption>=BcsOriginal::Confirmed && read(0x22098)!=fImage.workingMask)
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
	fGtPhase=fPhase==BcsOriginal::Cache ? GtFault::Close
		: retired ? GtFault::Park : fPhase==BcsOriginal::Vtd ? GtFault::Return
		: GtFault::Capture;
	// A failed acquisition before STOP can be rolled back: finish() reverses
	// any media wake requests already completed, then removes only mappings.
	// Once a request/STOP becomes uncertain fLost prevents this cleanup.
	const auto fail=[this]() { (void)finish(); return false; };
	// 0xD84/0xD50/0xD58/0xD70 are in BAR page zero (0x0000-0x0fff),
	// not page 0xD000. The separate 0x130044 acknowledgement is on 0x130000.
	const bool cold=fImage.entry.epoch && !fSampled && !retired;
	if (!map(bar,0,false) || !map(bar,0x130000,false) || !map(bar,0x9000,cold)
		|| (cold && !map(bar,0x8000,false))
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
	if (!map(bar,kEngines[0].base,true)) return fail();
	fBcsMapped=true;
	if (!safe()) return fail();
	for (unsigned i=0;i<5;++i) {
		if (!(fPresent&(1u<<i))) continue;
		status.failedEngine=i+1;
		if (i && !map(bar,kEngines[i].base,true)) return fail();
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
#ifdef N150_DESKTOP_SESSION
bool NativeEnginePark::pause(const NativeScanoutInfo& scan,uint64_t epoch,
	bool (*owner)(uint64_t),const BcsPause& receipt)
{
	if (attempted() || fPause.retired.epoch || fImage.epoch || fRetired.epoch
		|| !receipt.retired.valid(epoch)) return false;
	n150_platform_status unused{};
	fPause=receipt;
	if (!begin(scan,epoch,owner,unused)) return false;
	// BCS0 was running with STOP clear. Only our own STOP may release it.
	return (fStop&1) && held(true);
}
bool NativeEnginePark::sampleRender(DmaRange bar,RenderPower& out)
{
	// ADL-N render forcewake is held by the BCS owner. The AUX page
	// is only sampled through a read-only UC mapping under all STOPs.
	if (!held(true) || !peersHeld(1) || !quiescent(1,true)) return false;
	if (!fAuxPage) {
		if (!map(bar,0x4000,false)) return false;
		fAuxPage=true;
	}
#ifdef N150_DESKTOP_RCS
	// CTC_MODE on the existing GT-wake page and RPM_CONFIG0 on page
	// zero. Sample inside the two existing ownership checks each time.
	// No extra wake request, mapping, configuration write or rate guess.
	const auto rate=fRateReported ? RcsClockSource{}:
		RcsClockSource::sample([this](uint32_t reg) { return read(reg); });
#endif
	const RenderPower observed{read(0x9134),read(0x9138),read(0x913c)};
	if (!observed.valid() || observed.dss!=fFuse.geometryDss || read(0x4208)
		|| !held(true) || read(0x4208) || read(0x9134)!=observed.eu
		|| read(0x9138)!=observed.slices || read(0x913c)!=observed.dss) return false;
#ifdef N150_DESKTOP_RCS
	// The two calls must belong to this pause. resume() clears
	// fRenderPower so an incomplete pair never survives a handoff.
	if (!fRateReported) {
		if (!fRenderPower.dss) fRcsClock=rate;
		else {
			fRateReported=true;
			dprintf("N150_RCS_RATE gen=%llu ctc0=%u rpm0=%u ctc1=%u rpm1=%u nominal_hz=%u\n",
				(unsigned long long)fEpoch,unsigned(fRcsClock.ctc),unsigned(fRcsClock.rpm),
				unsigned(rate.ctc),unsigned(rate.rpm),unsigned(fRcsClock.nominalHz(rate)));
			fRcsClock={};
		}
	}
#endif
	fRenderPower=out=observed;
	return true;
}
bool NativeEnginePark::peersHeld(unsigned index) const
{
	if ((index!=1 && index!=2) || !fPause.retired.epoch || !fArmed
		|| !(fStop&1) || !(fPresent&(1u<<index)) || !safe()
		|| (index==2 && !(fWake&4))) return false;
	for (unsigned i=0;i<5;++i)
		if (i!=index && (fPresent&(1u<<i)) && !quiescent(i,true)) return false;
	if (fRenderPower.dss && (index!=1 || !fAuxPage || read(0x9134)!=fRenderPower.eu
		|| read(0x9138)!=fRenderPower.slices || read(0x913c)!=fRenderPower.dss)) return false;
	return safe() && ack(read(kEngines[index].ack),true);
}
#if defined(__HAIKU__) || defined(N150_TEST_VD0_OBSERVATIONS)
static void reportVd0(uint64_t e,unsigned phase,const BcsDeviceState& s,
	const n150_media::VcsParkReturn& proof)
{
	dprintf("N150_BCS_VD0_RING gen=%llu phase=%u mi=%08x gfx=%08x el=%08x ctl=%08x "
		"serial=%llu id=%u\n",(unsigned long long)e,phase,unsigned(s.miMode),
		unsigned(s.graphicsMode),unsigned(s.elsq),unsigned(s.ringCtl),
		(unsigned long long)proof.serial,unsigned(proof.id));
}
#endif
volatile uint32_t* NativeEnginePark::peer(unsigned index)
{
	BcsDeviceState video{};
	if (!peersHeld(index) || !quiescent(index,true,&video)) return nullptr;
	fVideoTurn=index==2;
#if defined(__HAIKU__) || defined(N150_TEST_VD0_OBSERVATIONS)
	if (fVideoTurn) reportVd0(fEpoch,0,video,fVideo);
	else if (index==1) dprintf("N150_RCS_ENTRY gen=%llu mi=%08x gfx=%08x el=%08x ctl=%08x\n",
		(unsigned long long)fEpoch,unsigned(video.miMode),unsigned(video.graphicsMode),
		unsigned(video.elsq),unsigned(video.ringCtl));
#endif
	for (unsigned i=0;i<fCount;++i)
		if (fPages[i].offset==kEngines[index].base && fPages[i].writable
			&& fPages[i].area>=0) return fPages[i].words;
	return nullptr;
}
bool NativeEnginePark::resume()
{
	BcsDeviceState video{};
	if (!fPause.retired.epoch || !(fStop&1) || !heldSnapshot(true,&video)
		|| (fAuxPage && (read(0x4208) || !held(true) || read(0x4208))) || !finish()) return false;
#if defined(__HAIKU__) || defined(N150_TEST_VD0_OBSERVATIONS)
	if (fVideoTurn) reportVd0(fPause.retired.epoch,1,video,fVideo);
#endif
	fVideoTurn=false;
	fAuxPage=false;
	fRenderPower={};
	fPause={};
	return true;
}
#endif
bool NativeEnginePark::held(bool includeCopy) const
{
	return heldSnapshot(includeCopy,nullptr);
}
bool NativeEnginePark::heldSnapshot(bool includeCopy,BcsDeviceState* video) const
{
	if (!fArmed || !safe()) return false;
	for (unsigned i=includeCopy?0:1;i<5;++i)
		if ((fPresent&(1u<<i)) && !quiescent(i,true,video)) return false;
	return safe();
}
bool NativeEnginePark::finish()
{
	if (fLost || (fArmed && !held(true))) return false;
	const bool verifyStop=fArmed && fImage.epoch;
	if (verifyStop && fPhase==BcsOriginal::Vtd) {
		fPhase=BcsOriginal::Resume;
		fGtPhase=GtFault::Return;
	}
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
#ifdef N150_DESKTOP_SESSION
	if (fPause.retired.epoch && fBcsMapped && (!safe() || !quiescent(0,false)
		|| (read(0x2209c)&kStop))) { fLost=true; return false; }
#endif
	while (fCount) {
		if (delete_area(fPages[fCount-1].area)!=B_OK) return false;
		if (fPages[fCount-1].offset==0x22000) fBcsMapped=false;
		--fCount;
	}
	if (verifyStop && fSealed && fOriginalMode && fImage.adoption==BcsOriginal::Confirmed)
		fImage.adoption=(fRetired.after.ctl&1) ? BcsOriginal::Closed1:BcsOriginal::Closed0;
	fHeld=nullptr; fEpoch=0; fPresent=0;
	return true;
}
}
