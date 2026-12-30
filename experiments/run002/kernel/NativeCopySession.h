// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_COPY_SESSION_H
#define RENKU_RUN002_NATIVE_COPY_SESSION_H
#include <KernelExport.h>
struct pci_info;
#include "NativeCopyController.h"
#include "NativeForcewake.h"
#include "NativeCachePolicy.h"
#include "NativeEngineTopology.h"

namespace n150_copy {
// One resident object per GPU. Inspect/observe and platform ownership
// callbacks must all refer to the same coordinator, never a user request.
// Callers serialize entry points and must keep this object resident if stop()
// cannot discharge every registered resource. It exposes no userspace ABI.
class NativeCopySession {
public:
	NativeCopySession(DmaSession,NativePowerOwner,NativeHardwareFence,
		KernelBcsContextProfile,NativeCopyAuthority);
	NativeCopySession(const NativeCopySession&)=delete;
	NativeCopySession& operator=(const NativeCopySession&)=delete;
	int32_t start(DmaRange registers,GgttSpan allowed,NativeWakeProfile);
	bool beginSeries(unsigned count) {
		return fReady && fMmio.managed() && !fMmio.fSearched && fController.queue().beginSeries(count);
	}
	bool beginRenewableSeries() {
		if (!fReady || !fMmio.managed() || fMmio.fSearched
			|| !fController.queue().beginSeries(kBcsMaxTag,true)) return false;
		// Record native refusals without enabling the boot-exercise clock.
		fController.traceBoot();
		return true;
	}
	void reportRenderFailure(JobStatus);
	uint32_t currentTag() const { return fController.queue().currentTag(); }
	void milestones(uint64_t& visible,uint64_t& descriptor,uint64_t& load) const {
		visible=fMmio.fVisibleAt;
		descriptor=fMmio.fDescriptorAt;
		load=fMmio.fLoadAt;
	}
	JobStatus prepare(uint64_t client,Pattern);
	JobStatus prepareBlt(uint64_t client,const BltRequest&,const void* source,void* destination);
	JobStatus prepareBlt(uint64_t client,const BltBatch&,const void* source,void* destination);
#ifdef N150_DESKTOP_SESSION
	JobStatus prepareBlt(uint64_t client,const FrameList&,const void* source,void* destination);
#endif
	JobStatus submit(uint64_t client,uint64_t deadlineUs,uint64_t clockFloor=0);
	JobStatus poll(Check&,const uint64_t* entryClock=nullptr);
	JobStatus cancel(uint64_t client);
	int32_t stop();
	const LegacyEntry& legacyEntry() const { return fMmio.fLegacy; }
	bool originals(uint64_t e) { return fMmio.originals(e); }
	bool releaseReady(uint64_t e) { return fMmio.releaseReady(e); }
	void requireWindowOwner(const GgttProvider* rights,const BcsOriginal* original) {
		fMmio.requireWindowOwner(original);
		fController.bindWindowOwner(rights);
	}
	void traceBoot(uint64_t prepare=0) {
		fController.traceBoot();
		if (!fMmio.fSearched) {
			fMmio.fTimeline=&fWake.clock();
			fMmio.fLast=fMmio.fTimeline->observe(prepare) ? prepare:UINT64_MAX;
		}
	}
	uint64_t proofClock() const { return fController.queue().proofClock(); }
	void rejectStart(const char* reason,int32_t error) {
		fController.reject(JobRefusal::Submit,reason,error);
	}
	void diagnostic(PrepareDiagnostic& result) const {
		result=fController.diagnostic();
		result.receipt=fMmio.fReceipt;
		result.submission=fMmio.fSubmit;
		if (fMmio.fImage) {
			auto& x=result.submission;
			const auto& image=*fMmio.fImage;
			result.gt=image.gt;
			result.ctl=image.ctl;
			x.returnFault(image.fault);
			// A later recovery failure must not overwrite an earlier
			// submission or return failure. Early park precedes the writer.
			if (image.gt.failed() && image.gt.phase<=GtFault::Seed
				&& (!image.fault || image.fault==11 || image.fault==15 || image.fault==95))
				x.fail(SubmissionTrace::Admission,SubmissionTrace::GtFault);
			if (image.ctl.failed() && image.ctl.phase<=GtFault::Bind)
				x.fail(SubmissionTrace::Admission,SubmissionTrace::Engine);
			if (x.mode==SubmissionTrace::Legacy) {
				result.coldSnapshot=image.coldSnapshot;
				result.reset=image.reset;
				result.csb=fMmio.fCsbSamples;
				if (image.coldSnapshot&BcsOriginal::seedSample) result.csb.seed=image.cursor;
				switch (image.adoption) {
					case BcsOriginal::None:
						if (image.fault) x.fail(SubmissionTrace::Admission,
							image.switchFailure==BcsOriginal::Revoked ? SubmissionTrace::Owner:SubmissionTrace::Engine);
						break;
					case BcsOriginal::Issued:
						x.mode=SubmissionTrace::LegacyIssued;
						// No proof that the mode store took effect.
						// Activation precedes any publication or cleanup.
						x.stage=SubmissionTrace::Admission;
						x.reason=image.gt.failed() && image.fault==95 ? SubmissionTrace::GtFault
							: image.switchFailure==BcsOriginal::Expired ? SubmissionTrace::Clock
							: image.ctl.failed() && image.fault==95 ? SubmissionTrace::Engine
							: image.switchFailure==BcsOriginal::Revoked ? SubmissionTrace::Owner
							: image.switchFailure==BcsOriginal::Status ? SubmissionTrace::Queue
							: image.switchFailure==BcsOriginal::Ring ? SubmissionTrace::RingMode
							: image.switchFailure==BcsOriginal::Preimage ? SubmissionTrace::Binding
							: SubmissionTrace::ModeChanged;
						break;
					case BcsOriginal::Confirmed: x.mode=SubmissionTrace::LegacyExec; break;
					case BcsOriginal::Closed0: x.mode=SubmissionTrace::LegacyClosed0; break;
					case BcsOriginal::Closed1: x.mode=SubmissionTrace::LegacyClosed1; break;
				}
			}
		}
		if (!result.reason) result.reason=fMmio.mappingFault();
	}
	PrepareDiagnostic diagnostic() const {
		PrepareDiagnostic result{};
		diagnostic(result);
		return result;
	}
	bool topology(Topology46d4& out) { return fTopology.read(out); }
	bool resident() const { return fActive; }
#ifdef N150_DESKTOP_SESSION
#ifdef N150_DESKTOP_RCS
#ifdef N150_DESKTOP_LIVE_PORTS
	bool renderPci(uint64_t e,pci_info&);
#endif
	// Cold peer telemetry. No AUX mapping or backing grant.
	bool coldInventory(uint64_t e,RenderPower& p,RcsClockSource& r) {
		return peerPower(e) && fMmio.fBetween && !fMmio.fTransfer
			&& fWake.sampleRcsClock(e,r) && fTopology.sampleRcsFuses(e,p);
	}
	bool renderLimits(uint64_t e,GgttSpan (&denied)[4],unsigned& pat) {
		if (!peerPower(e) || !fCache.privatePat(e,pat) || pat>3 || !fMmio.fBetween)
			return false;
		const auto& p=fMmio.fPlan;
		denied[0]=p.ring;
		denied[1]=p.hwsp;
		denied[2]=p.evidence;
		denied[3]=p.context;
		return peerPower(e);
	}
#endif
#ifdef N150_DESKTOP_VCS
	bool observeVd0(uint64_t e,Vd0CacheObservation& out) const {
		return fReady && !fClientClosed && e==fEpoch && fMmio.fBetween
			&& !fMmio.fTransfer && fCache.observeVd0(e,out);
	}
#endif
	bool peerPower(uint64_t e) { return fReady && !fClientClosed && e==fEpoch && live(e); }
	bool receipt(uint64_t e,BcsPause& out) {
		auto& m=fMmio;
		if (!peerPower(e) || !m.fBetween || m.fTransfer || !m.fSubmit.retired
			|| m.fSubmit.reason || !m.fLoadStore || m.fWithdrawn || m.fWithdrawalLost
			|| m.fSubmit.restored || m.fReceipt.restored || !m.fImage
			|| !m.fProvider || !m.fProvider->holds(e,m.fAllowed,m.fPlan)
			|| !m.firmwareIdle() || !m.returnProof(e,out.retired)
			|| !m.checkSq(SubmissionTrace::Retirement) || !m.gtClean(GtFault::Retire))
			return false;
		out.hws=m.fPlan.hwsp.offset;
		const auto* b=static_cast<const volatile uint32_t*>(m.fRegs);
		out.mask=b[0x98/4];
		out.irq=m.fCsbSamples.mask;
		out.cursor=m.fParkCursor;
		for (unsigned i=0;i<16;++i) out.sq[i]=m.fExpectedSq[i];
		return out.matches(e,[b](uint32_t r){return b[(r-0x22000)/4];}) && peerPower(e);
	}
#endif
private:
	static NativeHardwareFence makeFence(NativeCopySession*);
	bool live(uint64_t);
	bool powered(uint64_t);
	static bool enter(void*,uint64_t,bool recovery);
	static bool leave(void*,uint64_t,bool recovery);
	template<class F> JobStatus prepareGuarded(uint64_t client,F operation) {
		if (!fReady || !fDma.enter(fEpoch,false)) {
			fController.reject(JobRefusal::Lease,fReady ? "prepare_enter":"session_not_ready",B_NOT_ALLOWED);
			return JobStatus::Blocked;
		}
		const JobStatus result=operation();
		if (fDma.leave(fEpoch,false) || result!=JobStatus::Ready) return result;
		// Prepared, but the owner was revoked before the caller could use it.
		fController.reject(JobRefusal::Lease,"prepare_leave",B_NOT_ALLOWED);
		return cancel(client);
	}
	const NativeHardwareFence fPlatform;
	const NativeCopyAuthority fAuthority;
	const bool fColdMode;
	const DmaSession fDma;
	NativeForcewake fWake;
	NativeCachePolicy fCache;
	NativeEngineTopology fTopology;
	NativeGpuMmio fMmio;
	NativeCopyController fController;
	uint64_t fEpoch=0;
	bool fActive=false,fReady=false,fDevicesReleased=false,fClientClosed=false;
};
}
#endif
