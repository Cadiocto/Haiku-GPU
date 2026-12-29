// SPDX-License-Identifier: MIT
#ifndef N150_NATIVE_ENGINE_PARK_H
#define N150_NATIVE_ENGINE_PARK_H
#include "PlatformEvidence.h"
#include "BcsDeviceState.h"
#include "EngineTopology46d4.h"
#include "NativeScanout.h"
#ifdef N150_DESKTOP_SESSION
#include "NativeVcsParkLease.h"
#include "NativeRcsParkLease.h"
#endif
#include "TransitionClock.h"
namespace n150_copy {
// One cold boot only. Only the cold owner can reset BCS0. No display, PCI or DRHD writes.
// The caller owns GT + render forcewake until finish() has succeeded.
class NativeEnginePark {
public:
	TransitionClock& clock() { return fClock; }
	bool begin(const NativeScanoutInfo&,uint64_t epoch,bool (*held)(uint64_t),n150_platform_status&,
		const BcsReturn* retired=nullptr);
	bool held(bool includeCopy) const;
#ifdef N150_DESKTOP_SESSION
	// Separate instance, never the owner of the cache or VT-d transition.
	bool pause(const NativeScanoutInfo&,uint64_t,bool (*)(uint64_t),const BcsPause&);
	volatile uint32_t* peer(unsigned index);
	bool peersHeld(unsigned index) const;
	bool resume();
	bool sampleRender(DmaRange,RenderPower&);
	bool rememberRcs(uint64_t e,const RcsParkReturn& proof) {
		if (!proof.valid(e) || (fEpoch && e!=fEpoch)
			|| (fRender.epoch && !proof.newer(fRender))) return false;
		fRender=proof;
		return true;
	}
	bool rememberVcs(uint64_t e,const n150_media::VcsParkReturn& proof) {
		if (!proof.valid(e) || (fEpoch && e!=fEpoch)
			|| (fVideo.epoch && !proof.newer(fVideo))) return false;
		fVideo=proof;
		return true;
	}
#endif
	const BcsOriginal& baseline() const { return fImage; }
	bool request(uint64_t e,const LegacyEntry& entry,bool (*admit)(uint64_t)) {
		if (!e || e!=entry.epoch || fSampled || fImage.entry.epoch
			|| fImage.epoch || fLost || attempted()) return false;
		if (!admit) return false;
		fAdmit=admit;
		fImage.entry=entry;
		return true;
	}
	bool saveOriginal(uint64_t);
	void phase(BcsOriginal::Phase value) { fPhase=value; }
	bool sealReturn(uint64_t);
	bool finish();
	bool attempted() const { return fCount!=0 || fWake || fStop || fArmed || fLost; }
private:
	struct Page { uint32_t offset; int32_t area; volatile uint32_t* words; bool writable; };
	Page fPages[12]{};
#ifdef N150_DESKTOP_SESSION
	BcsPause fPause{};
	n150_media::VcsParkReturn fVideo{};
	RcsParkReturn fRender{};
	RenderPower fRenderPower{};
#ifdef N150_DESKTOP_RCS
	RcsClockSource fRcsClock{};
	bool fRateReported=false;
#endif
	bool fAuxPage=false,fVideoTurn=false;
#endif
	TransitionClock fClock{};
	unsigned fCount=0;
	uint64_t fEpoch=0;
	bool (*fHeld)(uint64_t)=nullptr;
	bool (*fAdmit)(uint64_t)=nullptr;
	uint32_t fPresent=0,fWake=0,fStop=0;
	bool fArmed=false,fLost=false;
	// Remains valid for the subsequent cache rollback in this same epoch.
	BcsReturn fRetired{};
	bool fOriginalMode=false;
	BcsOriginal fImage{};
	BcsOriginal fFirmware{}; // immutable after the pre-reset capture, never restored
	BcsOriginal::Phase fPhase=BcsOriginal::Capture;
	GtFault::Phase fGtPhase=GtFault::Capture;
	bool fSampled=false;
	bool fSealed=false;
	bool original() const;
	bool adopt(BcsOriginal&);
	bool resetCopy(BcsOriginal&,uint64_t);
	bool resetIdle() const;
	bool resetState(GtFault::Phase) const;
	bool fBcsMapped=false;
	mutable bool fOwnsRequest=false;
	mutable bool fDomainPending=false;
	mutable bool fAwaitReady=false;
	bool fClearing=false;
	TopologyFuseWords fFuse{};
	bool map(DmaRange,uint32_t,bool);
	uint32_t read(uint32_t) const;
	bool write(uint32_t,uint32_t);
	bool safe() const;
	bool powerState() const;
	bool peersStopped() const;
	bool wake(unsigned,bool);
	bool quiescent(unsigned,bool,BcsDeviceState* video=nullptr) const;
	bool heldSnapshot(bool,BcsDeviceState*) const;
	bool stop(unsigned,bool);
};
}
#endif
