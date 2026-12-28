// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_GPU_MMIO_H
#define RENKU_RUN002_NATIVE_GPU_MMIO_H
#include "BcsDispatch.h"
#include "TransitionClock.h"
#include "BcsDeviceState.h"
#include "BcsPollingBinding.h"
#include "PrivatePpgtt.h"
#if __has_include("owner/CandidateSubmission.h")
# include "owner/CandidateSubmission.h"
#else
# include "CandidateSubmission.h"
#endif
#include "GgttReservation.h"

namespace n150_copy {
// Must be backed by the common owner, not a sysfs/probe/UI flag. Guard checks
// the pinned domain, protected plane, retained power and chosen execlists mode.
// An asserted record is not by itself a firmware proof.
struct NativeHardwareFence {
	void* cookie;
	bool (*heldAndPowered)(void*,uint64_t);
	bool (*exclusiveBcs0)(void*,uint64_t); // kernel/firmware excludes every other BCS0 writer
	bool (*enter)(void*,uint64_t,bool recovery)=nullptr;
	bool (*leave)(void*,uint64_t,bool recovery)=nullptr;
};
enum class BcsMmioObservation { Unavailable, Changing, Stable };

// Per-inspection evidence, never authority to use a PTE. "checked" counts
// classified positions including the first unavailable or changing position.
// NoContext and NoExtras describe the stable zeroes, not a reservation.
enum class GgttProbe : uint32_t {
	NotRun, Invalid, Bounds, OwnerLost,
	EngineUnavailableBefore, EngineChangingBefore, EngineBusyBefore,
	PteUnavailable, PteChanging,
	EngineUnavailableAfter, EngineChangingAfter, EngineBusyAfter,
	NoContext, NoExtras, Ready, Leased
};
struct GgttDiscovery {
	GgttProbe reason=GgttProbe::NotRun;
	uint32_t checked=0,zero=0,occupied=0,unstable=0,unavailable=0,longest=0;
	uint32_t metadata=0; // subset of occupied, present clear but not all zero
	bool sample(uint64_t a,uint64_t b,uint32_t& run,bool& clear);
	const char* name() const;
	bool consistentGrant(unsigned index,unsigned inventory,unsigned eligible,
            const n150_va_scan& scan={}) const {
        if (reason==GgttProbe::Leased || (reason==GgttProbe::Ready && scan.guard))
            return checked==512 && zero<=512 && occupied==512-zero && !unstable && !unavailable
                && metadata<=occupied && longest<=zero && zero<=(occupied+1)*longest
                && (reason==GgttProbe::Leased)==(scan.replaced!=0)
                && scan.finalZero==zero && scan.guardZero<=zero && scan.guardZero<=1
                && zero-scan.guardZero<=scan.finalFree && scan.replaced<=7 && scan.replaced<=metadata
                && zero>=7-scan.replaced && scan.finalFree>=7 && scan.finalFree<=511
                && scan.finalFree<=zero+metadata && scan.finalSpan>=4
                && scan.finalSpan<=scan.finalFree && index>=8 && index<=510
                && inventory && !(inventory%512) && inventory/512<=index-7
                && eligible>=scan.finalFree && eligible-scan.finalFree<=(inventory/512-1)*384;
        if (scan.replaced) return false;
		if (reason!=GgttProbe::Ready || checked!=512 || zero<7 || zero>512
			|| occupied!=512-zero || unstable || unavailable || metadata>occupied
			|| longest<4 || longest>zero || zero>(occupied+1)*longest
			|| index<8 || index>510 || !inventory || inventory%512) return false;
		const unsigned blocks=inventory/512;
		return blocks<=index-7 && eligible>=7 && eligible>=zero-1
			&& eligible<=(blocks-1)*384+(zero<511 ? zero:511);
	}
	bool sameObservation(const GgttDiscovery& x) const {
		return reason==x.reason && checked==x.checked && zero==x.zero
			&& occupied==x.occupied && unstable==x.unstable && unavailable==x.unavailable
			&& longest==x.longest && metadata==x.metadata;
	}
};

// Retained scalar observations for the boot transaction. These fields
// neither grant access nor replace the reservation and retirement checks.
struct BootReceipt {
	unsigned loads=0,restored=0,index=0,limit=0;
};
struct WindowTrace {
	unsigned allowed=0,tried=0,first=0,selected=0;
	const char* skip="none";
	const char* reserve="none";
	const char* source="none";
	unsigned pages=0, ranges=0;
	struct Range { unsigned index=0; GgttDiscovery stats{}; } observations[8]{};
	const char* allocation="none";
	unsigned inventory=0, eligible=0;
    n150_va_scan scan{};
};
class NativeGpuMmio {
public:
	explicit NativeGpuMmio(NativeHardwareFence f) : fFence(f),
		fReservation({this,ioHeld,ioRead,ioWrite,ioInvalidate},true),
		fHwsp({this,bcsIdle,bcsRead,bcsWrite}) {}
	NativeGpuMmio(const NativeGpuMmio&) = delete;
	NativeGpuMmio& operator=(const NativeGpuMmio&) = delete;
	int32_t open(uint64_t epoch,GgttSpan allowed,bool allowColdMode=false);
	void requireWindowOwner(const BcsOriginal* image=nullptr) { fManaged=true; fImage=image; }
	bool releaseReady(uint64_t);
	bool managed() const { return fManaged; }
	const char* chooseWindow(uint64_t,GgttSpan&,GgttSpan,const GgttSpan*,size_t,
		const GgttProvider*,bool (&)[4096],GgttDiscovery&,WindowTrace&,GgttPlan&);
	bool originals(uint64_t);
	bool discover(uint64_t epoch,GgttSpan allowed,bool* clear,size_t count,
		GgttDiscovery* report=nullptr);
	GgttInstall reserve(const GgttPlan&,GgttSpan scanout,const GgttSpan* forbidden,
		size_t count,const uint64_t (&entries)[7]);
	bool prepareEngine(); // called only after the DMA owner sealed its mappings
	bool bindEngine(uint32_t tail=0); // private mapped HWSP, no reset or mode change
	bool detachEngine();
	bool engineState(BcsDeviceState&) const;
	BcsMmioObservation observeEngine(BcsDeviceState&) const;
	bool markRetired();
	bool returnProof(uint64_t,BcsReturn&);
	bool confirmPark(const BcsReturn&);
	bool returnStopped() const;
	BcsBroker broker();
	const char* mappingFault() const { return fMappingFault; }
	// Idempotent only after the owner has proved retirement/visibility.
	// An uncertain restore keeps all MMIO and parent resources resident.
	bool restore();
	int32_t close();
private:
	int32_t closeDevice(bool keepGt);
	int32_t dropGt();
	static bool ioHeld(void*);
	static bool ioRead(void*,uint64_t,uint64_t&);
	static bool ioWrite(void*,uint64_t,uint64_t);
	static bool ioInvalidate(void*);
	static bool bcsIdle(void*);
	static bool bcsRead(void*,uint32_t,uint32_t&);
	static bool bcsWrite(void*,uint32_t,uint32_t);
	const BcsOriginal* fImage=nullptr;
	LegacyEntry fLegacy{};
	bool preimage(BcsOriginal::Phase) const;
	bool pteReady() const;
	bool live() const;
	bool pteSlot(uint64_t at,unsigned& slot) const;
	enum class PteState { Mixed, Installed, Cleared };
	bool shadowIntact(const char* phase,PteState state);
	bool stagedIntact(const char* phase);
	bool pteIndex(uint64_t at,size_t count,uint64_t& index) const;
	bool coldInactive(GgttDiscovery* report=nullptr,bool after=false);
	BcsMmioObservation sampleEngine(BcsDeviceState&,bool& lost) const;
	bool prepareColdMode();
	bool restoreColdMode();
	bool modeWrite(unsigned,uint32_t,bool recovery);
	template<class F> bool guarded(bool recovery,F operation) const {
		if (!fEpoch || !fFence.enter || !fFence.leave
			|| !fFence.enter(fFence.cookie,fEpoch,recovery)) return false;
		const bool ok=operation();
		return fFence.leave(fFence.cookie,fEpoch,recovery) && ok;
	}
	friend class NativeCopySession;
	friend class NativeCopyController;
	// Only the serialized submit call can issue ELSQ writes. Carry the
	// same absolute deadline through its broker and the inner guard.
	void limitWrites(uint64_t until,uint64_t floor=0) {
		fWriteDeadline=until;
		fWriteClock=floor;
	}
	uint64_t sampleClock();
	uint64_t fWriteClock=0,fWriteDeadline=0;
	bool reg(unsigned offset,uint32_t value);
	const NativeHardwareFence fFence;
	GgttReservation fReservation;
	BcsPollingBinding fHwsp;
	void* fPci=nullptr;
	int32_t fPciReleaseError=0;
	void* fRegs=nullptr;
	void* fFlush=nullptr;
	void* fPtes=nullptr;
	int32_t fRegArea=-1,fFlushArea=-1,fPteArea=-1;
	uint64_t fEpoch=0,fBar=0,fFirstPte=0,fMappedPteCount=0;
	uint32_t fGgc=0;
	GgttSpan fAllowed{};
	GgttPlan fPlan{};
	uint64_t fStaged[7]{},fOriginal[7]{};
    uint8_t fWritten=0;
	const char* fMappingFault=nullptr; // sticky for this retained owner
	bool searchTime();
	bool fManaged=false,fSearched=false;
	uint64_t fBegan=0,fLast=0;
	const GgttProvider* fProvider=nullptr;
	int32_t (*fDetach)(uint64_t,int32_t)=nullptr;
	bool fClosing=false;
	unsigned fWriteStep=0;
#ifdef __HAIKU__
	unsigned long long fAuditWrites=0,fGuardUs=0,fPublishUs=0,fMeterUs=0;
#endif
	BootReceipt fReceipt{};
	// Only the series path can advance this monotonic frontier.
	unsigned fPriorLoads=0;
	// This subgrant is local to one exclusive DMA epoch and one bound
	// context. Only an observed drain and acknowledged rearm can advance
	// the grant's serial. The LOAD count never resets.
	uint64_t fSeriesOwner=0,fSeriesContext=0;
	uint32_t fSeriesCookie=1,fSeriesBase=0,fIssuedLoad=0;
	BcsLifetime::Ticket fIssued{};
	bool fBetween=false,fTransfer=false;
	bool issue(uint64_t,uint64_t,const BcsLifetime::Ticket&);
	bool authorized(uint64_t,uint32_t) const;
	bool drain(uint64_t,uint64_t);
	bool retainResult(uint64_t,uint32_t);
	bool rearm(uint64_t,uint32_t);
	uint64_t fVisibleAt=0,fDescriptorAt=0,fLoadAt=0;
	bool fAllowColdMode=false,fGfxAttempted=false,fStopAttempted=false;
	uint32_t fOldGraphics=0,fOldMi=0;
	bool fDetaching=false,fHwsWritten=false,fCursorWritten=false,fLoadConfirmed=false;
	bool fReserved=false,fInstalled=false,fAttemptedExec=false,fRetiring=false,fObservedRetired=false;
	TransitionClock* fTimeline=nullptr;
	RingRegisters ring() const;
	BcsReturn fReturn{};
	uint32_t fNextTail=0;
	bool fParkedReturn=false;
	// These are kernel-private, stable until the running job is released.
	// Neither diagnostics nor the client can supply addresses or a token.
	using Trace=SubmissionTrace;
	mutable SubmissionTrace fSubmit{};
	GtFault::Phase fGtPhase=GtFault::Capture;
	bool gtClean(GtFault::Phase,Trace::Stage store=Trace::None) const;
	// A platform park can observe the shared fault before this view
	// gets another read. Preserve the earlier reason on a failed retry.
	bool failReturn(Trace::Stage stage,Trace::Reason fallback) {
		return fSubmit.fail(stage,fImage && fImage->gt.failed() ? Trace::GtFault
			: fImage && fImage->ctl.failed() ? Trace::Engine:fallback);
	}
	uint32_t fInitialSq[16]{},fExpectedSq[16]{};
	uint32_t fEntryStatus=0;
	// Only read-only UC observers survive client close and cache rollback.
	void* fWatch=nullptr;
	void* fDomain=nullptr;
	int32_t fWatchArea=-1,fDomainArea=-1;
	void* fGuc=nullptr;
	int32_t fGucArea=-1;
	bool firmwareIdle() const;
	Trace::Reason fPollReason=Trace::RetireFailed;
	bool fSqSaved=false,fWithdrawn=false,fWithdrawalLost=false;
	bool fLoadStore=false,fSqReturned=false,fDetachLost=false;
	uint32_t fParkCursor=0;
	const DmaPage* fGlobal=nullptr;
	bool (*fRefresh)(const DmaPage*,size_t)=nullptr;
	bool saveSq();
	bool checkSq(Trace::Stage where);
	bool compareSq(Trace::Stage where);
	bool checkBinding(Trace::Stage where,bool pristine,bool refresh=true);
	bool publicationIntact(Trace::Stage where);
	bool checkRing(Trace::Stage where,const RingRegisters& current,bool after);
	bool checkSubmission(Trace::Stage where,bool stopped=false);
	bool checkEngine(Trace::Stage where,const BcsDeviceState&,bool stopped);
	bool restoreSq();
	bool withdraw();
	bool parkWithdrawal(const struct DmaSession&);
	void snapshot(const BcsDeviceState&);
	void pollFailure();
	CsbSamples fCsbSamples{};
	Trace::Stage nextStage() const {
		return !fWriteStep ? Trace::FirstWord : fWriteStep<4 ? Trace::Descriptor
			: fWriteStep==4 ? Trace::BeforeLoad:Trace::Posting;
	}
};
}
#endif
