// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_ENGINE_OWNER_H
#define RENKU_RUN002_CANDIDATE_ENGINE_OWNER_H
#include "NativeCopySession.h"
#include "NativeVtdOwner.h"
#include "NativeTranslatedDma.h"
#ifdef N150_DESKTOP_SESSION
namespace n150_media { struct VcsParkReturn; }
struct n150_peer_control;
#endif
namespace n150_copy {
struct RcsParkReturn;
const GgttProvider* windowProvider(const NativeCopyAuthority&);
// The separately booted candidate may construct one resident instance
// after platform qualification, never one owner per file descriptor.
// Local callers serialize operations. No report, ioctl, fail-open defaults
// or positive platform profile exists in this build.
class CandidateEngineOwner {
public:
	CandidateEngineOwner(NativeVtdPlatform,NativePowerOwner,NativeHardwareFence,
		KernelBcsContextProfile,NativeCopyAuthority,NativeTranslatedHandoff);
	CandidateEngineOwner(const CandidateEngineOwner&)=delete;
	CandidateEngineOwner& operator=(const CandidateEngineOwner&)=delete;
	int32_t start(DmaRange regs,GgttSpan allowed,NativeWakeProfile wake);
#ifdef N150_DESKTOP_SESSION
	// Serialized by the service with all BCS submissions and shutdown.
	volatile uint32_t* pausePeer(uint64_t,unsigned);
	bool peerHeld(uint64_t,unsigned);
	bool resumePeer(uint64_t,unsigned,const n150_media::VcsParkReturn* proof=nullptr,
		const RcsParkReturn* renderStatus=nullptr);
#ifdef N150_DESKTOP_RCS
	bool renderPower(uint64_t,RenderPower&);
	bool coldInventory(uint64_t e,RenderPower& p,RcsClockSource& r) {
		if (!pinPeer(e,1)) return false;
		const bool ok=peerHeld(e,1) && fSession.coldInventory(e,p,r);
		return unpinPeer(e,1) && ok;
	}
#ifdef N150_DESKTOP_IRIS
#ifdef N150_DESKTOP_LIVE_PORTS
	bool renderIdentity(uint64_t e,uint32_t& pci,uint32_t& subsystem,uint32_t& revision) {
		return active(e) && fIdentity.renderIdentity(e,pci,subsystem,revision) && active(e);
	}
	bool renderPci(uint64_t e,pci_info& data) {
		return peerHeld(e,1) && fSession.renderPci(e,data) && peerHeld(e,1);
	}
	bool ownIris(uint64_t e,void* executor,uint32_t serial);
	bool isolatedIris(uint64_t e,void* executor,uint32_t serial);
	bool dropIris(uint64_t e,void* executor,uint32_t serial);
#endif
	// Only a kernel executor holding the same peer can install its
	// ticket verifier. No callback or BO address crosses the device ABI.
	NativeRcsIrisBacking* borrowIris(uint64_t e,void* executor,
		bool (*retired)(void*,uint64_t,const rcs_file::Ticket&));
	bool returnIris(uint64_t e,void* executor);
#endif
	NativeRcsBacking* render(uint64_t e,GgttSpan& screen,GgttSpan (&denied)[4],unsigned& pat) {
		return peerHeld(e,1) && fIdentity.scanoutStillHeld(e,&screen)
			&& fSession.renderLimits(e,denied,pat) ? fTranslated.rcs(e):nullptr;
	}
#endif
#ifdef N150_DESKTOP_VCS
	n150_media::NativeVcsBacking* video(uint64_t e) {
		return peerHeld(e,2) ? fTranslated.vcs(e):nullptr;
	}
#endif
	void* peerDomain() { return &fTranslated; }
	bool pinPeer(uint64_t e,unsigned i) {
		return peerHeld(e,i) && fTranslated.enter(e,false);
	}
	bool unpinPeer(uint64_t e,unsigned i) {
		return i && fPeer==i && fTranslated.leave(e,false) && peerHeld(e,i);
	}
	bool paused() const { return fPeer!=0; }
	uint64_t present(uint64_t serial) {
		return fSession.proofClock() && fIdentity.present(serial) ? fIdentity.token():0;
	}
	void* frameSnapshot(uint64_t e,bool output=false) {
		return e && e==fIdentity.token() ? fTranslated.frameSnapshot(e,output):nullptr;
	}
	bool active(uint64_t e) {
		return e && e==fIdentity.token() && fIdentity.routeStillHeld(e)
			&& fTranslated.callbacks().stillUsable(&fTranslated);
	}
#endif
	bool beginSeries(unsigned count) { return fSession.beginSeries(count); }
	bool beginRenewableSeries() { return fSession.beginRenewableSeries(); }
	void reportRenderFailure(JobStatus state) { fSession.reportRenderFailure(state); }
	uint32_t currentTag() const { return fSession.currentTag(); }
	void milestones(uint64_t& v,uint64_t& d,uint64_t& l) const { fSession.milestones(v,d,l); }
	JobStatus prepare(uint64_t client,Pattern);
	JobStatus prepareBlt(uint64_t client,const BltRequest&,const void* source,void* destination);
	JobStatus prepareBlt(uint64_t client,const BltBatch&,const void* source,void* destination);
#ifdef N150_DESKTOP_SESSION
	JobStatus prepareBlt(uint64_t client,const FrameList&,const void* source,void* destination);
#endif
	JobStatus submit(uint64_t client,uint64_t deadlineUs,uint64_t clockFloor=0);
	JobStatus poll(Check&,const uint64_t* entryClock=nullptr);
	JobStatus cancel(uint64_t client);
	void traceBoot(uint64_t prepare) { fSession.traceBoot(prepare); }
	uint64_t proofClock() const { return fSession.proofClock(); }
	void rejectStart(const char* reason,int32_t error) { fSession.rejectStart(reason,error); }
	void diagnostic(PrepareDiagnostic& out) const { fSession.diagnostic(out); }
	bool topology(Topology46d4& out) { return fSession.topology(out); }
	int32_t close(); // failed close keeps the whole owner resident
private:
	static NativeCopyAuthority gatedAuthority(CandidateEngineOwner*);
	const NativeCopyAuthority fPlatform;
	NativeVtdOwner fVtd;
	NativeIdentityBackend fIdentity;
	NativeTranslatedDma fTranslated;
	NativeCopySession fSession;
#ifdef N150_DESKTOP_SESSION
#ifdef N150_DESKTOP_VCS
	bool observeVd0(uint64_t e,unsigned phase);
#endif
#ifdef N150_DESKTOP_LIVE_PORTS
	void* fIrisExecutor=nullptr;
	uint32_t fIrisSerial=0;
#endif
	n150_peer_control* fControl=nullptr;
	unsigned fPeer=0;
	BcsPause fPause{};
#endif
};
}
#endif
