// SPDX-License-Identifier: MIT
// Gen12LP aperture and invalidate format: Linux v6.6 i915 intel_ggtt.c,
// MIT. Posting-read retirement ordering cross-checked against the native
// N100 GART invalidation implementation at 9fc9d65, not a board qualification.
#include <KernelExport.h>
#include <PCI.h>
#include <kernel.h>
#include <vm/vm_page.h>
#include "NativeGpuMmio.h"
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
	if ((low & 7)!=4) return 0; // 64-bit memory BAR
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

int32_t NativeGpuMmio::open(uint64_t epoch,GgttSpan allowed,bool allowColdMode)
{
	if (fPci || fRegArea>=0 || fFlushArea>=0 || fPteArea>=0) return B_BUSY;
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
	fPteArea=map("n150 leased GGTT UC",fBar+kGen12GttOffset+begin,bytes,&fPtes);
	if (fPteArea<0) return fail(fPteArea);
	if (!fPtes) return fail(B_BAD_DATA);
	fMappedPteCount=bytes/sizeof(uint64_t);
	fRegArea=map("n150 leased BCS0 UC",fBar+kEngine,4096,&fRegs);
	if (fRegArea<0) return fail(fRegArea);
	if (!fRegs) return fail(B_BAD_DATA);
	fFlushArea=map("n150 leased GGTT flush UC",fBar+(kTlb&~4095U),4096,&fFlush);
	if (fFlushArea<0) return fail(fFlushArea);
	if (!fFlush) return fail(B_BAD_DATA);
	if (!live() || !fFence.exclusiveBcs0(fFence.cookie,epoch)) return fail(B_NOT_ALLOWED);
	BcsDeviceState state{};
	if (!engineState(state) || !state.inactive() || (state.ringCtl&1))
		return fail(B_NOT_ALLOWED);
	if (!state.execlistsIdle() && !allowColdMode)
		return fail(B_NOT_ALLOWED);
	// Opening the BARs is read-only. Do not clear STOP_RING or change
	// execlists mode before the retained platform/VT-d switch.
	fAllowColdMode=allowColdMode;
	return B_OK;
}

bool NativeGpuMmio::live() const
{
	return fPci && fPciReleaseError==B_OK && fEpoch && (!gKernelShutdown || fRetiring)
		&& fFence.heldAndPowered(fFence.cookie,fEpoch)
		&& exact(fPci) && bar(fPci)==fBar && cfg(fPci,0x50,2)==fGgc;
}

bool NativeGpuMmio::ioHeld(void* c) { return static_cast<NativeGpuMmio*>(c)->live(); }
bool NativeGpuMmio::ioRead(void* c,uint64_t at,uint64_t& value)
{
	auto& d=*static_cast<NativeGpuMmio*>(c);
	if (!d.fPtes || !d.live() || (at&4095) || at<d.fAllowed.offset
		|| at-d.fAllowed.offset>=d.fAllowed.bytes) return false;
	value=static_cast<const volatile uint64_t*>(d.fPtes)[at/4096-d.fFirstPte];
	return value!=UINT64_MAX && d.live();
}
bool NativeGpuMmio::ioWrite(void* c,uint64_t at,uint64_t value)
{
	auto& d=*static_cast<NativeGpuMmio*>(c);
	uint64_t old;
	if (!ioRead(c,at,old)) return false;
	return d.guarded(d.fRetiring,[&] {
		static_cast<volatile uint64_t*>(d.fPtes)[at/4096-d.fFirstPte]=value;
		uint64_t check;
		return ioRead(c,at,check) && check==value;
	});
}
bool NativeGpuMmio::ioInvalidate(void* c)
{
	auto& d=*static_cast<NativeGpuMmio*>(c);
	if (!d.fFlush || !d.live()) return false;
	auto* p=static_cast<volatile uint32_t*>(d.fFlush)+(kTlb&4095U)/4;
	return d.guarded(d.fRetiring,[&] {
		*p=1;
		return *p!=UINT32_MAX && d.live();
	});
}

bool NativeGpuMmio::coldInactive()
{
	BcsDeviceState state{};
	return fFence.exclusiveBcs0(fFence.cookie,fEpoch)
		&& !fAttemptedExec && engineState(state) && state.inactive() && !(state.ringCtl&1)
		&& (state.execlistsIdle() || fAllowColdMode);
}

bool NativeGpuMmio::prepareEngine()
{
	if (fReserved || fHwsp.retained() || fGfxAttempted || fStopAttempted
		|| !coldInactive()) return false;
	return bcsIdle(this) || (fAllowColdMode && prepareColdMode());
}

