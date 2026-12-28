// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_TRANSLATED_DMA_H
#define RENKU_RUN002_NATIVE_TRANSLATED_DMA_H
#include "NativeIdentityBackend.h"
#include "BcsDeviceState.h"
#include "CachePolicyEvidence.h"
#include "PlatformEvidence.h"
#include "NativeVtdImage.h"
#include "VtdMapPlan.h"
#include "VtdRegisterLease.h"
#include "VtdPredecessor.h"
#ifdef N150_DESKTOP_SESSION
#include "NativeFrameArena.h"
#endif
namespace n150_copy {
// This capability is available only from a separately qualified boot
// provider. No snapshot, probe, user input, or default may grant it.
// grant() proves this is the dedicated IGD route, that retained memory
// reservations represent the prior effective mappings, and that changing
// this legacy remapper cannot interfere with other firmware/devices.
// parked() proves the requester is safe across the transition, not that
// a single register once read idle. The retained platform lifetime is
// the same lifetime checked by NativeIdentityBackend/NativeVtdOwner.
struct NativeTranslatedHandoff {
	// Typed slot (formerly always null). No reinterpretation of provider data.
	TransitionClock* cookie=nullptr;
	bool (*grant)(void*,uint64_t,const DmarLayout&,const NativeScanoutInfo&,
		DmaRange& aperture,unsigned& hostBits,uint16_t& domain)=nullptr;
	bool (*parked)(void*,uint64_t)=nullptr;
	bool (*reserved)(void*,uint64_t,DmaRange,uint32_t)=nullptr;
	// Both transitions are inside the GT/render forcewake lifetime.
	bool (*park)(void*,uint64_t,ParkPurpose,const BcsReturn*)=nullptr;
	bool (*unpark)(void*,uint64_t)=nullptr;
	void (*record)(void*,uint64_t,n150_phase,uint64_t,uint64_t,uint32_t,uint32_t)=nullptr;
	void (*failure)(void*,uint64_t,uint32_t,uint32_t,int32_t)=nullptr;
	void (*dmaState)(void*,uint64_t,uint32_t)=nullptr;
	void (*cleanup)(void*,uint64_t,int32_t,uint32_t)=nullptr;
	void (*cachePolicy)(void*,uint64_t,const CachePolicyDiagnostic&)=nullptr;
	// Separate admission from recovery. Nonzero vetoes new work only.
	int32_t (*workStatus)(void*,uint64_t)=nullptr;
	// A successful enter pins this exact epoch until the matching leave.
	// Poison denies new entries immediately. Recovery still requires custody.
	bool (*enter)(void*,uint64_t,bool recovery)=nullptr;
	bool (*leave)(void*,uint64_t,bool recovery)=nullptr;
	// The cold remapper must already have proved TES clear. Resolve the
	// current GGTT runs to the host ranges covered by the same screen gate.
	bool (*confirm)(void*,uint64_t,const NativeScanoutInfo&)=nullptr;
	const BcsOriginal* original=nullptr;
	bool (*requestLegacy)(void*,uint64_t,const LegacyEntry&)=nullptr;
	bool complete() const { return cookie && grant && parked && reserved && park && unpark
		&& record && failure && dmaState && cleanup && cachePolicy && workStatus && enter && leave && confirm && original && requestLegacy; }
};
static_assert(sizeof(NativeTranslatedHandoff)==17*sizeof(void*));
class NativeTranslatedDma {
	friend class NativeFrameArena;
public:
	NativeTranslatedDma(NativeIdentityBackend&,NativeTranslatedHandoff);
	NativeTranslatedDma(const NativeTranslatedDma&)=delete;
	NativeTranslatedDma& operator=(const NativeTranslatedDma&)=delete;
	void bindPreSwitch(void* cookie,bool (*valid)(void*,uint64_t),
		bool (*released)(void*,uint64_t),const LegacyEntry* entry=nullptr) {
		fEntry=entry;
		fGuardCookie=cookie;
		fBeforeSwitch=valid;
		fBeforeFree=released;
	}
	DmaLeaseResult acquire();
	uint64_t epoch() const;
	bool verify(uint64_t);
	CopyMemoryPolicy policy(uint64_t);
	bool release();
	DmaOwner callbacks();
#ifdef N150_DESKTOP_SESSION
#ifdef N150_DESKTOP_VCS
	n150_media::NativeVcsBacking* vcs(uint64_t e) {
		return frameSnapshot(e) && fFrames.fVcs.domain(this,e) ? &fFrames.fVcs:nullptr;
	}
#endif
#ifdef N150_DESKTOP_RCS
#ifdef N150_DESKTOP_IRIS
	friend class CandidateEngineOwner;
private:
	// Installed only during an exclusive RCS peer interval. A park
	// receipt alone is not evidence that this particular batch ran.
	struct IrisBorrow {
		void* peer;
		bool (*held)(void*,uint64_t);
		void* executor;
		bool (*retired)(void*,uint64_t,const rcs_file::Ticket&);
	} fIrisBorrow{};
	bool irisHeld(uint64_t e) {
		return fIrisBorrow.peer && fIrisBorrow.held(fIrisBorrow.peer,e)
			&& fWorkDepth && frameSnapshot(e) && verify(e) && fScope.scanoutStillHeld(e);
	}
public:
#endif
	NativeRcsBacking* rcs(uint64_t e) {
		return frameSnapshot(e) && fFrames.fRcs.releasable() ? &fFrames.fRcs:nullptr;
	}
#endif
	// Only the serialized desktop session may borrow this CPU allocation.
	// The former reference becomes the output after rearm.
	void* frameSnapshot(uint64_t e,bool output=false) {
		return e && e==epoch() && fAttached && fImage.fPublished && fFrames.fShadow>=0
			&& fFrames.fDomain.epoch==e && fRegisters.state()==VtdRegisterLease::Active
			&& !fPriorLost && !fReturnLost && !fRecoveryLost && !fRecoveryDepth
			? (output ? fFrames.fDesktop.reference():fFrames.fDesktop.spare()) : nullptr;
	}
#endif
	int32_t nativeStatus() const { return fNativeStatus; }
	void reportFailure(uint32_t stage,uint32_t failure,int32_t status) {
		latchFailure(stage,failure,status);
	}
	void reportCleanup(int32_t status);
	void reportCachePolicy(uint64_t epoch,const CachePolicyDiagnostic&);
	bool enter(uint64_t,bool recovery);
	bool leave(uint64_t,bool recovery);
	bool beginReturn(const BcsReturn&);
	bool returnHeld(uint64_t);
	bool parkForCachePolicy();
	bool cachePolicyParked();
	bool unparkAfterCachePolicy();
private:
	void* fGuardCookie=nullptr;
	bool (*fBeforeFree)(void*,uint64_t)=nullptr;
	const LegacyEntry* fEntry=nullptr;
	bool (*fBeforeSwitch)(void*,uint64_t)=nullptr;
	static VtdRegisterIo io(NativeTranslatedDma*);
	bool workAllowed();
	template<class F> bool guarded(bool recovery,F operation) {
		const uint64_t e=epoch();
		if (!enter(e,recovery)) return false;
		const bool ok=operation();
		return leave(e,recovery) && ok;
	}
	bool hold();
	bool map(uint64_t,uint64_t&,bool writable);
	bool seal();
	bool drop();
	bool restoreMapping();
	bool readPrior(uint64_t,uint64_t*);
	VtdOldRead priorReader();
	bool matchPrior();
	void record(n150_phase phase);
	void latchFailure(uint32_t stage,uint32_t failure,int32_t nativeStatus);
	void setDmaState(uint32_t state);
	bool buildPolicy(const NativeScanoutInfo&);
	NativeIdentityBackend& fScope; // only the common display/firmware lease
	const IdentityBackend fScopeOps;
	const NativeTranslatedHandoff fHandoff;
	VtdRegisterLease fRegisters;
#ifdef N150_DESKTOP_SESSION
	NativeFrameArena fFrames;
#endif
	NativeVtdImage fImage;
	VtdPredecessor* fPrior=nullptr;
	uint64_t fOriginalRoot=0;
	uint64_t fDiagnosticEpoch=0;
	uint64_t fCompare[512]{};
	uint32_t fFirstFailure=0,fFailureStage=0;
	int32_t fNativeStatus=0;
	uint32_t fDmaState=N150_DMA_NOT_STARTED;
	uint32_t fPriorReadFailure=0,fPriorReadStage=N150_FAIL_STAGE_PRIOR_TABLE_READ;
	int32_t fPriorReadNativeStatus=0;
	int32_t fPriorArea=-1;
	IdentityInventory fInfo{};
	VtdMapPlan fPreserved{},fPending{};
	DmaRange fHostDenied[64]{},fAperture{};
	size_t fHostCount=0;
	unsigned fHostBits=0;
	uint16_t fDomain=0;
	uint64_t fNext=0;
	int32_t fMmio=-1;
	void* fRegistersCpu=nullptr;
	unsigned fWorkDepth=0,fRecoveryDepth=0;
	bool fRecoveryLost=false,fParkAttempted=false;
	bool fRetiredPark=false,fReturnLost=false;
	bool fCacheParkAttempted=false,fCacheParked=false;
	bool fRetained=false,fReady=false,fAttached=false,fPriorLost=false;
};
}
#endif
