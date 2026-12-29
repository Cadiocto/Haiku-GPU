// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "NativeCopyController.h"
#include "PlatformEvidence.h"
#include "NativeCache.h"
#include "NativeCachePolicy.h"

#ifdef N150_DESKTOP_SESSION
#include "DesktopFrames.h"
#endif
namespace n150_copy {
NativeCopyController::NativeCopyController(DmaSession dma,NativeGpuMmio& mmio,NativeCachePolicy& cache,
	KernelBcsContextProfile profile,NativeCopyAuthority authority)
	: fDma(dma),fMmio(mmio),fCache(cache),fStage(mmio,profile),fAuthority(authority),fQueue(makePlatform(this))
{
}
void NativeCopyController::reject(JobRefusal kind,const char* reason,int32_t status)
{
	if (!fTraceBoot || fDiagnostic.reason) return;
	if (fMmio.mappingFault()) {
		kind=JobRefusal::Window;
		reason=fMmio.mappingFault();
	}
	fDiagnostic.reason=reason;
	uint32_t stage=N150_FAIL_STAGE_ACQUIRE_PROFILE;
	uint32_t code=N150_FAIL_PROFILE_MISMATCH;
	switch (kind) {
		case JobRefusal::Lease:
			stage=N150_FAIL_STAGE_ACQUIRE_LEASE;
			code=status==B_BUSY ? N150_FAIL_LEASE_BUSY : N150_FAIL_ROUTE_LEASE_LOST;
			break;
		case JobRefusal::Policy:
			stage=N150_FAIL_STAGE_ACQUIRE_POLICY; code=N150_FAIL_MEMORY_POLICY_REJECTED;
			break;
		case JobRefusal::Window:
			stage=N150_FAIL_STAGE_ACQUIRE_POLICY; code=N150_FAIL_APERTURE_UNAVAILABLE;
			break;
		case JobRefusal::Engine: {
			const auto& trace=fMmio.fSubmit;
			if (trace.stage==SubmissionTrace::Admission && trace.reason==SubmissionTrace::ModeChanged) {
				stage=N150_FAIL_STAGE_ACQUIRE_PROFILE; code=N150_FAIL_PROFILE_MISMATCH;
			} else {
				stage=N150_FAIL_STAGE_DMA_TRANSITION; code=N150_FAIL_ENGINE_PARK_REJECTED;
			}
			break;
		}
		case JobRefusal::Allocate:
			stage=N150_FAIL_STAGE_DMA_TRANSITION; code=N150_FAIL_TABLE_IMAGE_PREPARE;
			break;
		case JobRefusal::Stage:
		case JobRefusal::Submit:
			stage=N150_FAIL_STAGE_DMA_TRANSITION; code=N150_FAIL_REGISTER_TRANSITION_REFUSED;
			break;
		case JobRefusal::Profile: break;
	}
	// The DMA owner preserves an earlier, more precise native failure.
	fDma.reportFailure(stage,code,status);
}

JobPlatform NativeCopyController::makePlatform(NativeCopyController* self)
{
	JobPlatform ops{self,inspect,self->fDma.mapping,self->fMmio.broker(),stage,restore,observe,drained,
		[](void* c,const PinnedCopyMemory& mem,bool beforeGpu) {
			auto& owner=*static_cast<NativeCopyController*>(c);
			const auto dma=owner.fDma.mapping;
			if (!dma.stillUsable(dma.cookie) || mem.mapped!=kPageCount+kGlobalPages)
				return false;
			const bool ok=beforeGpu
				? syncPinnedCpuPages(mem.global,kGlobalPages)
					&& syncPinnedCpuPages(mem.privatePages,kPageCount)
				: syncPinnedCpuPages(mem.global+1,2)
					&& syncPinnedCpuPages(mem.privatePages+kCopyScratchPage,1+kBacking/kGpuPage)
					&& syncPinnedCpuPages(mem.privatePages+kDestinationPage,kBacking/kGpuPage);
			if (!ok || !dma.stillUsable(dma.cookie)) return false;
#ifdef N150_DESKTOP_SESSION
			if (mem.frameJob) {
				if (!mem.frames) return false;
				const auto& p=mem.frames->pool;
				// Keep the checked cache operation bounded to 128 pages per call.
				const auto pixels=[](const FrameSpan& span) {
					if (!span.cpu || span.device.bytes!=kFrameBytes) return false;
					const auto pages=unsigned(span.device.bytes/kGpuPage);
					for (unsigned i=0;i<pages;i+=128)
						if (!syncPinnedFrame(span.cpu+512*i,pages-i<128 ? pages-i:128)) return false;
					return true;
				};
				if (p.tables.device.bytes!=kFrameTables*kGpuPage
					|| !syncPinnedVtdTables(p.tables.cpu,kFrameTables)
					|| !pixels(p.source) || !pixels(p.destination)
					|| !dma.stillUsable(dma.cookie)) return false;
			}
#endif
			if (!beforeGpu && owner.fMmio.fLegacy.epoch) {
				const auto* h=reinterpret_cast<const volatile uint32_t*>(mem.global[1].cpu);
				owner.fMmio.fCsbSamples.tail=h[kCsbTailOffset/4]&0xffff;
			}
			return true;
		},[](void* c,uint64_t epoch) {
			auto& owner=*static_cast<NativeCopyController*>(c);
			// One full scanout walk at retirement, not every poll. Check
			// live MMIO after the walk so a late fault cannot retire.
			return owner.fAuthority.scanoutUnchanged(owner.fAuthority.cookie,epoch)
				&& owner.fMmio.markRetired();
		}};
	ops.retainRetired=[](void* c,uint64_t epoch,uint32_t tag) {
		return static_cast<NativeCopyController*>(c)->fMmio.retainResult(epoch,tag);
	};
	ops.rearm=[](void* c,uint64_t epoch,uint32_t tag) {
		return static_cast<NativeCopyController*>(c)->fMmio.rearm(epoch,tag);
	};
	ops.issue=[](void* c,uint64_t epoch,uint64_t context,const BcsLifetime::Ticket& t) {
		return static_cast<NativeCopyController*>(c)->fMmio.issue(epoch,context,t);
	};
	ops.confirmRetirement=[](void* c) {
		auto& m=static_cast<NativeCopyController*>(c)->fMmio;
		return m.gtClean(GtFault::Retire);
	};
	if (self->fDma.beginReturn) ops.parkRetired=[](void* c,uint64_t epoch) {
		auto& d=*static_cast<NativeCopyController*>(c);
		auto& dma=d.fDma;
		// Executed only after CopyJob has accepted its final coherent sample
		// and consumed the lifetime ticket.
		d.fMmio.fSubmit.retired=1;
		BcsReturn r{};
		if (dma.returnHeld && d.fMmio.returnProof(epoch,r) && dma.beginReturn(dma.cookie,r)
			&& dma.returnHeld(dma.cookie,epoch) && d.fMmio.confirmPark(r)) return true;
		d.fMmio.failReturn(SubmissionTrace::Park,SubmissionTrace::ParkFailed);
		dma.reportFailure(N150_FAIL_STAGE_DMA_RESTORE,N150_FAIL_ENGINE_PARK_REJECTED,B_BUSY);
		return false;
	};
	return ops;
}
JobTrace NativeCopyController::observer()
{
	if (!fTraceBoot) return {};
	return {{this,[](void* c,JobRefusal kind,const char* where,int32_t status) {
			static_cast<NativeCopyController*>(c)->reject(kind,where,status);
		}},[](void* c,Preflight p) {
			auto& owner=*static_cast<NativeCopyController*>(c);
			if (!owner.fTraceBoot) return;
			static const char* const names[]={"ready","no_owner","unsupported_device",
				"dmar_unavailable","drhd_unresolved","translation","dma_ownership",
				"scanout","ggtt","bcs_context","power_cache","retirement"};
			constexpr unsigned count=sizeof(names)/sizeof(*names);
			static_assert(count==unsigned(Preflight::RetirementUnverified)+1);
			owner.fDiagnostic.preflight=unsigned(p)<count ? names[unsigned(p)]:"invalid";
			if (p!=Preflight::Ready)
				owner.reject(p==Preflight::NoOwner ? JobRefusal::Lease:JobRefusal::Profile,
					"preflight",B_NOT_ALLOWED);
		}};
}
Preflight NativeCopyController::inspect(void* c,JobProof& p)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	if (!d.fAuthority.inspect) return Preflight::NoOwner;
	const auto result=d.fAuthority.inspect(d.fAuthority.cookie,p);
	if (result!=Preflight::Ready) {
		d.reject(result==Preflight::NoOwner ? JobRefusal::Lease:JobRefusal::Profile,
			result==Preflight::ScanoutUnverified ? "live_scanout":"authority",B_NOT_ALLOWED);
		return result;
	}
	if (!d.fAuthority.scanoutUnchanged)
		return Preflight::RetirementUnverified;
	// The driver cannot insert address restrictions from a report/user
	// transaction. Use only the independently retained DMA epoch.
	p.memoryPolicy=d.fDma.policy(p.lease.cookie);
	if (!validCopyMemoryPolicy(p.memoryPolicy)) {
		d.reject(JobRefusal::Policy,"memory_policy",B_NOT_ALLOWED);
		return Preflight::DmaOwnershipUnverified;
	}
	if (!d.fCache.privatePat(p.lease.cookie,p.pat)) {
		d.reject(JobRefusal::Policy,"private_pat",B_NOT_ALLOWED);
		return Preflight::PowerCacheUnverified;
	}
	p.nativeColorFill=p.nativeColorFill && d.fStage.colorBltVerified();
	p.clear=nullptr;
	p.clearCount=0;
	auto& window=d.fDiagnostic.window;
	const bool managed=d.fMmio.managed();
	if (managed && d.fMmio.fBetween) {
		auto& m=d.fMmio;
		const auto e=p.lease.cookie;
		if (e!=m.fEpoch || !m.fProvider || m.fProvider!=d.fRights || !m.live()
			|| !m.fProvider->holds(e,m.fAllowed,m.fPlan)
			|| !m.stagedIntact("pte_reuse") || !m.fProvider->neighbours
			|| !m.fProvider->neighbours(e) || !sameGgttPlan(d.fChoice,m.fPlan)) {
			d.reject(JobRefusal::Window,"retained_grant",B_NOT_ALLOWED);
			return Preflight::GgttUnverified;
		}
		p.allowed=m.fAllowed;
		p.clear=d.fClear;
		p.clearCount=p.allowed.bytes/kGpuPage;
		return Preflight::Ready;
	}
	const char* failed=managed ? d.fMmio.chooseWindow(p.lease.cookie,p.allowed,p.scanout,
		p.occupied,p.occupiedCount,d.fRights,d.fClear,window,d.fDiagnostic.windows,d.fChoice)
		: nullptr;
	const size_t count=p.allowed.bytes/4096;
	if (failed || (!managed && !d.fMmio.discover(p.lease.cookie,p.allowed,d.fClear,count,&window))) {
		const auto why=window.reason;
		const bool engine=(why>=GgttProbe::EngineUnavailableBefore && why<=GgttProbe::EngineBusyBefore)
			|| (why>=GgttProbe::EngineUnavailableAfter && why<=GgttProbe::EngineBusyAfter);
		d.reject(why==GgttProbe::OwnerLost ? JobRefusal::Lease
			: engine ? JobRefusal::Engine:JobRefusal::Window,failed ? failed:"discover",B_NOT_ALLOWED);
		return Preflight::GgttUnverified;
	}
	p.clear=d.fClear;
	p.clearCount=count;
	return Preflight::Ready;
}
bool NativeCopyController::stage(void* c,const JobProof& p,const GgttPlan& x,
	const DmaPage (&global)[kGlobalPages],uint64_t root,RingTails tails)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	const auto dma=d.fDma.mapping;
	const auto fail=[&](JobRefusal kind,const char* where) {
		d.reject(kind,where,B_NOT_ALLOWED);
		return false;
	};
	if (!dma.stillUsable(dma.cookie)) return fail(JobRefusal::Lease,"stage_entry");
	if (d.fMmio.fPriorLoads) {
		auto& m=d.fMmio;
		if (m.fGlobal!=global || !m.fReturn.valid(m.fEpoch) || !sameGgttPlan(x,d.fChoice)
			|| !d.fAuthority.scanoutUnchanged(d.fAuthority.cookie,p.lease.cookie)
			|| !m.stagedIntact("pte_restage") || !d.fStage.rebuild(p,x,global,root,tails)
			|| !m.checkSubmission(SubmissionTrace::Admission))
			return fail(JobRefusal::Stage,"restage_context");
		// Pre-LOAD validation still needs the old ring endpoint.
		m.fNextTail=tails.normal;
		return true;
	}
	if (d.fMmio.managed() && (!sameGgttPlan(x,d.fChoice)
		|| !d.fAuthority.scanoutUnchanged(d.fAuthority.cookie,p.lease.cookie)
		|| !d.fMmio.originals(p.lease.cookie))) return fail(JobRefusal::Window,"stage_grant");
	if (!d.fMmio.prepareEngine()) return fail(JobRefusal::Engine,"prepare_engine");
	if (!dma.stillUsable(dma.cookie)) return fail(JobRefusal::Lease,"stage_ownership");
	if (!d.fStage.stage(p,x,global,root,tails)) return fail(JobRefusal::Stage,"stage_context");
	if (d.fMmio.managed() && (!d.fDma.beginReturn || !d.fDma.returnHeld))
		return fail(JobRefusal::Engine,"return_contract");
	if (d.fMmio.managed()) {
		d.fMmio.fGlobal=global;
		d.fMmio.fRefresh=syncPinnedCpuPages;
	}
	if (!d.fMmio.bindEngine(tails.normal)) return fail(JobRefusal::Engine,"bind_engine");
	return true;
}
bool NativeCopyController::restore(void* c)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	// Retain the GGTT and DMA on an uncertain HWSP restore, including after
	// a partially completed bind when LOAD has never been attempted.
	auto& m=d.fMmio;
	if (m.fManaged && m.fHwsp.installed() && !m.fObservedRetired
		&& !m.parkWithdrawal(d.fDma)) return false;
	if (!m.detachEngine()) return m.failReturn(SubmissionTrace::Detach,SubmissionTrace::DetachFailed);
	if (!d.fStage.restore()) return m.failReturn(SubmissionTrace::Restore,SubmissionTrace::RestoreFailed);
	m.fGlobal=nullptr;
	m.fRefresh=nullptr;
	return true;
}
Retirement NativeCopyController::observe(void* c,const JobProof&,const GgttPlan&,
	const BcsLifetime::Ticket&)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	BcsDeviceState hw{};
	using T=SubmissionTrace;
	d.fMmio.fPollReason=T::Unreadable;
	switch (d.fMmio.observeEngine(hw)) {
		case BcsMmioObservation::Unavailable: return {};
		case BcsMmioObservation::Changing:
			d.fMmio.fPollReason=T::Active;
			// Active queue changes are normal. Nothing can be retired
			// until the idle sample stabilizes and actual CSB is checked.
			return {true,false,false,true,true,false,false};
		case BcsMmioObservation::Stable:
			break;
	}
	d.fMmio.snapshot(hw);
	d.fMmio.fPollReason=hw.eir ? T::Eir : hw.esr ? T::Esr : hw.elsq&0x80 ? T::Active
		: !(hw.miMode&0x200) ? T::IdleLost : !(hw.graphicsMode&8) ? T::ModeChanged
		: hw.miMode&0x100 ? T::Stopped : !hw.inactive(true) ? T::Queue : T::RetireFailed;
	if (!hw.noFault()) return {true,false,false,false,true,false,false};
	const bool idle=hw.execlistsIdle(true);
	// The native idle gate permits reading a retirement receipt. CopyJob
	// still requires actual CSB, ordered breadcrumb, WB invalidate and
	// all pixels before it ever calls markRetired().
	return {true,idle,idle,true,true,idle,idle};
}
bool NativeCopyController::drained(void* c,uint64_t generation)
{
	auto& d=*static_cast<NativeCopyController*>(c);
	auto& m=d.fMmio;
	const auto dma=d.fDma.mapping;
	const uint64_t e=m.fEpoch;
	// A tag rollover transfers these same seven PTEs; it cannot search
	// for another window or manufacture another boot/DMA lease.
	return e && m.fBetween && m.fProvider && m.fProvider==d.fRights
		&& sameGgttPlan(m.fPlan,d.fChoice) && dma.stillUsable(dma.cookie)
		&& d.fAuthority.scanoutUnchanged(d.fAuthority.cookie,e)
		&& m.drain(e,generation) && dma.stillUsable(dma.cookie);
}
}