bool NativeGpuMmio::discover(uint64_t epoch,GgttSpan allowed,bool* clear,size_t count)
{
	if (!fPtes || !clear || !epoch || epoch!=fEpoch || fReserved || fHwsp.retained()
		|| !same(fAllowed,allowed) || count!=allowed.bytes/4096 || count<7 || count>4096
		|| !coldInactive()) return false;
	// Compatibility policy for the very first local job: only an entirely
	// zero slot is eligible. A PTE with present=0 can still carry firmware
	// or allocator metadata. The parent still has to own the full window.
	// Compute the relative index before pointer arithmetic. The absolute
	// GGTT page index can be far beyond the mapped PTE window.
	const uint64_t page=allowed.offset/kGpuPage;
	if (page<fFirstPte || count>fMappedPteCount) return false;
	const uint64_t relative=page-fFirstPte;
	if (relative>fMappedPteCount-count) return false;
	const auto* first=static_cast<const volatile uint64_t*>(fPtes)+relative;
	for (size_t i=0;i<count;) {
		if (!live()) return false;
		uint64_t block[32]{};
		const size_t n=count-i<32 ? count-i : 32;
		for (size_t j=0;j<n;++j) block[j]=first[i+j];
		for (size_t j=0;j<n;++j) {
			if (block[j]==UINT64_MAX || block[j]!=first[i+j]) return false;
			clear[i+j]=block[j]==0;
		}
		i+=n;
	}
	return coldInactive();
}

GgttInstall NativeGpuMmio::reserve(const GgttPlan& plan,GgttSpan scanout,
	const GgttSpan* forbidden,size_t count,const uint64_t (&entries)[7])
{
	if (!fPtes || !fRegs || !fFlush || !live()) return GgttInstall::Refused;
	if (fReserved) return GgttInstall::CleanupRequired;
	if (!bcsIdle(this)) return GgttInstall::Refused;
	const auto r=fReservation.install(plan,scanout,forbidden,count,entries);
	fReserved=r!=GgttInstall::Refused;
	fInstalled=r==GgttInstall::Installed;
	fWriteStep=0;
	fPlan=plan;
	return r;
}

bool NativeGpuMmio::engineState(BcsDeviceState& out) const
{
	return observeEngine(out)==BcsMmioObservation::Stable;
}
BcsMmioObservation NativeGpuMmio::observeEngine(BcsDeviceState& out) const
{
	if (!fRegs || !live()) return BcsMmioObservation::Unavailable;
	const auto* bcs=static_cast<const volatile uint32_t*>(fRegs);
	const auto read=[&]() -> BcsDeviceState {
		return {bcs[0x234/4],bcs[0x29c/4],bcs[0x09c/4],bcs[0x03c/4],
			bcs[0x0b0/4],bcs[0x0b8/4]};
	};
	const auto a=read(),b=read();
	if (!a.accessible() || !b.accessible() || !live()) return BcsMmioObservation::Unavailable;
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
		if (!recovery) (offset==0x29c ? fGfxAttempted : fStopAttempted)=true;
		regs[offset/4]=(mask<<16)|value;
		const uint32_t after=regs[offset/4]; // post and confirm exact masked bit
		return after!=UINT32_MAX && (after&mask)==value && live()
			&& fFence.exclusiveBcs0(fFence.cookie,fEpoch);
	});
}
bool NativeGpuMmio::prepareColdMode()
{
	BcsDeviceState state{};
	if (!engineState(state) || !state.inactive() || (state.ringCtl&1)) return false;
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
bool NativeGpuMmio::markRetired()
{
	BcsDeviceState state{};
	if (!fAttemptedExec || !fLoadConfirmed || fWriteStep!=5 || !fHwsp.installed())
		return false;
	// Revocation can prohibit new work while still allowing completion
	// checks. Revalidate recovery authority before accepting the receipt.
	if (!guarded(true,[&] { return engineState(state) && state.execlistsIdle(); }))
		return false;
	fObservedRetired=true;
	return true;
}
bool NativeGpuMmio::bcsIdle(void* c)
{
	auto& d=*static_cast<NativeGpuMmio*>(c);
	BcsDeviceState state{};
	return d.fFence.exclusiveBcs0(d.fFence.cookie,d.fEpoch)
		&& (!d.fAttemptedExec || d.fObservedRetired)
		&& d.engineState(state) && state.execlistsIdle();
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
		const unsigned lower=v&255,upper=(v>>8)&255;
		if ((v>>16)!=0xffff || lower!=upper || lower>=kCsbEntries) return false;
	} else return false;
	if (!bcsIdle(c)) return false;
	return d.guarded(d.fDetaching,[&] {
		auto* word=static_cast<volatile uint32_t*>(d.fRegs)+(reg-kEngine)/4;
		const uint32_t mask=reg==0x22080 ? UINT32_MAX : 0xffff;
		bool& attempted=reg==0x22080 ? d.fHwsWritten : d.fCursorWritten;
		// The binder records an attempted call even if entry was refused.
		// A refused call cannot authorize us to change that register later.
		if (!d.fDetaching || attempted) {
			attempted=true;
			*word=v;
		}
		const uint32_t posted=*word;
		return posted!=UINT32_MAX && (posted&mask)==(v&mask) && bcsIdle(c);
	});
}
bool NativeGpuMmio::bindEngine()
{
	if (!fInstalled || fRetiring || fAttemptedExec || fHwsp.retained()
		|| !bcsIdle(this)) return false;
	return fHwsp.bind(fPlan.hwsp.offset);
}
bool NativeGpuMmio::detachEngine()
{
	if (!fHwsp.retained()) return true;
	if (!bcsIdle(this)) return false;
	fDetaching=true;
	const bool ok=fHwsp.restore();
	fDetaching=false;
	if (ok) fHwsWritten=fCursorWritten=false;
	return ok;
}

