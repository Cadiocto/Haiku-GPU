// SPDX-License-Identifier: MIT
// Gen12LP aperture and invalidate format: Linux v6.6 i915 intel_ggtt.c,
// MIT. Posting-read retirement ordering cross-checked against the native
// N100 GART invalidation implementation at 9fc9d65, not a board qualification.
#include <KernelExport.h>
#include <PCI.h>
#include <kernel.h>
#include <vm/vm_page.h>
#include "NativeGpuMmio.h"
#include "DmaSession.h"
#include "ScanoutGgtt.h"

namespace n150_copy {
namespace {
constexpr unsigned kEngine=0x22000,kTlb=0x101008;
uint32_t cfg(void* v,unsigned off,unsigned size)
{
	return static_cast<pci_module_info*>(v)->read_pci_config(0,2,0,off,size);
}

bool exact(void* v)
{
	const uint32_t cmd=cfg(v,PCI_command,2);
	return cfg(v,0,4)==UINT32_C(0x46d48086) && cfg(v,0x2c,4)==UINT32_C(0x80391e50)
		&& cfg(v,8,1)==0 && cmd<0xffff
		&& (cmd&(PCI_command_memory|PCI_command_master))==(PCI_command_memory|PCI_command_master);
}

uint64_t bar(void* v)
{
	const uint32_t low=cfg(v,PCI_base_registers,4);
	if ((low & 15)!=4) return 0; // GTTMMADR is non-prefetchable, 64-bit
	return uint64_t(low & ~15U)|(uint64_t(cfg(v,PCI_base_registers+4,4))<<32);
}

bool mmioWindow(uint64_t base,uint64_t bytes)
{
	if (!base || !bytes || ((base|bytes)&4095) || base>=kVaLimit
		|| bytes>kVaLimit-base) return false;
	for (uint64_t i=0;i<bytes;i+=4096) {
		const auto* p=vm_lookup_page((base+i)/4096);
		if (p && p->State()!=PAGE_STATE_UNUSED) return false;
	}
	return true;
}

bool same(GgttSpan a,GgttSpan b) { return a.bytes==b.bytes && a.offset==b.offset; }
}

const char* GgttDiscovery::name() const
{
	switch (reason) {
		case GgttProbe::NotRun: return "not_run";
		case GgttProbe::Invalid: return "invalid";
		case GgttProbe::Bounds: return "bounds";
		case GgttProbe::OwnerLost: return "owner_lost";
		case GgttProbe::EngineUnavailableBefore: return "engine_unavailable_before";
		case GgttProbe::EngineChangingBefore: return "engine_changing_before";
		case GgttProbe::EngineBusyBefore: return "engine_busy_before";
		case GgttProbe::PteUnavailable: return "pte_unavailable";
		case GgttProbe::PteChanging: return "pte_changing";
		case GgttProbe::EngineUnavailableAfter: return "engine_unavailable_after";
		case GgttProbe::EngineChangingAfter: return "engine_changing_after";
		case GgttProbe::EngineBusyAfter: return "engine_busy_after";
		case GgttProbe::NoContext: return "no_context";
		case GgttProbe::NoExtras: return "no_extras";
		case GgttProbe::Ready: return "ready";
        case GgttProbe::Leased: return "leased";
	}
	return "invalid";
}

bool GgttDiscovery::sample(uint64_t a,uint64_t b,uint32_t& run,bool& clear)
{
	++checked;
	clear=false;
	if (a==UINT64_MAX || b==UINT64_MAX) {
		++unavailable;
		reason=GgttProbe::PteUnavailable;
		return false;
	}
	if (a!=b) {
		++unstable;
		reason=GgttProbe::PteChanging;
		return false;
	}
	if (a) {
		++occupied;
		if (!(a&1)) ++metadata;
		run=0;
	} else {
		clear=true;
		++zero;
		if (++run>longest) longest=run;
	}
	return true;
}

int32_t NativeGpuMmio::open(uint64_t epoch,GgttSpan allowed,bool allowColdMode)
{
	if (fClosing || fPci || fWatchArea>=0 || fDomainArea>=0 || fGucArea>=0 || fRegArea>=0 || fFlushArea>=0 || fPteArea>=0) return B_BUSY;
	if (!epoch || !fFence.enter || !fFence.leave || !fFence.heldAndPowered
		|| !fFence.exclusiveBcs0 || !ggttSpan(allowed) || !allowed.offset || ((allowed.offset|allowed.bytes)&4095)
		|| allowed.bytes>4096*kGpuPage || gKernelShutdown
		|| !fFence.heldAndPowered(fFence.cookie,epoch)) return B_NOT_ALLOWED;
	pci_module_info* pci=nullptr;
	const auto opened=get_module(B_PCI_MODULE_NAME,reinterpret_cast<module_info**>(&pci));
	if (opened!=B_OK) return opened;
	fPci=pci;
	fEpoch=epoch;
	fAllowed=allowed;
	const auto fail=[&](status_t r) {
		// stop() checks residual resources separately. Keep the primary
		// failure even if unwinding the partial open cannot finish.
		(void)close();
		return r;
	};
	fBar=bar(fPci);
	fGgc=cfg(fPci,0x50,2);
	if (!fBar || (fBar&(kGen12BarBytes-1)) || fBar>kVaLimit-kGen12BarBytes
		|| fGgc>=0xffff || !live()) return fail(B_BAD_DATA);
	bool found=false,complete=false;
	for (unsigned i=0;i<4096;++i) {
		pci_info p{};
		if (pci->get_nth_pci_info(i,&p)!=B_OK) { complete=true; break; }
		if (p.bus!=0 || p.device!=2 || p.function!=0) continue;
		if (found || (p.header_type & 0x7f) || p.u.h0.base_register_sizes[0]!=kGen12BarBytes
			|| p.u.h0.base_register_sizes[1]!=0
			|| p.u.h0.base_registers[0]!=(fBar&0xffffffffU)
			|| p.u.h0.base_registers[1]!=(fBar>>32)) return fail(B_BAD_DATA);
		found=true;
	}
	const unsigned ggms=(fGgc>>6)&3;
	const uint64_t end=(allowed.offset+allowed.bytes)/4096*8;
	const uint64_t begin=(allowed.offset/4096*8)&~UINT64_C(4095);
	const uint64_t bytes=((end+4095)&~UINT64_C(4095))-begin;
	fFirstPte=begin/8;
	if (!found || !complete || !ggms || end>(UINT64_C(1)<<(20+ggms)) || !bytes
		|| !mmioWindow(fBar+kGen12GttOffset+begin,bytes)
		|| !mmioWindow(fBar+kEngine,4096) || !mmioWindow(fBar+(kTlb&~4095U),4096))
		return fail(B_BAD_DATA);
	const auto map=[&](const char* n,uint64_t at,size_t size,void** cpu) {
		if (!live()) return area_id(B_NOT_ALLOWED);
		return map_physical_memory(n,at,size,B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,
			B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA,cpu);
	};
	// The cold candidate can only map through the sealed VM service
	// at prepare. Other clients retain their original explicit span.
	if (!fManaged) {
		fPteArea=map("n150 leased GGTT UC",fBar+kGen12GttOffset+begin,bytes,&fPtes);
		if (fPteArea<0) return fail(fPteArea);
		if (!fPtes) return fail(B_BAD_DATA);
		fMappedPteCount=bytes/sizeof(uint64_t);
	}
	fRegArea=map("n150 leased BCS0 UC",fBar+kEngine,4096,&fRegs);
	if (fRegArea<0) return fail(fRegArea);
	if (!fRegs) return fail(B_BAD_DATA);
	fFlushArea=map("n150 leased GGTT flush UC",fBar+(kTlb&~4095U),4096,&fFlush);
	if (fFlushArea<0) return fail(fFlushArea);
	if (!fFlush) return fail(B_BAD_DATA);
	// The production issuer supplies the shared image before open().
	// Discovery-only clients without an image cannot reach prepareEngine.
	if (fManaged && fImage) {
		if (fGucArea>=0 || !mmioWindow(fBar+0xc000,4096) || !live())
			return fail(B_BAD_DATA);
		fGucArea=map_physical_memory("n150 GuC status UC",fBar+0xc000,4096,
			B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&fGuc);
		if (fGucArea<0 || !fGuc) return fail(B_BAD_DATA);
		if (!live() || !mmioWindow(fBar+0x9000,4096)) return fail(B_BAD_DATA);
		fDomainArea=map_physical_memory("n150 GDRST status UC",fBar+0x9000,4096,
			B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&fDomain);
		if (fDomainArea<0 || !fDomain) return fail(B_BAD_DATA);
	}
	if (!live() || !fFence.exclusiveBcs0(fFence.cookie,epoch)) return fail(B_NOT_ALLOWED);
	BcsDeviceState state{};
	if (!engineState(state)) {
		if (fManaged) fSubmit.fail(Trace::Admission,Trace::Unreadable);
		return fail(B_NOT_ALLOWED);
	}
	if (fManaged) snapshot(state);
	if (!state.inactive() || (state.ringCtl&1)) {
		if (fManaged) fSubmit.fail(Trace::Admission,(state.ringCtl&1) ? Trace::RingValid
			: state.eir ? Trace::Eir : state.esr ? Trace::Esr : Trace::Engine);
		return fail(B_NOT_ALLOWED);
	}
	if (!state.execlistsIdle() && !allowColdMode)
		return fail(B_NOT_ALLOWED);
	// Opening the BARs is read-only. Do not clear STOP_RING or change
	// GFX_MODE here. The platform owns cold adoption under all-engine
	// STOP, before the VT-d switch.
	if (fManaged && !(state.graphicsMode&8)) {
		fLegacy={epoch,state.graphicsMode,state.elsq,state.miMode&0x100u,ring()};
		if (!fLegacy.ring.disabledEmpty() || !fLegacy.ring.same(ring())) {
			fSubmit.fail(Trace::Admission,Trace::Engine);
			return fail(B_NOT_ALLOWED);
		}
	}
	fAllowColdMode=allowColdMode;
	return B_OK;
}

bool NativeGpuMmio::live() const
{
	return !fClosing && fPci && fPciReleaseError==B_OK && fEpoch && (!gKernelShutdown || fRetiring)
		&& fFence.heldAndPowered(fFence.cookie,fEpoch)
		&& (!fProvider || fProvider->holds(fEpoch,fAllowed,fPlan))
		&& exact(fPci) && bar(fPci)==fBar && cfg(fPci,0x50,2)==fGgc;
}

bool NativeGpuMmio::ioHeld(void* c) { return static_cast<NativeGpuMmio*>(c)->live(); }
// The page-rounded mapping may include other owners' PTEs at both ends.
// Prove both the exact lease and the mapped capacity before pointer arithmetic.
bool NativeGpuMmio::pteIndex(uint64_t at,size_t count,uint64_t& index) const
{
	if (!fPtes || !count || (at&(kGpuPage-1)) || at<fAllowed.offset
		|| count>fAllowed.bytes/kGpuPage
		|| (at-fAllowed.offset)/kGpuPage>fAllowed.bytes/kGpuPage-count)
		return false;
	const uint64_t page=at/kGpuPage;
	if (page<fFirstPte || count>fMappedPteCount) return false;
	const uint64_t relative=page-fFirstPte;
	if (relative>fMappedPteCount-count) return false;
	index=relative;
	return true;
}
// Caller holds the existing device guard and a live mapping. Read the
// seven leased words as one bounded group, without walking the platform
// ownership chain for each word. This complements, never replaces, the
// exclusive writer contract. A later matching sample cannot repair a gap.
bool NativeGpuMmio::shadowIntact(const char* phase,PteState state)
{
	if (fMappingFault || !fReserved || fClosing) return false;
	const auto* view=static_cast<const volatile uint64_t*>(fPtes);
	for (unsigned i=0;i<7;++i) {
		const uint64_t at=i==0 ? fPlan.ring.offset : i==1 ? fPlan.hwsp.offset
			: i==2 ? fPlan.evidence.offset : fPlan.context.offset+(i-3)*kGpuPage;
		uint64_t index;
        // The contents of a slot never encode its transaction phase.
        const bool installed=fWritten&(1u<<i);
        if ((state==PteState::Installed && !installed)
            || (state==PteState::Cleared && installed)
            || (!installed && fStaged[i]!=fOriginal[i])
			|| !pteIndex(at,1,index) || view[index]!=fStaged[i]) {
			fMappingFault=phase;
			return false;
		}
	}
	return true;
}
bool NativeGpuMmio::stagedIntact(const char* phase)
{
	return fInstalled && !fRetiring && shadowIntact(phase,PteState::Installed);
}
bool NativeGpuMmio::pteSlot(uint64_t at,unsigned& slot) const
{
	// The seven roles are fixed by GgttReservation::install. A requested
	// encoding is not sufficient proof that this owner actually stored it.
	const auto& p=fPlan;
	if (at==p.ring.offset) slot=0;
	else if (at==p.hwsp.offset) slot=1;
	else if (at==p.evidence.offset) slot=2;
	else if (at>=p.context.offset && (at-p.context.offset)/kGpuPage<4)
		slot=3+unsigned((at-p.context.offset)/kGpuPage);
	else return false;
	return true;
}
bool NativeGpuMmio::ioRead(void* c,uint64_t at,uint64_t& value)
{
	auto& d=*static_cast<NativeGpuMmio*>(c);
	uint64_t index;
	if (d.fMappingFault || !d.pteIndex(at,1,index) || !d.live()) return false;
	value=static_cast<const volatile uint64_t*>(d.fPtes)[index];
	if (d.fReserved) {
		unsigned slot;
		if (!d.pteSlot(at,slot) || value!=d.fStaged[slot]) {
			d.fMappingFault=d.fRetiring ? "pte_restore":"pte_owner";
			return false;
		}
	}
	return value!=UINT64_MAX && d.live();
}
bool NativeGpuMmio::ioWrite(void* c,uint64_t at,uint64_t value)
{
	auto& d=*static_cast<NativeGpuMmio*>(c);
	uint64_t index;
	if (d.fMappingFault || !d.pteIndex(at,1,index) || !d.live()) return false;
	unsigned slot;
	if (!d.pteSlot(at,slot)) return false;
	const uint64_t expected=d.fStaged[slot];
    const bool installed=d.fWritten&(1u<<slot);
    if (d.fRetiring ? (!installed || value!=d.fOriginal[slot])
        : (installed || !(value&1) || expected!=d.fOriginal[slot])) return false;
    // The reservation has checked all seven original words and counted
	// this attempt. Track partial setup even before install() returns.
	d.fReserved=true;
	return d.guarded(d.fRetiring,[&] {
		// Reuse the pre-store read inside the guard. If the word changed
		// since GgttReservation checked it, never overwrite the new value.
		auto* word=static_cast<volatile uint64_t*>(d.fPtes)+index;
		const char* phase=d.fRetiring ? "pte_restore":"pte_owner";
		if (!d.live() || !d.shadowIntact(phase,PteState::Mixed)
			|| !d.pteReady()) return false;
		if (*word!=expected) {
			d.fMappingFault=phase;
			return false;
		}
		if (!d.gtClean(d.fGtPhase)) return false;
		*word=value;
		// Never infer a successful store from a matching value on a
		// later retry. The posted word needs a live readback now.
		if (!d.live() || *word!=value || !d.live()) {
			d.fMappingFault=phase;
			return false;
		}
		if (d.fRetiring && !d.pteReady()) return false;
		d.fStaged[slot]=value;
        if (d.fRetiring) d.fWritten&=~(1u<<slot);
        else {
			d.fWritten|=1u<<slot;
			++d.fSubmit.installed;
		}
		return d.gtClean(d.fGtPhase);
	});
}
bool NativeGpuMmio::ioInvalidate(void* c)
{
	auto& d=*static_cast<NativeGpuMmio*>(c);
	if (!d.fFlush || d.fMappingFault) return false;
	auto* p=static_cast<volatile uint32_t*>(d.fFlush)+(kTlb&4095U)/4;
	return d.guarded(d.fRetiring,[&] {
		if (!d.live() || !(d.fRetiring
			? d.shadowIntact("pte_restore",PteState::Cleared)
			: d.shadowIntact("pte_owner",PteState::Installed))) return false;
		if (d.fRetiring && !d.pteReady()) return false;
		// 46D4 uses aligned 64-bit UC GTTMMADR writes with automatic
		// GGTT invalidation. Every write has already been read back.
		// As on i915 Gen12 UC without GuC, avoid a legacy WB flush.
		if (d.fProvider && d.fProvider->neighbours) {
			__atomic_thread_fence(__ATOMIC_SEQ_CST);
			if (!d.fProvider->neighbours(d.fEpoch)) {
				d.fMappingFault=d.fRetiring ? "pte_restore":"pte_owner";
				return false;
			}
			return d.live() && d.gtClean(d.fGtPhase);
		}
		if (!d.gtClean(d.fGtPhase)) return false;
		*p=1;
		return *p!=UINT32_MAX && d.live();
	});
}

bool NativeGpuMmio::coldInactive(GgttDiscovery* report,bool after)
{
	const auto fail=[&](GgttProbe reason) {
		if (report) report->reason=reason;
		return false;
	};
	if (fClosing || !fEpoch || !fFence.exclusiveBcs0(fFence.cookie,fEpoch))
		return fail(GgttProbe::OwnerLost);
	if (fAttemptedExec) return fail(GgttProbe::Invalid);
	BcsDeviceState state{};
	bool lost=false;
	const auto observed=sampleEngine(state,lost);
	if (lost) return fail(GgttProbe::OwnerLost);
	if (observed==BcsMmioObservation::Unavailable)
		return fail(after ? GgttProbe::EngineUnavailableAfter : GgttProbe::EngineUnavailableBefore);
	if (observed==BcsMmioObservation::Changing)
		return fail(after ? GgttProbe::EngineChangingAfter : GgttProbe::EngineChangingBefore);
	if (fManaged) {
		const bool legacy=fSubmit.mode==Trace::Legacy;
		const bool switched=fImage && fImage->epoch==fEpoch
			&& fImage->adoption==BcsOriginal::Confirmed;
		const bool stable=legacy && !switched
			? fAllowColdMode && fImage && !fImage->epoch && report
				&& fLegacy.matches(fEpoch,state.graphicsMode,state.elsq,state.miMode&0x100,ring())
			: (state.graphicsMode&8) && legacy==switched;
		if (!stable) {
			fSubmit.fail(Trace::Admission,Trace::ModeChanged);
			return fail(after ? GgttProbe::EngineChangingAfter : GgttProbe::EngineChangingBefore);
		}
	}
	if (!state.inactive() || (state.ringCtl&1) || !(state.execlistsIdle() || fAllowColdMode)) {
		if (fManaged) fSubmit.fail(Trace::Admission,(state.ringCtl&1) ? Trace::RingValid:Trace::Engine);
		return fail(after ? GgttProbe::EngineBusyAfter : GgttProbe::EngineBusyBefore);
	}
	return true;
}

// Caller holds the power and epoch guard. Use UC reads from the client
// mapping, never a pointer to the platform's temporary register mapping.
bool NativeGpuMmio::preimage(BcsOriginal::Phase phase) const
{
	if (!fManaged) return true;
	if (!fImage || !fRegs) return false;
	const auto* b=static_cast<const volatile uint32_t*>(fRegs);
	return fImage->matches(fEpoch,phase,[b](uint32_t r){ return b[(r-kEngine)/4]; });
}

bool NativeGpuMmio::pteReady() const
{
	if (!fManaged) return true;
	if (fParkedReturn) {
		if (!fSqReturned || fHwsp.retained() || !returnStopped())
			return fImage && fImage->reject(BcsOriginal::Ggtt,BcsOriginal::Engine);
	} else {
		// Incomplete installation: no LOAD and no publication of a new
		// ring. The cold ring and binding must still belong to this epoch.
		BcsDeviceState state{};
		if (fLoadStore || fHwsp.retained() || !fImage || !firmwareIdle()
			|| !fFence.exclusiveBcs0(fFence.cookie,fEpoch)
			|| !engineState(state) || !state.execlistsIdle()
			|| state.graphicsMode!=fImage->graphics || state.elsq!=fImage->status
			|| !fImage->ring.same(ring()))
			return fImage && fImage->reject(fRetiring ? BcsOriginal::Ggtt:BcsOriginal::Bind,
				BcsOriginal::Engine);
	}
	return preimage(fRetiring ? BcsOriginal::Ggtt:BcsOriginal::Bind);
}

bool NativeGpuMmio::releaseReady(uint64_t e)
{
	fGtPhase=GtFault::Return;
	using O=BcsOriginal;
	BcsDeviceState state{};
	if (!fImage || e!=fEpoch || !live() || fReserved || fHwsp.retained()
		|| !fFence.exclusiveBcs0(fFence.cookie,e) || !engineState(state)
		|| (state.miMode&0x100)!=fImage->stop || !state.inactive(fParkedReturn && !fWithdrawn)
		|| (fParkedReturn ? !fReturn.matches(state,ring(),true)
			: state.graphicsMode!=fImage->graphics || state.elsq!=fImage->status
				|| !fImage->ring.same(ring())))
		return fImage && fImage->reject(O::Free,O::Engine);
	return preimage(O::Free) && gtClean(GtFault::Return);
}

bool NativeGpuMmio::prepareEngine()
{
	if (fManaged && fImage && fEpoch && fImage->epoch==fEpoch && fGtPhase==GtFault::Capture)
		fGtPhase=GtFault::Bind;
	if (fReserved || fHwsp.retained() || fGfxAttempted || fStopAttempted
		|| !coldInactive()) return false;
	if (!fManaged) return bcsIdle(this) || (fAllowColdMode && prepareColdMode());
	BcsDeviceState state{};
	if (fReturn.epoch || !engineState(state) || !state.inactive()) return false;
	if (!(state.graphicsMode&8) || !(state.elsq&1))
		return fSubmit.fail(Trace::Admission,Trace::Queue);
	// An old (even idle) HWS must not point into any page we
	// are about to replace. This check precedes the first GGTT write.
	if (!fImage || !fImage->sameEpoch(fEpoch,BcsOriginal::Bind)) return false;
	unsigned slot;
	if (pteSlot(fImage->hws,slot)) return fSubmit.fail(Trace::Admission,Trace::Hwsp);
	if (fGucArea<0 || !firmwareIdle()) return fSubmit.fail(Trace::Admission,Trace::Engine);
	if (!preimage(BcsOriginal::Bind) || state.graphicsMode!=fImage->graphics
		|| state.elsq!=fImage->status || (state.miMode&0x100)!=fImage->stop
		|| !fImage->ring.same(ring())) {
		if (fImage) fImage->reject(BcsOriginal::Bind,BcsOriginal::Engine);
		return fSubmit.fail(Trace::Admission,Trace::Binding);
	}
	// Read-only CSB interrupt mask, before any private PTE or HWSP.
	const auto* bcs=static_cast<const volatile uint32_t*>(fRegs);
	fCsbSamples.mask=bcs[0x218/4]&0xffff;
	if ((fCsbSamples.mask&0x83) || (bcs[0x218/4]&0xffff)!=fCsbSamples.mask)
		return fSubmit.fail(Trace::Admission,Trace::Csb);
	fEntryStatus=state.elsq;
	if (!saveSq()) return false;
	fReturn.before=ring();
	if (!fReturn.before.disabledEmpty() || !fReturn.before.same(ring())) return false;
	fReturn.oldGraphics=state.graphicsMode&8;
	fReturn.oldStop=state.miMode&0x100;
	if (!(bcsIdle(this) || (fAllowColdMode && prepareColdMode()))) return false;
	if (!engineState(state) || !state.execlistsIdle() || !fReturn.before.same(ring())
		|| fGfxAttempted!=(fReturn.oldGraphics==0) || fStopAttempted!=(fReturn.oldStop!=0))
		return false;
	fReturn.graphics=state.graphicsMode;
	return true;
}

bool NativeGpuMmio::searchTime()
{
	const uint64_t now=uint64_t(system_time());
	if (!now || now>INT64_MAX || now<fLast || now-fBegan>=400000
		|| (fTimeline && !fTimeline->observe(now))) {
		fLast=UINT64_MAX;
		return false;
	}
	fLast=now;
	return true;
}

// The one-shot search runs inside prepareGuarded. No retry on an
// inconclusive sample, ownership loss, mapping failure or timeout.
const char* NativeGpuMmio::chooseWindow(uint64_t e,GgttSpan& allowed,GgttSpan active,
	const GgttSpan* denied,size_t n,const GgttProvider* rights,bool (&clear)[4096],
	GgttDiscovery& stats,WindowTrace& t,GgttPlan& plan)
{
	const auto fail=[&](const char* skip,const char* cause) {
		if (t.tried<=1) t.skip=skip;
		t.reserve="denied";
		return cause;
	};
	if (!fManaged || fSearched || fProvider || fReserved || fPtes || fPteArea>=0
		|| !same(fAllowed,allowed) || !e || e!=fEpoch || !live())
		return fail("stale","stale_grant");
	fSearched=true;
	fReceipt.limit=unsigned(allowed.offset/kLeaseWindow);
	const auto prepareFloor=fLast;
	fLast=fBegan=uint64_t(system_time());
	GgttOffer o{};
	if (!fBegan || fBegan<prepareFloor || fBegan>uint64_t(INT64_MAX)-400000
		|| (fTimeline && !fTimeline->observe(fBegan)))
		return fail("deadline","search_deadline");
	o.until=fBegan+400000;
	const bool issued=rights && rights->offer && rights->map && rights->claim && rights->holds
		&& rights->offer(e,fBar,fGgc,allowed,active,o);
	if (o.allocation) {
		t.source="kernel";
		t.allocation=o.allocation;
		t.inventory=o.inventory;
		t.eligible=o.eligible;
        t.scan=o.scan;
		t.pages=o.serial ? 7:0;
	}
	if (!issued || !o.count) return fail("no_grant","no_grant");
	if (o.allocation) {
		// firstFit and the inventory unmap sampled system_time() after
		// fBegan. The next searchTime must not precede their last stamp.
		if (o.until!=fBegan+400000 || !o.remainingUs || o.remainingUs>400000)
			return fail("deadline","search_deadline");
		fLast=fBegan+400000-o.remainingUs;
	}
	if (!validOffer(o,e,allowed,active) || n>64 || (n && !denied))
		return fail("invalid","grant_invalid");
	for (size_t j=0;j<n;++j) if (!ggttSpan(denied[j]))
		return fail("invalid","grant_invalid");
	t.allowed=o.count;
	for (unsigned i=0;i<o.count;++i) {
		if (!searchTime()) return fail("deadline","search_deadline");
		if (!live()) return fail("stale","stale_grant");
		if (fPteArea>=0) {
			if (delete_area(fPteArea)!=B_OK) return fail("cleanup","unmap_failed");
			fPteArea=-1; fPtes=nullptr; fMappedPteCount=0;
		}
		const unsigned id=o.index[i];
		const uint64_t at=fBar+kGen12GttOffset+id*kGpuPage;
		const GgttSpan w{id*kLeaseWindow,kLeaseWindow};
		if (!i) t.first=id;
		++t.tried;
		stats={};
		auto& view=t.observations[t.ranges++];
		view.index=id;
		if (!mmioWindow(at,kGpuPage)) return fail("invalid","grant_bounds");
		if (o.allocation && (!rights->detach || !rights->neighbours)) return fail("invalid","grant_invalid");
		fDetach=rights->detach;
		fPteArea=rights->map(e,w,at,&fPtes);
		if (fPteArea<0 || !fPtes || (uintptr_t(fPtes)&7))
			return fail("map_failed","map_failed");
		fFirstPte=w.offset/kGpuPage;
		fMappedPteCount=512;
		fAllowed=allowed=w;
		if (!searchTime()) return fail("deadline","search_deadline");
		const bool stable=discover(e,w,clear,512,&stats);
		view.stats=stats;
		if (!stable) {
			if (fLast==UINT64_MAX) return fail("deadline","search_deadline");
			return fail(stats.reason==GgttProbe::PteChanging ? "unstable"
				: stats.reason==GgttProbe::PteUnavailable ? "unavailable"
				: stats.reason==GgttProbe::OwnerLost ? "stale":"engine","discover");
		}
		// Leave a guard at the end even if the whole page sampled clear.
		// Keep the raw counters unchanged for the selected/last window.
		if (o.allocation) {
			// The guard is counted by discovery only. Reconcile this
			// page with the grant before any PTE can be installed.
			const unsigned valid=stats.zero-unsigned(clear[511]);
            if (o.scan.replaced) stats.reason=GgttProbe::Leased;
            view.stats=stats;
            if (!stats.consistentGrant(id,o.inventory,o.eligible,o.scan)
                || o.scan.finalZero!=stats.zero || o.scan.guardZero!=unsigned(clear[511])
                || valid>o.scan.finalFree || o.scan.finalFree>valid+stats.metadata)
                return fail("stale","stale_grant");
		}
		clear[511]=false;
		// CopyJob independently plans using this very same intersection.
		// No other empty entry in the page is part of the issued extent.
		if (o.allocation) {
            bool all=true;
            const auto* cpu=static_cast<const volatile uint64_t*>(fPtes);
            for (unsigned j=0;j<7;++j) {
                const unsigned k=o.slots[j];
                if (clear[k]!=(o.original[j]==0) || cpu[k]!=o.original[j] || cpu[k]!=o.original[j])
                    all=false;
                fStaged[j]=fOriginal[j]=o.original[j];
            }
			for (unsigned j=0;j<512;++j) clear[j]=false;
			if (!all) return fail("stale","stale_grant");
			for (unsigned j=0;j<7;++j) clear[o.slots[j]]=true;
		}
		const bool found=planGgtt(w,active,denied,n,clear,512,plan);
		if (!searchTime()) return fail("deadline","search_deadline");
		if (!live()) return fail("stale","stale_grant");
		// Owner validation and claim can each wait for a kernel lock.
		if (!searchTime()) return fail("deadline","search_deadline");
		if (found) {
			if (!rights->claim(e,w,active,plan)) return fail("denied","claim_denied");
			// A late claim still belongs to this epoch. Report it for
			// normal close/retention, but never expose it to the broker.
			t.selected=id;
			t.reserve="held";
			if (!searchTime()) return "search_deadline";
			fPlan=plan;
			fProvider=rights;
			return nullptr;
		}
		if (!i) t.skip=stats.reason==GgttProbe::Ready ? "protected":stats.name();
	}
	// Preserve the original plan_ggtt refusal in CopyJob, including
	// preflight=ready. No claim means broker.stillOwned also refuses.
	return nullptr;
}
bool NativeGpuMmio::originals(uint64_t e)
{
	if (!fManaged || !fProvider || !e || e!=fEpoch || fReserved || !live()) return false;
    if (fProvider->neighbours && !fProvider->neighbours(e)) return false;
	const auto* cpu=static_cast<const volatile uint64_t*>(fPtes);
	for (unsigned i=0;i<7;++i) {
		const uint64_t at=i==0 ? fPlan.ring.offset : i==1 ? fPlan.hwsp.offset
			: i==2 ? fPlan.evidence.offset : fPlan.context.offset+(i-3)*kGpuPage;
		uint64_t index;
		if (fWritten || !pteIndex(at,1,index) || cpu[index]!=fOriginal[i] || cpu[index]!=fOriginal[i]) {
			fMappingFault="pte_original";
			return false;
		}
	}
	return live();
}

bool NativeGpuMmio::discover(uint64_t epoch,GgttSpan allowed,bool* clear,size_t count,
	GgttDiscovery* report)
{
	GgttDiscovery local{};
	auto& stats=report ? *report : local;
	stats={};
	if (!fPtes || !clear || !epoch || fReserved || fHwsp.retained() || fClosing) {
		stats.reason=GgttProbe::Invalid;
		return false;
	}
	if (epoch!=fEpoch) {
		stats.reason=GgttProbe::OwnerLost;
		return false;
	}
	uint64_t relative;
	if (!same(fAllowed,allowed) || count!=allowed.bytes/kGpuPage || count<7 || count>4096
		|| !pteIndex(allowed.offset,count,relative)) {
		stats.reason=GgttProbe::Bounds;
		return false;
	}
	if (!coldInactive(&stats,false)) return false;
	// Only entirely zero words are candidates. Read exactly the same two
	// samples per position as before, stopping on the first invalid word.
	const auto* first=static_cast<const volatile uint64_t*>(fPtes)+relative;
	uint32_t run=0;
	for (size_t i=0;i<count;) {
		if ((fManaged && !searchTime()) || !live()) {
			stats.reason=GgttProbe::OwnerLost;
			return false;
		}
		uint64_t block[32]{};
		const size_t n=count-i<32 ? count-i : 32;
		for (size_t j=0;j<n;++j) block[j]=first[i+j];
		for (size_t j=0;j<n;++j) {
			const auto b=block[j]==UINT64_MAX ? UINT64_MAX : first[i+j];
			if (!stats.sample(block[j],b,run,clear[i+j])) return false;
		}
		i+=n;
	}
	if (!coldInactive(&stats,true)) return false;
	// Discovery succeeded even when these raw slots cannot form a plan.
	// planGgtt still applies scanout and every protected span.
	stats.reason=stats.longest<4 ? GgttProbe::NoContext
		: stats.zero<7 ? GgttProbe::NoExtras : GgttProbe::Ready;
	return true;
}

GgttInstall NativeGpuMmio::reserve(const GgttPlan& plan,GgttSpan scanout,
	const GgttSpan* forbidden,size_t count,const uint64_t (&entries)[7])
{
	if (!fPtes || !fRegs || !fFlush || !live()) return GgttInstall::Refused;
	if (fReserved) return GgttInstall::CleanupRequired;
	if (!bcsIdle(this) || (fManaged && (!sameGgttPlan(fPlan,plan)
		|| !originals(fEpoch)))) return GgttInstall::Refused;
	fPlan=plan;
	const auto r=fReservation.installBcs(plan,scanout,forbidden,count,entries,
        fManaged && fProvider ? &fOriginal : nullptr);
	fReserved=r!=GgttInstall::Refused;
	fInstalled=r==GgttInstall::Installed;
	fWriteStep=0;
	if (fInstalled && !stagedIntact("pte_owner")) {
		fInstalled=false;
		return GgttInstall::CleanupRequired;
	}
	return r;
}

bool NativeGpuMmio::engineState(BcsDeviceState& out) const
{
	return observeEngine(out)==BcsMmioObservation::Stable;
}
BcsMmioObservation NativeGpuMmio::observeEngine(BcsDeviceState& out) const
{
	bool lost=false;
	return sampleEngine(out,lost);
}
BcsMmioObservation NativeGpuMmio::sampleEngine(BcsDeviceState& out,bool& lost) const
{
	if (!fRegs) return BcsMmioObservation::Unavailable;
	if (!live()) {
		lost=true;
		return BcsMmioObservation::Unavailable;
	}
	const auto* bcs=static_cast<const volatile uint32_t*>(fRegs);
	const auto read=[&]() -> BcsDeviceState {
		return {bcs[0x234/4],bcs[0x29c/4],bcs[0x09c/4],bcs[0x03c/4],
			bcs[0x0b0/4],bcs[0x0b8/4]};
	};
	if (!gtClean(fGtPhase)) return BcsMmioObservation::Unavailable;
	const auto a=read(),b=read();
	if (!gtClean(fGtPhase)) return BcsMmioObservation::Unavailable;
	if (!a.accessible() || !b.accessible()) return BcsMmioObservation::Unavailable;
	if (!live()) {
		lost=true;
		return BcsMmioObservation::Unavailable;
	}
	if (!gtClean(fGtPhase)) return BcsMmioObservation::Unavailable;
	if (!a.noFault() || !b.noFault()) {
		out=!a.noFault() ? a : b;
		return BcsMmioObservation::Stable;
	}
	if (!a.same(b)) return BcsMmioObservation::Changing;
	out=b;
	return BcsMmioObservation::Stable;
}
bool NativeGpuMmio::modeWrite(unsigned offset,uint32_t value,bool recovery)
{
	BcsDeviceState state{};
	if (!fFence.exclusiveBcs0(fFence.cookie,fEpoch)
		|| !engineState(state) || !state.inactive()) return false;
	const uint32_t mask=offset==0x29c ? 8 : offset==0x09c ? 0x100 : 0;
	if (!mask || (value&~mask)) return false;
	auto* regs=static_cast<volatile uint32_t*>(fRegs);
	return guarded(recovery,[&] {
		if (fManaged && (offset!=0x09c || !firmwareIdle() || !checkSq(Trace::Admission)
			|| !engineState(state) || !state.inactive() || !(state.graphicsMode&8)
			|| state.elsq!=fEntryStatus || !fReturn.before.same(ring()))) return false;
		if (fManaged && (!preimage(BcsOriginal::Bind) || !gtClean(fGtPhase))) return false;
		if (!recovery) (offset==0x29c ? fGfxAttempted : fStopAttempted)=true;
		regs[offset/4]=(mask<<16)|value;
		const uint32_t after=regs[offset/4]; // post and confirm exact masked bit
		return after!=UINT32_MAX && (after&mask)==value && live()
			&& fFence.exclusiveBcs0(fFence.cookie,fEpoch) && gtClean(fGtPhase);
	});
}
bool NativeGpuMmio::prepareColdMode()
{
	BcsDeviceState state{};
	if (!engineState(state) || !state.inactive() || (state.ringCtl&1)) return false;
	if (fManaged && !(state.graphicsMode&8)) return false;
	fOldGraphics=state.graphicsMode;
	fOldMi=state.miMode;
	if (!(fOldGraphics&8) && !modeWrite(0x29c,8,false)) return false;
	if ((fOldMi&0x100) && !modeWrite(0x09c,0,false)) return false;
	return engineState(state) && state.execlistsIdle();
}
bool NativeGpuMmio::restoreColdMode()
{
	if (fStopAttempted) {
		if (!modeWrite(0x09c,fOldMi&0x100,true)) return false;
		fStopAttempted=false;
	}
	if (fGfxAttempted) {
		if (!modeWrite(0x29c,fOldGraphics&8,true)) return false;
		fGfxAttempted=false;
	}
	return true;
}
void NativeGpuMmio::snapshot(const BcsDeviceState& s)
{
	fSubmit.sampled=1;
	fSubmit.idle=(s.miMode>>9)&1;
	fSubmit.stop=(s.miMode>>8)&1;
	if (!fSubmit.mode) {
		fSubmit.mode=(s.graphicsMode&8) ? Trace::Execlists : Trace::Legacy;
		fSubmit.initialStop=fSubmit.stop;
	}
}

// Gen12 PRM vol. 8, "Execlist Submission Queue". SQ entries are
// readable and persist after LOAD. A LOAD publishes *all eight* entries.
// Refuse a previous valid descriptor even if it would be overwritten.
bool NativeGpuMmio::saveSq()
{
	if (fSqSaved || !fRegs || !live()) return false;
	const auto* sq=static_cast<const volatile uint32_t*>(fRegs)+0x510/4;
	for (unsigned i=0;i<16;++i) {
		const auto v=sq[i];
		if (v==UINT32_MAX || (!(i&1) && (v&1)))
			return fSubmit.fail(Trace::Admission,Trace::SqBusy);
		if (!fImage || fImage->sq[i]!=v)
			return fImage && fImage->reject(BcsOriginal::Bind,BcsOriginal::Sq);
		fInitialSq[i]=fExpectedSq[i]=v;
	}
	fSqSaved=true;
	return checkSq(Trace::Admission);
}

bool NativeGpuMmio::checkSq(Trace::Stage where)
{
	if (!fSqSaved || !live()) return fSubmit.fail(where,Trace::Owner);
	return compareSq(where);
}
bool NativeGpuMmio::compareSq(Trace::Stage where)
{
	const auto* sq=static_cast<const volatile uint32_t*>(fRegs)+0x510/4;
	for (unsigned i=0;i<16;++i)
		if (sq[i]!=fExpectedSq[i]) {
			if (fImage && (where==Trace::Admission || where==Trace::Detach))
				fImage->reject(where==Trace::Detach ? BcsOriginal::Detach:BcsOriginal::Bind,
					BcsOriginal::Sq);
			return fSubmit.fail(where,Trace::SqChanged);
		}
	return true;
}

bool NativeGpuMmio::checkRing(Trace::Stage where,const RingRegisters& r,bool after)
{
	const auto& before=fReturn.before;
	const auto reject=[&](Trace::Reason why) {
		fSubmit.ring=2;
		return fSubmit.fail(where,why);
	};
	if (r.same(before) && before.disabledEmpty()) {
		fSubmit.ring=1;
		return true;
	}
	if (!after && (r.ctl&1)) return reject(Trace::RingValid);
	if (r.start!=(after ? fReturn.start : before.start)) return reject(Trace::RingStart);
	if (after ? r.ctl>1 : r.ctl!=before.ctl) return reject(Trace::RingControl);
	const bool head=r.head!=(after ? fReturn.tail : before.head);
	const bool tail=r.tail!=(after ? fReturn.tail : before.tail);
	if (head && tail) return reject(Trace::RingEndpoint);
	if (head) return reject(Trace::RingHead);
	if (tail) return reject(Trace::RingTail);
	fSubmit.ring=1;
	return true;
}

bool NativeGpuMmio::checkBinding(Trace::Stage where,bool pristine,bool refresh)
{
	const auto reject=[&](Trace::Reason why) {
		fSubmit.binding=2;
		return fSubmit.fail(where,why);
	};
	if (!fHwsp.installed() || !fGlobal || !fRefresh) return reject(Trace::Binding);
	const auto* b=static_cast<const volatile uint32_t*>(fRegs);
	const auto registers=[&] {
		if (b[0x80/4]!=fPlan.hwsp.offset
			|| (fLegacy.epoch && (!fImage || b[0x98/4]!=fImage->workingMask))) return reject(Trace::Hwsp);
		// Do not publish into a suppressed or changing event stream.
		if (fManaged && ((fCsbSamples.mask&0x83)
			|| (b[0x218/4]&0xffff)!=fCsbSamples.mask)) return reject(Trace::Csb);
		const auto cursor=b[0x3a0/4]&0xffff;
		if (where==Trace::BeforeLoad) fCsbSamples.load=cursor;
		if (where==Trace::Park) fCsbSamples.stop=cursor;
		if (where==Trace::Retirement) fCsbSamples.done=cursor;
		const auto seed=fLegacy.epoch ? fHwsp.savedCursor():CsbCursor::reset;
		if (pristine ? cursor!=seed
			: !CsbCursor::completed(cursor) || cursor!=fParkCursor)
			return reject(Trace::Csb);
		return true;
	};
	if (!registers()) return false;
	if (pristine) {
		if (refresh && !fRefresh(fGlobal+1,2)) return reject(Trace::Binding);
		const volatile uint64_t* csb=fGlobal[1].cpu;
		const auto* hw=reinterpret_cast<const volatile uint32_t*>(csb);
		const auto* evidence=reinterpret_cast<const volatile uint32_t*>(fGlobal[2].cpu);
		if (hw[kCsbTailOffset/4]!=kColdCsbTail) return reject(Trace::Csb);
		csbReadBarrier();
		for (unsigned i=0;i<kCsbEntries;++i)
			if (csb[kCsbRingOffset/8+i]!=UINT64_MAX) return reject(Trace::Csb);
		if (hw[kCsbTailOffset/4]!=kColdCsbTail) return reject(Trace::Csb);
		// The tail waits for zero using the private HWSP GGTT address.
		// A nonzero word could strand the ring after both BLTs. Check
		// it under each publication pin, including the final LOAD.
		if (hw[kBcsPreemptOffset/4] || hw[0x100/4]!=kPoison
			|| evidence[0]!=kPoison || evidence[1]!=kPoison)
			return reject(Trace::Content);
	}
	if (!registers()) return false;
	fSubmit.binding=1;
	return true;
}

// Call under the live power/epoch pin. This is intentionally a bounded
// UC load, including after the last callback in publicationIntact().
bool NativeGpuMmio::gtClean(GtFault::Phase phase,Trace::Stage store) const
{
	if (!fManaged || !fImage) return true;
	const auto* gt=static_cast<const volatile uint32_t*>(fGuc);
	if (!gt || fGucArea<0 || fClosing || !fEpoch) return false;
	// EnginePark seals the image before the first post-activation
	// callback. Even a read before prepareEngine now belongs to Bind.
	if (phase==GtFault::Capture && fEpoch && fImage->epoch==fEpoch)
		phase=GtFault::Bind;
	const bool gtOk=fImage->gt.observe(phase,gt[(GtFault::reg-0xc000)/4]);
	const auto* bcs=static_cast<const volatile uint32_t*>(fRegs);
	const auto* domain=static_cast<const volatile uint32_t*>(fDomain);
	const bool ctlOk=fImage->ctl.idle(phase,fRegArea>=0 ? bcs:nullptr,
		fDomainArea>=0 ? domain:nullptr);
	if (gtOk && ctlOk) return true;
	using G=GtFault;
	const auto where=phase<=G::Bind ? Trace::Admission
		: phase<=G::BeforeLoad ? (store==Trace::None ? nextStage():store)
		: phase==G::Posted && !fLoadConfirmed ? Trace::Posting
		: phase<=G::Retire ? Trace::Retirement
		: phase==G::Park ? Trace::Park : phase==G::Detach ? Trace::Detach
		: phase==G::Ggtt ? Trace::Restore : Trace::Release;
	return fSubmit.fail(where,gtOk ? Trace::Engine:Trace::GtFault);
}

bool NativeGpuMmio::firmwareIdle() const
{
	if (!fGuc || !gtClean(fGtPhase)) return false;
	const auto* p=static_cast<const volatile uint32_t*>(fGuc);
	const uint32_t status=p[0],dma=p[0x314/4];
	return status!=UINT32_MAX && (status&1) && dma!=UINT32_MAX && !(dma&1);
}

bool NativeGpuMmio::checkEngine(Trace::Stage where,const BcsDeviceState& s,bool stopped)
{
	snapshot(s);
	if (s.eir) return fSubmit.fail(where,Trace::Eir);
	if (s.esr) return fSubmit.fail(where,Trace::Esr);
	if (s.graphicsMode!=fReturn.graphics || !(s.graphicsMode&8))
		return fSubmit.fail(where,Trace::ModeChanged);
	if (!(s.miMode&0x200)) return fSubmit.fail(where,Trace::IdleLost);
	if (!!(s.miMode&0x100)!=stopped) return fSubmit.fail(where,Trace::Stopped);
	if (s.elsq&0x80) return fSubmit.fail(where,Trace::Active);
	if (!s.inactive(fPriorLoads!=0) || !(s.elsq&1) || s.elsq!=fEntryStatus)
		return fSubmit.fail(where,Trace::Queue);
	if (fPriorLoads) {
		if (!fReturn.matches(s,ring(),false))
			return fSubmit.fail(where,Trace::RingEndpoint);
		return true;
	}
	if (s.ringCtl&1) {
		fSubmit.ring=2;
		return fSubmit.fail(where,Trace::RingValid);
	}
	return checkRing(where,ring(),false);
}

// Called under the platform epoch pin, inside the actual MMIO writer.
// Repeated observations detect changes. Exclusion is the issuer's job.
bool NativeGpuMmio::checkSubmission(Trace::Stage where,bool stopped)
{
	if (!live() || !fFence.exclusiveBcs0(fFence.cookie,fEpoch) || !fProvider)
		return fSubmit.fail(where,Trace::Owner);
	if ((fProvider->neighbours && !fProvider->neighbours(fEpoch))
		|| !stagedIntact(where==Trace::BeforeLoad ? "pte_load":"pte_descriptor"))
		return fSubmit.fail(where,Trace::Pte);
	if (!firmwareIdle()) return fSubmit.fail(where,Trace::Engine);
	// This work pin already brackets the binding and SQ samples with
	// live() above and sampleEngine's entry/exit. Compare the 16 UC
	// words locally. The independent pre-store proof remains mandatory.
	if (!fSqSaved || !checkBinding(where,true) || !compareSq(where)) return false;
	BcsDeviceState s{};
	bool lost=false;
	const auto observed=sampleEngine(s,lost);
	if (lost || !fFence.exclusiveBcs0(fFence.cookie,fEpoch))
		return fSubmit.fail(where,Trace::Owner);
	if (observed!=BcsMmioObservation::Stable)
		return fSubmit.fail(where,observed==BcsMmioObservation::Changing ? Trace::Engine:Trace::Unreadable);
	return checkEngine(where,s,stopped) && compareSq(where);
}

// Seal this ticket even if the final proof fails. The store flag is
// independent of both the counter and the posting read. Neither a lost
// LOAD acknowledgement nor a failed pin can become a clean withdrawal.
bool NativeGpuMmio::withdraw()
{
	if (!fManaged || fWithdrawn || fWithdrawalLost || fLoadStore || fLoadConfirmed
		|| fReceipt.loads!=fPriorLoads || fWriteStep>4 || fObservedRetired || fParkedReturn)
		return false;
	fWithdrawalLost=true;
	if ((fSubmit.reason && fSubmit.reason!=Trace::Clock) || fWriteClock==UINT64_MAX
		|| !guarded(true,[&] { return checkSubmission(nextStage()); }))
		return fSubmit.fail(nextStage(),Trace::Owner);
	fWithdrawn=true;
	fWithdrawalLost=false;
	return true;
}

bool NativeGpuMmio::parkWithdrawal(const DmaSession& dma)
{
	fGtPhase=GtFault::Park;
	if (fWithdrawalLost || fParkedReturn || (!fWithdrawn && (fWriteStep || !withdraw())))
		return false;
	fWithdrawalLost=true;
	fReturn.epoch=fEpoch;
	fReturn.elsq=fEntryStatus;
	if (!fPriorLoads) fReturn.after=fReturn.before;
	if (!dma.beginReturn || !dma.returnHeld || !guarded(true,[&] {
		return checkSubmission(Trace::Park) && fReturn.valid(fEpoch)
			&& dma.beginReturn(dma.cookie,fReturn) && dma.returnHeld(dma.cookie,fEpoch)
			&& confirmPark(fReturn);
	})) return failReturn(Trace::Park,Trace::ParkFailed);
	fWithdrawalLost=false;
	fSubmit.cancelled=1;
	return true;
}

bool NativeGpuMmio::restoreSq()
{
	// Drop Valid first. Never write an untouched word, a foreign value
	// or the LOAD register. Posting reads check the full SQ each time.
	auto* sq=static_cast<volatile uint32_t*>(fRegs)+0x510/4;
	for (unsigned i=0;i<4;++i) {
		if (fExpectedSq[i]==fInitialSq[i]) continue;
		if (!returnStopped() || !checkSq(Trace::Park)
			|| !stagedIntact("pte_retirement") || !checkBinding(Trace::Park,fWithdrawn))
			return false;
		if (!gtClean(fGtPhase)) return false;
		sq[i]=fInitialSq[i];
		fExpectedSq[i]=fInitialSq[i];
		if (!checkSq(Trace::Park)) return false;
	}
	if (!checkSq(Trace::Park) || !returnStopped()) return false;
	fSqReturned=true;
	fSubmit.sqRestored=1;
	return true;
}

void NativeGpuMmio::pollFailure()
{
	fSubmit.fail(Trace::Retirement,fMappingFault ? Trace::Pte:fPollReason);
}

bool NativeGpuMmio::markRetired()
{
	fGtPhase=GtFault::Retire;
	BcsDeviceState state{};
	if (!fAttemptedExec || !fLoadConfirmed || fWriteStep!=5 || !fHwsp.installed())
		return false;
	// Revocation can prohibit new work while still allowing completion
	// checks. Revalidate recovery authority before accepting the receipt.
	if (!guarded(true,[&] {
		if (!engineState(state) || !state.execlistsIdle(true) || !stagedIntact("pte_retirement"))
			return false;
		if (fManaged) {
			snapshot(state);
			fReturn.after=ring();
			if (!(state.elsq&1) || !firmwareIdle()) return fSubmit.fail(Trace::Retirement,Trace::Queue);
			// CSB already verified slots 1 and 2 in the coherent HWSP.
			// Capture the matching MMIO pair here, never again after STOP.
			fParkCursor=static_cast<const volatile uint32_t*>(fRegs)[0x3a0/4]&0xffff;
			if (!checkBinding(Trace::Retirement,false) || !checkSq(Trace::Retirement)) return false;
			fReturn.elsq=state.elsq;
		}
		return gtClean(GtFault::Retire);
	}))
		return false;
	if (!gtClean(GtFault::Retire)) return false;
	fObservedRetired=true;
	return true;
}
RingRegisters NativeGpuMmio::ring() const
{
	const auto* b=static_cast<const volatile uint32_t*>(fRegs);
	return {b[0x38/4],b[0x34/4],b[0x30/4],b[0x3c/4]};
}
bool NativeGpuMmio::returnProof(uint64_t e,BcsReturn& out)
{
	fGtPhase=GtFault::Park;
	BcsDeviceState state{};
	if (!e || e!=fEpoch || !fManaged || fParkedReturn || !fObservedRetired
		|| !fLoadConfirmed || fWriteStep!=5 || fReceipt.loads!=fPriorLoads+1
		|| !fHwsp.installed() || !fProvider
		|| (fProvider->neighbours && !fProvider->neighbours(e)) || !bcsIdle(this)
		|| !engineState(state) || !state.execlistsIdle(true) || !stagedIntact("pte_retirement"))
		return false;
	const auto* b=static_cast<const volatile uint32_t*>(fRegs);
	if (b[0x80/4]!=fPlan.hwsp.offset || !checkBinding(Trace::Retirement,false)) return false;
	// Reconcile the snapshot taken during CSB retirement with the
	// present values. Do not recapture a different yet plausible tuple.
	fReturn.epoch=e;
	if (!checkRing(Trace::Retirement,fReturn.after,true) || !fReturn.valid(e) || !fReturn.matches(state,ring(),false)
		|| b[0x80/4]!=fPlan.hwsp.offset || !live() || !gtClean(fGtPhase)) return false;
	out=fReturn;
	return true;
}
bool NativeGpuMmio::issue(uint64_t e,uint64_t context,const BcsLifetime::Ticket& t)
{
	if (!fManaged || !e || e!=fEpoch || !context || context!=fPlan.context.offset
		|| fBetween || fTransfer || fWriteStep || fLoadStore || fObservedRetired
		|| !fHwsp.installed() || !fGlobal || fSubmit.reason || !live()
		|| fReceipt.loads==UINT32_MAX || fReceipt.loads!=fPriorLoads
		|| fIssuedLoad!=fPriorLoads || fPriorLoads<fSeriesBase
		|| !t.tag || t.tag>kBcsMaxTag || t.tag!=fPriorLoads-fSeriesBase+1
		|| !t.sequence || t.generation!=t.sequence
		|| t.sequence!=BcsLifetime::nextSequence(fIssued.sequence)
		|| !fSeriesCookie || t.series!=fSeriesCookie) return false;
	if (fPriorLoads) {
		if (fSeriesOwner!=e || fSeriesContext!=context) return false;
	} else {
		fSeriesOwner=e;
		fSeriesContext=context;
	}
	fIssued=t;
	fIssuedLoad=fPriorLoads+1;
	return true;
}

bool NativeGpuMmio::authorized(uint64_t e,uint32_t tag) const
{
	return e && e==fEpoch && e==fSeriesOwner && fSeriesContext==fPlan.context.offset
		&& fSeriesCookie && fIssued.series==fSeriesCookie && fIssued.sequence
		&& fIssued.sequence==fIssued.generation && fIssuedLoad && fIssuedLoad==fPriorLoads+1
		&& fIssuedLoad>fSeriesBase && fIssuedLoad-fSeriesBase==tag && tag==fIssued.tag;
}

// Only the serialized owner can request this one-use transition. The
// previous descriptor is readable even when its LOAD has drained. Require
// exactly the descriptor that ran, every other SQ word unchanged, an idle
// engine at the recorded endpoint and the matching completed MMIO cursor.
// CopyJob checks the coherent CSB, ordered evidence and backing pages on
// both sides of this check, before any old receipt can be overwritten.
bool NativeGpuMmio::drain(uint64_t e,uint64_t generation)
{
	if (!fBetween || fTransfer || !authorized(e,kBcsMaxTag)
		|| generation!=fIssued.generation || generation>=UINT32_MAX
		|| fSeriesCookie==UINT32_MAX || fReceipt.loads!=fIssuedLoad
		|| fSubmit.reason || !fSubmit.retired || !fLoadStore || fParkedReturn
		|| !fImage || !fImage->sameEpoch(e,BcsOriginal::Bind)
		|| fExpectedSq[0]!=uint32_t(fSeriesContext|0x11d)
		|| fExpectedSq[1]!=(0x60000000u|(kBcsMaxTag<<5))) return false;
	if (!guarded(false,[&] {
		BcsReturn r{};
		return fProvider && fProvider->holds(e,fAllowed,fPlan) && firmwareIdle()
			&& returnProof(e,r) && checkSq(Trace::Retirement)
			&& stagedIntact("pte_drain") && checkBinding(Trace::Retirement,false)
			&& gtClean(GtFault::Retire);
	})) return false;
	fTransfer=true;
	return true;
}

bool NativeGpuMmio::retainResult(uint64_t e,uint32_t tag)
{
	BcsReturn r{};
	if (fBetween || !tag || fReceipt.loads<=fSeriesBase || tag!=fReceipt.loads-fSeriesBase
		|| (fSeriesOwner && !authorized(e,tag)) || fSubmit.reason || fSubmit.words!=4
		|| !fSubmit.confirmed || !fLoadStore || fWithdrawn || fWithdrawalLost
		|| fSubmit.restored || fReceipt.restored || !returnProof(e,r)
		|| !checkSq(Trace::Retirement) || !gtClean(GtFault::Retire))
		return false;
	fBetween=true;
	fSubmit.retired=1;
	return true;
}

bool NativeGpuMmio::rearm(uint64_t e,uint32_t tag)
{
	if (!fBetween || !tag || tag>kBcsMaxTag || fReceipt.loads<=fSeriesBase
		|| tag!=fReceipt.loads-fSeriesBase || (tag==kBcsMaxTag)!=fTransfer
		|| ((fSeriesOwner || fTransfer) && !authorized(e,tag))
		|| fSubmit.reason || !fSubmit.retired || !fLoadStore || fParkedReturn
		|| !fImage || !fImage->sameEpoch(e,BcsOriginal::Bind)) return false;
	// Never resume a parked return. Under the original exclusive epoch,
	// recheck the retired tuple, the complete SQ and all seven PTEs.
	// Use precisely the same acknowledged cursor seed as on cold bind.
	if (!guarded(false,[&] {
		BcsReturn r{};
		if (!returnProof(e,r) || !checkSq(Trace::Retirement)
			|| !firmwareIdle() || !stagedIntact("pte_rearm")
			|| !checkBinding(Trace::Retirement,false) || !gtClean(GtFault::Retire))
			return false;
		auto* b=static_cast<volatile uint32_t*>(fRegs);
		if ((b[0x3a0/4]&0xffff)!=fParkCursor) return false;
		b[0x3a0/4]=CsbCursor::command;
		return (b[0x3a0/4]&0xffff)==CsbCursor::reset && live()
			&& (b[0x3a0/4]&0xffff)==CsbCursor::reset
			&& checkSq(Trace::Retirement) && gtClean(GtFault::Bind);
	})) return false;
	fEntryStatus=fReturn.elsq;
	fPriorLoads=fReceipt.loads;
	if (fTransfer) {
		++fSeriesCookie;
		fSeriesBase=fPriorLoads;
		fTransfer=false;
	}
	fBetween=false;
	fWriteStep=0;
	fLoadStore=fLoadConfirmed=fObservedRetired=fAttemptedExec=false;
	fSubmit.words=fSubmit.attempted=fSubmit.confirmed=fSubmit.retired=0;
	fVisibleAt=fDescriptorAt=fLoadAt=0;
	fGtPhase=GtFault::Bind;
	return true;
}

bool NativeGpuMmio::returnStopped() const
{
	BcsDeviceState state{};
	if (!fParkedReturn || !fReturn.valid(fEpoch) || !live() || !firmwareIdle()) return false;
	if (fSqReturned) {
		// During restore() the binder returns HWS first, then CSB. Only
		// after both posting reads must the original pair remain stable.
		if (!fHwsp.retained()) {
			if (!preimage(fRetiring ? BcsOriginal::Ggtt:BcsOriginal::Detach)) return false;
		} else {
			const auto* sq=static_cast<const volatile uint32_t*>(fRegs)+0x510/4;
			for (unsigned i=0;i<16;++i)
				if (sq[i]!=fInitialSq[i]) return fImage->reject(BcsOriginal::Detach,BcsOriginal::Sq);
		}
	}
	return fProvider
		&& fFence.exclusiveBcs0(fFence.cookie,fEpoch)
		&& engineState(state) && (state.miMode&0x100)
		&& fReturn.matches(state,ring(),false) && fReturn.matches(state,ring(),false);
}
bool NativeGpuMmio::confirmPark(const BcsReturn& r)
{
	if (!fManaged || (!fObservedRetired && !fWithdrawn) || fParkedReturn || r.epoch!=fEpoch)
		return false;
	fParkedReturn=true;
	BcsDeviceState state{};
	if (!returnStopped() || !engineState(state)) return false;
	snapshot(state);
	if (fWithdrawn) fParkCursor=fLegacy.epoch ? fHwsp.savedCursor():CsbCursor::reset;
	return stagedIntact("pte_retirement") && checkBinding(Trace::Park,fWithdrawn)
		&& (!fProvider->neighbours || fProvider->neighbours(fEpoch))
		&& restoreSq() && returnStopped();
}
bool NativeGpuMmio::bcsIdle(void* c)
{
	auto& d=*static_cast<NativeGpuMmio*>(c);
	if (d.fParkedReturn) return d.returnStopped();
	BcsDeviceState state{};
	return d.fFence.exclusiveBcs0(d.fFence.cookie,d.fEpoch)
		&& (!d.fAttemptedExec || d.fObservedRetired)
		&& d.engineState(state) && state.execlistsIdle(d.fObservedRetired);
}
bool NativeGpuMmio::bcsRead(void* c,uint32_t reg,uint32_t& out)
{
	auto& d=*static_cast<NativeGpuMmio*>(c);
	switch (reg) {
		case 0x2203c: case 0x2209c: case 0x22080: case 0x223a0: break;
		default: return false;
	}
	if (!bcsIdle(c)) return false;
	out=static_cast<const volatile uint32_t*>(d.fRegs)[(reg-kEngine)/4];
	return out!=UINT32_MAX && bcsIdle(c);
}
bool NativeGpuMmio::bcsWrite(void* c,uint32_t reg,uint32_t v)
{
	auto& d=*static_cast<NativeGpuMmio*>(c);
	if (reg==0x22080) {
		if (v&4095) return false;
	} else if (reg==0x223a0) {
		if ((v>>16)!=0xffff || !CsbCursor::matched(v&0xffff)
			|| (d.fLegacy.epoch && v!=CsbCursor::command)) return false;
	} else return false;
	if (!bcsIdle(c)) return false;
	return d.guarded(d.fDetaching,[&] {
		auto* word=static_cast<volatile uint32_t*>(d.fRegs)+(reg-kEngine)/4;
		const uint32_t mask=reg==0x22080 ? UINT32_MAX : 0xffff;
		bool& attempted=reg==0x22080 ? d.fHwsWritten : d.fCursorWritten;
		// The binder records an attempted call even if entry was refused.
		// A refused call cannot authorize us to change that register later.
		if (!bcsIdle(c)) return false;
		if (!d.fDetaching && !d.stagedIntact("pte_bind"))
			return d.fSubmit.fail(Trace::Admission,Trace::Pte);
		// The first HWSP store may already have posted. A changed PTE
		// before cursor restoration is a cleanup fault even if the
		// reservation has not started writing the original words.
		if (d.fParkedReturn && !d.stagedIntact("pte_restore"))
			return d.fSubmit.fail(Trace::Detach,Trace::Pte);
		if (d.fParkedReturn && (!d.fSqReturned
			|| (reg==0x22080 && *word!=d.fPlan.hwsp.offset))) return false;
		if (d.fManaged) {
			// Compare against the actual binding preimage again *inside*
			// each write. Never detach through a replacement mapping.
			const auto* b=static_cast<const volatile uint32_t*>(d.fRegs);
			if (!d.firmwareIdle() || !d.checkSq(d.fDetaching ? Trace::Detach:Trace::Admission))
				return false;
			using O=BcsOriginal;
			const auto phase=d.fDetaching ? O::Detach:O::Bind;
			const auto* image=d.fImage;
			if (!image || !image->sameEpoch(d.fEpoch,phase)) return false;
			if (d.fHwsp.savedHws()!=image->hws) return image->reject(phase,O::Hws);
			if (d.fHwsp.savedCursor()!=image->cursor) return image->reject(phase,O::Csb);
			const bool hwsBound=d.fHwsWritten && (!d.fDetaching || reg==0x22080);
			const auto hws=hwsBound ? d.fPlan.hwsp.offset : d.fHwsp.savedHws();
			const auto cursor=d.fParkedReturn ? d.fParkCursor : d.fCursorWritten && !d.fLegacy.epoch
				? CsbCursor::reset : d.fHwsp.savedCursor();
			if (b[0x80/4]!=hws || (d.fLegacy.epoch && b[0x98/4]!=image->workingMask))
				return image->reject(phase,O::Hws);
			if ((b[0x3a0/4]&0xffff)!=cursor) return image->reject(phase,O::Csb);
		}
		if (!d.gtClean(d.fGtPhase)) return false;
		if (!d.fDetaching || attempted) {
			attempted=true;
			*word=v;
		}
		const uint32_t posted=*word;
		if (reg==0x223a0) {
			auto& sample=d.fDetaching ? d.fCsbSamples.exit:d.fCsbSamples.bind;
			sample=posted&0xffff;
		}
		const auto expect=reg==0x223a0 && d.fLegacy.epoch ? d.fHwsp.savedCursor():(v&mask);
		return posted!=UINT32_MAX && (posted&mask)==expect && bcsIdle(c);
	});
}
bool NativeGpuMmio::bindEngine(uint32_t tail)
{
	if (!fInstalled || fRetiring || fAttemptedExec || fHwsp.retained()
		|| !bcsIdle(this)) return false;
	if (fManaged) {
		if ((static_cast<const volatile uint32_t*>(fRegs)[0x218/4]&0xffff)!=fCsbSamples.mask)
			return fSubmit.fail(Trace::Admission,Trace::Csb);
		if (!tail || tail>=4096 || (tail&7) || !fReturn.before.same(ring())) return false;
		fReturn.start=uint32_t(fPlan.ring.offset);
		fReturn.tail=fNextTail=tail;
	}
	if (fLegacy.epoch) {
		if (!fManaged || !fImage || fImage->adoption!=BcsOriginal::Confirmed
			|| !(fImage->coldSnapshot&BcsOriginal::seedSample)
			|| !preimage(BcsOriginal::Bind)) return false;
		return fHwsp.bind(fPlan.hwsp.offset,fImage->cursor,fImage->coldSnapshot&0xffff);
	}
	return fHwsp.bind(fPlan.hwsp.offset);
}
bool NativeGpuMmio::detachEngine()
{
	fGtPhase=GtFault::Detach;
	if (fImage && fParkedReturn) fImage->gt.returnStep=fGtPhase;
	if (fDetachLost) return false;
	if (fManaged && (fObservedRetired || fWithdrawn) && (!fSqReturned || !returnStopped()
		|| static_cast<const volatile uint32_t*>(fRegs)[0x80/4]!=fPlan.hwsp.offset))
		return false;
	if (!fHwsp.retained()) return true;
	if (!bcsIdle(this)) return false;
	fDetaching=true;
	const bool ok=fHwsp.restore();
	fDetaching=false;
	if (ok && fParkedReturn && !returnStopped()) {
		fDetachLost=true;
		return false;
	}
	if (ok) fHwsWritten=fCursorWritten=false;
	else if (fManaged) fDetachLost=true;
	return ok;
}

uint64_t NativeGpuMmio::sampleClock()
{
	const auto now=uint64_t(system_time());
	if (fTimeline && !fTimeline->observe(now)) return UINT64_MAX;
	if (!fWriteDeadline) return now;
	// Also compare the sample after the store with the inner sample.
	// Treat any regression during submit as expiry, including late LOAD.
	fWriteClock=now<fWriteClock ? UINT64_MAX:now;
	return fWriteClock;
}
// Still inside the same submission pin. The full check has synchronized
// both pages. Revalidate VT-d, power, cache policy and the exclusive
// lease after the clock callback. HOLDS alone says nothing about the
// other 505 entries. The issuer rechecks the full page under the same
// pin, followed only by bounded local observations.
bool NativeGpuMmio::publicationIntact(Trace::Stage where)
{
	if (!fProvider || !live() || !fFence.exclusiveBcs0(fFence.cookie,fEpoch))
		return fSubmit.fail(where,Trace::Owner);
	if ((fProvider->neighbours && !fProvider->neighbours(fEpoch))
		|| !stagedIntact(where==Trace::BeforeLoad ? "pte_load":"pte_descriptor"))
		return fSubmit.fail(where,Trace::Pte);
	if (!firmwareIdle()) return fSubmit.fail(where,Trace::Engine);
	const auto* b=static_cast<const volatile uint32_t*>(fRegs);
	const BcsDeviceState state{b[0x234/4],b[0x29c/4],b[0x9c/4],b[0x3c/4],b[0xb0/4],b[0xb8/4]};
	if (!state.accessible()) return fSubmit.fail(where,Trace::Unreadable);
	return checkEngine(where,state,false) && compareSq(where)
		&& checkBinding(where,true,false) && gtClean(fGtPhase);
}
bool NativeGpuMmio::reg(unsigned offset,uint32_t value)
{
	constexpr unsigned order[]{0x22518,0x2251c,0x22510,0x22514,0x22550};
	if (fBetween || fWithdrawn || fWithdrawalLost || fLoadStore || (fManaged && fSubmit.reason)
		|| !fRegs || !fInstalled || !fHwsp.installed() || fRetiring || !live() || fWriteStep>=5
		|| offset!=order[fWriteStep] || fTransfer || fReceipt.loads==UINT32_MAX
		|| (fSeriesOwner && !authorized(fEpoch,fIssued.tag))) return false;
	switch (offset) {
		case 0x22518: case 0x2251c:
			if (value) return false;
			break;
		case 0x22510:
			if (value != uint32_t(fPlan.context.offset | 0x11d)) return false;
			break;
		case 0x22514:
			if ((value&~UINT32_C(0x0000ffe0))!=UINT32_C(0x60000000)
				|| ((fSeriesOwner || fPriorLoads) && ((value>>5)&0x7ff)!=fPriorLoads-fSeriesBase+1)
				|| !((value>>5)&0x7ff) || ((value>>5)&0x7ff)>kBcsMaxTag) return false;
			break;
		case 0x22550:
			if (value!=1) return false;
			break;
		default: return false;
	}
	const auto where=nextStage();
	const bool load=offset==0x22550;
	if (!fWriteStep) fDescriptorAt=fWriteClock;
	fGtPhase=load ? GtFault::BeforeLoad:GtFault::Sq;
#ifdef __HAIKU__
	const auto auditStart=system_time();
	uint64_t finalCheckAt=0;
	const auto writesBefore=fAuditWrites;
#endif
	const bool guardedWrite=guarded(false,[&] {
		auto* regs=static_cast<volatile uint32_t*>(fRegs);
		if (fManaged) {
			if (!checkSubmission(where)) return false;
		} else if (!stagedIntact(load ? "pte_load":"pte_descriptor")) return false;
		// The deadline includes synchronization, the full SQ, PTEs and
		// prior engine samples. Recheck the page under the same pin.
		// Elapsed time across this last check and the store is also
		// sampled by dispatch. Never retry a late or uncertain store.
		if (fWriteDeadline && sampleClock()>=fWriteDeadline)
			return fSubmit.fail(where,Trace::Clock);
#ifdef __HAIKU__
		// The guarded sample immediately before publicationIntact
		// already checked the deadline. Record it without a callback.
		if (fWriteDeadline) finalCheckAt=fWriteClock;
#endif
		if (fManaged && !publicationIntact(where)) return false;
		fAttemptedExec=true;
		if (load) {
			fLoadStore=true;
			fSubmit.attempted=1;
		}
		// No timing callbacks between the last publication check and
		// the actual write, or between the write and its posting read.
		regs[(offset-kEngine)/4]=value;
#ifdef __HAIKU__
		++fAuditWrites;
#endif
		++fWriteStep;
		if (fManaged) {
			if (load) {
				fReturn.tail=fNextTail;
				++fReceipt.loads;
				fReceipt.index=unsigned(fPlan.context.offset/kLeaseWindow);
			} else {
				fExpectedSq[(offset-0x22510)/4]=value;
				++fSubmit.words;
				// Full SQ readback inside the same writer pin, followed
				// immediately by the posting read and live owner check.
				if (!fSqSaved || !compareSq(where)) return false;
			}
		}
		// Posting read only. Never use LOAD readback as completion.
		if (load) fGtPhase=GtFault::Posted;
		return regs[0x09c/4]!=UINT32_MAX && gtClean(fGtPhase,where) && live()
			&& gtClean(fGtPhase,where);
	});
	// The outer submission pin is still held. Recheck after the inner
	// leave callback as well. A failed post never clears fLoadStore.
	const bool ok=guardedWrite && (!fManaged || (live() && gtClean(fGtPhase,where)));
	if (load) {
		fLoadAt=fWriteClock;
		fLoadConfirmed=ok;
		fSubmit.confirmed=ok;
	}
#ifdef __HAIKU__
	const auto auditEnd=system_time();
	if (auditEnd>=auditStart) fGuardUs+=auditEnd-auditStart;
	if (fAuditWrites!=writesBefore && finalCheckAt && auditEnd>0 && uint64_t(auditEnd)>=finalCheckAt)
		fPublishUs+=uint64_t(auditEnd)-finalCheckAt;
	const auto meterEnd=system_time();
	if (meterEnd>=auditEnd) fMeterUs+=meterEnd-auditEnd;
#endif
	if (!ok && fManaged) fSubmit.fail(fLoadStore ? Trace::Posting:where,
		fLoadStore ? Trace::NoReceipt:Trace::Owner);
	return ok;
}
BcsBroker NativeGpuMmio::broker()
{
	return {this,[](void* c) { return static_cast<NativeGpuMmio*>(c)->sampleClock(); },
		[](void* c,const BcsLease& lease,const BcsProfile&,const GgttPlan& plan) {
			auto& d=*static_cast<NativeGpuMmio*>(c);
			return lease.cookie==d.fEpoch && !d.fRetiring && d.guarded(false,[&] {
				return d.live() && (!d.fManaged || (d.fProvider && sameGgttPlan(plan,d.fPlan)
					&& (d.fReserved || d.originals(lease.cookie))))
					&& (!d.fReserved || (same(plan.ring,d.fPlan.ring)
					&& same(plan.hwsp,d.fPlan.hwsp) && same(plan.evidence,d.fPlan.evidence)
					&& same(plan.context,d.fPlan.context)
					&& d.stagedIntact(d.fLoadConfirmed ? "pte_postload":"pte_owner")));
			});
		},
		[](void* c) {
			auto& d=*static_cast<NativeGpuMmio*>(c);
			d.fVisibleAt=d.fWriteClock;
			return d.live(); // CopyJob already required real WB sync
		},
		[](void* c,uint32_t reg,uint32_t value) { return static_cast<NativeGpuMmio*>(c)->reg(reg,value); },
		[](void* c) { return static_cast<NativeGpuMmio*>(c)->withdraw(); }};
}

bool NativeGpuMmio::restore()
{
	fGtPhase=GtFault::Ggtt;
	if (fImage && fParkedReturn) fImage->gt.returnStep=fGtPhase;
	if (fHwsp.retained() || fWithdrawalLost || (fAttemptedExec && !fObservedRetired && !fWithdrawn)
		|| (fManaged && (fObservedRetired || fWithdrawn) && (!fSqReturned || !returnStopped()))) return false;
	if (fReserved) {
		if (fMappingFault) {
			if (fImage) fImage->reject(BcsOriginal::Ggtt,BcsOriginal::Pte);
			return false;
		}
		fRetiring=true;
		// The reservation checks attempted slots one by one across
		// callbacks. Finish with all seven together under the same lease.
		if (!fReservation.restore() || !shadowIntact("pte_restore",PteState::Cleared)
			|| !pteReady()) {
			// An admission veto may prevent the first cleanup pin.
			// The separate recovery pin can still return a partial
			// install if no store or MMIO observation was uncertain.
			if (fImage && (fMappingFault || fParkedReturn))
				fImage->reject(BcsOriginal::Ggtt,BcsOriginal::Pte);
			return false;
		}
		// Record all seven only after both restore() and shadowIntact()
		// observed the original values and the pair was known retired.
		if (fManaged && fObservedRetired && fLoadConfirmed && fWriteStep==5)
			fReceipt.restored=unsigned(sizeof(fStaged)/sizeof(fStaged[0]));
		fSubmit.restored=fSubmit.installed;
		fRetiring=fReserved=fInstalled=fAttemptedExec=fObservedRetired=fLoadConfirmed=false;
		if (!fManaged) fLoadStore=false;
		fWriteStep=0;
	}
	if (fParkedReturn) {
		if (!returnStopped()) return false;
		// STOP remains owned by the platform until the old root and
		// invalidations are confirmed. It restores the original STOP.
		// Native Execlists ownership survives this job. The next
		// returnHeld callback precedes sealReturn, but already belongs
		// to the VT-d return, after the last successful GGTT proof.
		fGtPhase=GtFault::Return;
		if (fImage) fImage->gt.returnStep=fGtPhase;
		fGfxAttempted=fStopAttempted=false;
		return true;
	}
	// The DMA owner may switch TES back immediately after this call.
	// Restore temporary STOP_RING/execlists writes first, including if
	// prepareEngine changed a mode but never installed any GGTT entry.
	return restoreColdMode();
}
int32_t NativeGpuMmio::close() { return closeDevice(false); }
int32_t NativeGpuMmio::dropGt()
{
	if (fWatchArea>=0) {
		const auto rc=delete_area(fWatchArea);
		if (rc!=B_OK) return rc;
	}
	fWatchArea=-1;
	fWatch=nullptr;
	if (fDomainArea>=0) {
		const auto rc=delete_area(fDomainArea);
		if (rc!=B_OK) return rc;
	}
	fDomainArea=-1;
	fDomain=nullptr;
	if (fGucArea>=0) {
		const auto rc=delete_area(fGucArea);
		if (rc!=B_OK) return rc;
	}
	fGucArea=-1;
	fGuc=nullptr;
	return B_OK;
}
int32_t NativeGpuMmio::closeDevice(bool keepGt)
{
#ifdef __HAIKU__
	if (fAuditWrites) {
		dprintf("tl17_mmio stores=%llu guarded_us=%llu publication_post_check_us=%llu meter_us=%llu\n",
			fAuditWrites,fGuardUs,fPublishUs,fMeterUs);
		fAuditWrites=fGuardUs=fPublishUs=fMeterUs=0;
	}
#endif
	if (fReserved || fAttemptedExec || fHwsp.retained() || !restoreColdMode()) return B_BUSY;
	// A failed open may have no live device and no hardware obligation.
	// Once we installed a private mapping, require a clean final sample
	// before dropping the view. Cache rollback has its own parked view.
	if (!fClosing && fManaged && fImage && fGuc && fSubmit.installed
		&& (!live() || !gtClean(GtFault::Close))) return B_BUSY;
	// Do not carry the client's writable BCS view through cache teardown.
	// Keep a read-only witness for the two final forcewake stores.
	if (keepGt && !fClosing) {
		if (!fManaged || !fImage || fImage->epoch!=fEpoch || !fEpoch) return B_BUSY;
		const auto unavailable=[&] {
			fImage->ctl.reject(GtFault::Close,ResetGuard::Unavailable,0);
			return B_BUSY;
		};
		if (fWatchArea>=0 || !live() || !mmioWindow(fBar+kEngine,4096))
			return unavailable();
		fWatchArea=map_physical_memory("n150 BCS reset status UC",fBar+kEngine,4096,
			B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&fWatch);
		if (fWatchArea<0 || !fWatch || !live()) return unavailable();
		if (!gtClean(GtFault::Close)) return B_BUSY;
	}
	// Even a failed unmap on the partial-open path closes admission.
	fClosing=true;
	if (!keepGt && dropGt()!=B_OK) return B_BUSY;
	int32_t* const all[]={&fFlushArea,&fRegArea,&fPteArea};
	void** const views[]={&fFlush,&fRegs,&fPtes};
	for (unsigned i=0;i<sizeof(all)/sizeof(*all);++i) {
		if (*all[i]>=0) {
			const auto r=views[i]==&fPtes && fDetach
				? fDetach(fEpoch,*all[i]):delete_area(*all[i]);
			if (r!=B_OK) return r;
		}
		*all[i]=-1; *views[i]=nullptr;
		if (views[i]==&fPtes) fMappedPteCount=0;
	}
	// A failed module release gives no proof that a second put would be
	// safe. Keep the parent owner resident and never dereference it again.
	if (fPciReleaseError!=B_OK) return fPciReleaseError;
	if (fPci) {
		fPciReleaseError=put_module(B_PCI_MODULE_NAME);
		if (fPciReleaseError!=B_OK) return fPciReleaseError;
	}
	fPci=nullptr;
	fAllowColdMode=false;
	fClosing=false;
	fFirstPte=0;
	fAllowed={};
	fProvider=nullptr;
    fWritten=0;
    for (unsigned i=0;i<7;++i) fOriginal[i]=fStaged[i]=0;
	fDetach=nullptr;
	fEpoch=0;
	return B_OK;
}
} // namespace n150_copy