bool NativeGpuMmio::reg(unsigned offset,uint32_t value)
{
	constexpr unsigned order[]{0x22518,0x2251c,0x22510,0x22514,0x22550};
	if (!fRegs || !fInstalled || !fHwsp.installed() || fRetiring || !live() || fWriteStep>=5
		|| offset!=order[fWriteStep]) return false;
	switch (offset) {
		case 0x22518: case 0x2251c:
			if (value) return false;
			break;
		case 0x22510:
			if (value != uint32_t(fPlan.context.offset | 0x11d)) return false;
			break;
		case 0x22514:
			if ((value&~UINT32_C(0x0000ffe0))!=UINT32_C(0x60000000)
				|| !((value>>5)&0x7ff) || ((value>>5)&0x7ff)>kBcsMaxTag) return false;
			break;
		case 0x22550:
			if (value!=1) return false;
			break;
		default: return false;
	}
	// Guard the actual ELSQ store including LOAD, even after dispatch's
	// independent last ownership check. No command register readback is
	// assumed. A same-BAR posting read does not prove execution/retirement.
	const bool ok=guarded(false,[&] {
		auto* regs=static_cast<volatile uint32_t*>(fRegs);
		fAttemptedExec=true;
		regs[(offset-kEngine)/4]=value;
		++fWriteStep;
		return regs[0x09c/4]!=UINT32_MAX && live();
	});
	if (offset==0x22550) fLoadConfirmed=ok;
	return ok;
}
BcsBroker NativeGpuMmio::broker()
{
	return {this,[](void*) { return uint64_t(system_time()); },
		[](void* c,const BcsLease& lease,const BcsProfile&,const GgttPlan& plan) {
			auto& d=*static_cast<NativeGpuMmio*>(c);
			return lease.cookie==d.fEpoch && !d.fRetiring && d.guarded(false,[&] {
				return d.live() && (!d.fReserved || (same(plan.ring,d.fPlan.ring)
					&& same(plan.hwsp,d.fPlan.hwsp) && same(plan.evidence,d.fPlan.evidence)
					&& same(plan.context,d.fPlan.context)));
			});
		},
		[](void* c) {
			auto& d=*static_cast<NativeGpuMmio*>(c);
			return d.live(); // CopyJob already required real WB sync
		},
		[](void* c,uint32_t reg,uint32_t value) { return static_cast<NativeGpuMmio*>(c)->reg(reg,value); }};
}

bool NativeGpuMmio::restore()
{
	if (fHwsp.retained() || (fAttemptedExec && !fObservedRetired)) return false;
	if (fReserved) {
		fRetiring=true;
		if (!fReservation.restore()) return false;
		fRetiring=fReserved=fInstalled=fAttemptedExec=fObservedRetired=fLoadConfirmed=false;
		fWriteStep=0;
	}
	// The DMA owner may switch TES back immediately after this call.
	// Restore temporary STOP_RING/execlists writes first, including if
	// prepareEngine changed a mode but never installed any GGTT entry.
	return restoreColdMode();
}
int32_t NativeGpuMmio::close()
{
	if (fReserved || fAttemptedExec || fHwsp.retained() || !restoreColdMode()) return B_BUSY;
	int32_t* const all[]={&fFlushArea,&fRegArea,&fPteArea};
	void** const views[]={&fFlush,&fRegs,&fPtes};
	for (unsigned i=0;i<3;++i) {
		if (*all[i]>=0) {
			const auto r=delete_area(*all[i]);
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
	fEpoch=0;
	return B_OK;
}
} // namespace n150_copy
