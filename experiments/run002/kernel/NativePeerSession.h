// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_PEER_SESSION_H
#define RENKU_RUN002_NATIVE_PEER_SESSION_H
#include "CandidateEngineOwner.h"
#include "BcsDeviceState.h"
#include "EngineTopology46d4.h"
#include <boot_item.h>
#ifdef N150_DESKTOP_RCS
#include "NativeRcsPicture.h"
#ifdef N150_DESKTOP_IRIS
#include "NativeRcsIrisSession.h"
#endif
#endif
#ifdef N150_DESKTOP_VCS
#include "NativeVcsPark.h"
#include "NativeVcsPicture.h"
#include "NativeVcsPrediction.h"
#endif

namespace n150_copy {
// One resident object. Only the publisher's serialized desktop service can
// request these fixed frames. Never accept addresses, batch data or a lease
// identity from the client. A failed return leaves the owner pinned.
class NativePeerSession {
public:
#ifdef N150_DESKTOP_RCS
	// Recovery inside this peer interval may finish under the active
	// Work pin only. Switching to VT-d Restore would invalidate canLend
	// before unbound() can recheck ownership. A lost pin stays pinned.
	static RcsRetainedOwner retainedRender(CandidateEngineOwner& owner,volatile uint32_t* page) {
		return {&owner,page,
			[](void* c,uint64_t e){ return self(c).peerHeld(e,1); },
			[](void* c,uint64_t e,bool){ return self(c).pinPeer(e,1); },
			[](void* c,uint64_t e,bool){ return self(c).unpinPeer(e,1); },
			[](void*) -> int64_t { return system_time(); },
			[](void*,unsigned us){ snooze(us); }};
	}
	bool renderTried() const { return fRenderTried; }
#ifdef N150_DESKTOP_IRIS
	// Same boot, same display and only after resumePeer accepted the
	// hardware return. Neither the syslog nor an ioctl supplies pixels.
	bool renderEvidence(CandidateEngineOwner& owner,uint64_t epoch,RcsParkReturn& proof,
		uint32_t (&pixels)[1024]) {
		if (&owner!=fRenderOwner || owner.paused() || !owner.active(epoch)) return false;
		const auto stop=fRender.returned();
		if (!stop.valid(epoch) || !fRender.takeDesktop(epoch,pixels)) return false;
		fRenderOwner=nullptr;
		if (!owner.active(epoch)) return false;
		proof=stop;
		return true;
	}
#endif
	status_t draw(CandidateEngineOwner& owner,uint64_t epoch,uint32_t serial,uint64_t completed,
		bool& notStarted) {
		if (!epoch || !serial || fRenderTried || owner.paused()) return B_NOT_ALLOWED;
		size_t bytes=0;
		const auto* item=get_boot_item(RENKU_RCS_GRANT_ITEM,&bytes);
		if (!item || bytes!=sizeof(n150_rcs_grant)) return B_NOT_SUPPORTED;
		n150_rcs_grant gate{};
		memcpy(&gate,item,sizeof(gate));
		if (gate.version!=1 || gate.size!=sizeof(gate) || !gate.claim || !gate.holds
			|| !gate.load || !gate.store || !gate.sync || !gate.release) return B_BAD_DATA;
		Topology46d4 topo{};
		if (!owner.topology(topo) || topo.epoch!=epoch || !topo.canStageRcs())
			return B_NOT_SUPPORTED;
		fRenderTried=true;
		auto* page=owner.pausePeer(epoch,1);
		if (!page) return B_NOT_ALLOWED;
		const auto ready=coldMode(owner,page,epoch,1,serial,completed,notStarted,&topo);
		if (ready!=B_OK) return ready;
		const auto lease=retainedRender(owner,page);
		unsigned pat=4;
		GgttSpan screen{},denied[4]{};
		RenderPower a{},b{};
		RcsContextProfile profile{};
		auto* backing=owner.render(epoch,screen,denied,pat);
		// 46D4 Gen12.0 only. RcsContext constructs the timestamp, command
		// buffer and scratch restore sequence and validates every word
		// before LOAD. Both power samples require idle CCS_AUX_INV.
		const bool wa=backing && pat==3 && page[0x29c/4]!=UINT32_MAX
			&& (page[0x29c/4]&8) && page[0x234/4]==1 && (page[0x9c/4]&0x300)==0x300;
		const bool aux=wa && owner.renderPower(epoch,a) && owner.renderPower(epoch,b);
#ifdef __HAIKU__
		dprintf("N150_RENDER_PRE gen=%llu backing=%u pat=%u wa=%u aux=%u dss=%lu eu1=%lu eu2=%lu slices1=%lu slices2=%lu\n",
			(unsigned long long)epoch,unsigned(backing!=nullptr),pat,unsigned(wa),unsigned(aux),
			(unsigned long)topo.geometryDss,(unsigned long)a.eu,(unsigned long)b.eu,
			(unsigned long)a.slices,(unsigned long)b.slices);
#endif
		status_t rc=B_NOT_SUPPORTED;
		if (aux && nativeRcsProfile(topo,{a.eu,a.slices,a.dss},{b.eu,b.slices,b.dss},
			wa,aux,profile)) {
#ifdef __HAIKU__
			// Physical engine masks, never codec capabilities or a grant.
			dprintf("N150_RCS_TOPO gen=%llu dss_mask=%u eu_mask_per_dss=%u vcs_mask=%u vecs_mask=%u\n",
				(unsigned long long)epoch,unsigned(a.dss),unsigned(a.enabledEuMask()),
				unsigned(topo.vcsPhysical),unsigned(topo.vecsPhysical));
#endif
			const auto at=system_time();
			if (at>0 && at<INT64_MAX-350000)
				rc=fRender.verify(*backing,gate,lease,topo,screen,denied,4,profile,pat,at+350000);
		}
		const auto proof=fRender.returned();
		const bool returned=!fRender.retained()
			&& owner.resumePeer(epoch,1,nullptr,proof.epoch ? &proof:nullptr);
#ifdef __HAIKU__
		dprintf("N150_RCS_DRAW rc=%ld loaded=%u pixels=%u returned=%u gen=%llu client=%llu completed_before=%llu\n",
			long(rc),unsigned(proof.valid(epoch)),unsigned(rc==B_OK ? 1024:0),unsigned(returned),
			(unsigned long long)epoch,(unsigned long long)serial,(unsigned long long)completed);
#else
		(void)completed;
#endif
		if (!returned) return B_BUSY;
		if (rc!=B_OK) return rc;
		if (!proof.valid(epoch)) return B_BAD_DATA;
#ifdef N150_DESKTOP_IRIS
		fRenderOwner=&owner;
#endif
		return B_OK;
	}
#endif
#ifdef N150_DESKTOP_VCS
	bool videoTried() const { return fVideoTried; }
	status_t video(CandidateEngineOwner& owner,uint64_t epoch,uint32_t serial,uint64_t completed,
		bool prediction,bool& notStarted,n150_media::VcsContinuation* chain=nullptr) {
		if (chain && (fVideoTried || !prediction || chain->last())) return B_NOT_ALLOWED;
		// Only the same publisher of the fixed IP test may continue.
		// It must have completed another verified BCS frame since return.
		const bool repeat=fVideoTried;
		if (!serial || !epoch || owner.paused() || (repeat
			&& (!prediction || !fReturned || fVideoOwner!=&owner || serial!=fClient
				|| !fProof.valid(epoch) || !fProof.serial || fProof.id>2043
				|| completed<=fCompleted))) return B_NOT_ALLOWED;
		size_t bytes=0;
		const auto* item=get_boot_item(RENKU_VCS_GRANT_ITEM,&bytes);
		if (!item || bytes!=sizeof(n150_vcs_grant)) return B_NOT_SUPPORTED;
		n150_vcs_grant grant{};
		memcpy(&grant,item,sizeof(grant));
		if (grant.version!=1 || grant.size!=sizeof(grant) || !grant.claim
			|| !grant.install || !grant.bound || !grant.release) return B_BAD_DATA;
		if (repeat && (grant.claim!=fGrant.claim || grant.install!=fGrant.install
			|| grant.bound!=fGrant.bound || grant.release!=fGrant.release)) return B_NOT_ALLOWED;
		fVideoTried=true;
		auto* page=owner.pausePeer(epoch,2);
		if (!page) return B_NOT_ALLOWED;
		if (!repeat) {
			const auto ready=coldMode(owner,page,epoch,2,serial,completed,notStarted);
			if (ready!=B_OK) return ready;
		}
		fReturned=false;
		auto* backing=owner.video(epoch);
		const n150_media::VcsParkLease lease{&owner,owner.peerDomain(),epoch,page,
			[](void* c,uint64_t e){ return self(c).peerHeld(e,2); },
			[](void* c,uint64_t e){ return self(c).pinPeer(e,2); },
			[](void* c,uint64_t e){ return self(c).unpinPeer(e,2); },
			[](void*) -> int64_t { return system_time(); },
			[](void*,unsigned us){ snooze(us); },prediction,chain};
		status_t rc=backing ? (repeat ? fVideo.resume(*backing,lease,fProof)
			:fVideo.start(*backing,lease)):B_NOT_ALLOWED;
		// A mismatched second turn cannot be released on an old receipt.
		if (repeat && rc!=B_OK) return B_BUSY;
		uint32_t y=UINT32_MAX,uv=UINT32_MAX,verified=0;
		if (rc==B_OK) rc=prediction ? n150_media::runVcsPrediction(epoch,serial,verified,y,uv)
			:n150_media::runVcsPicture(epoch,serial,y,uv);
		n150_media::VcsParkReturn proof{};
		const bool next=!chain && prediction && rc==B_OK && verified==3 && !y && !uv;
		const auto stopped=next ? fVideo.suspend(proof):fVideo.stop();
		const bool loaded=stopped==B_OK && (next ? proof.valid(epoch):fVideo.receipt(proof));
		const bool fresh=loaded && (!repeat || proof.newer(fProof));
		const bool returned=stopped==B_OK && (!next || fresh)
			&& (!repeat || !loaded || fresh) && owner.resumePeer(epoch,2,loaded ? &proof:nullptr);
		// The bootstrap case detaches the fixed decoder entirely. Only
		// the returned, independently verified IP sequence can seed the
		// next kernel receiver. Never suspend it as a hidden file owner.
		if (chain && returned && loaded && rc==B_OK && verified==3 && !y && !uv
			&& proof.id==3 && proof.serial==3 && chain->returned(proof)) {
			fClient=serial;
			fVideoOwner=&owner;
			fProof=proof;
			fGrant=grant;
			fContinuation=chain;
		}
		if (returned && next) {
			fClient=serial;
			fVideoOwner=&owner;
			fGrant=grant;
			fProof=proof;
			fCompleted=completed;
			fReturned=true;
		}
#ifdef __HAIKU__
		if (prediction) {
			dprintf("N150_VCS_IP rc=%ld loaded=%u verified=%lu y_errors=%lu uv_errors=%lu stop=%ld returned=%u gen=%llu client=%llu completed_before=%llu\n",
				long(rc),unsigned(loaded),static_cast<unsigned long>(verified),static_cast<unsigned long>(y),
				static_cast<unsigned long>(uv),long(stopped),unsigned(returned),
				(unsigned long long)epoch,(unsigned long long)serial,(unsigned long long)completed);
		} else dprintf("N150_VCS_IDR rc=%ld loaded=%u y_errors=%lu uv_errors=%lu stop=%ld returned=%u gen=%llu client=%llu completed_before=%llu\n",
			long(rc),unsigned(loaded),static_cast<unsigned long>(y),static_cast<unsigned long>(uv),
			long(stopped),unsigned(returned),
			(unsigned long long)epoch,(unsigned long long)serial,(unsigned long long)completed);
#else
		(void)completed;
#endif
		if (!returned) return B_BUSY;
		if (rc!=B_OK) return rc;
		return loaded && !y && !uv && (!prediction || verified==3) && (!chain || chain->ready(epoch))
			? B_OK:B_BAD_DATA;
	}
	bool verifiedVideo(CandidateEngineOwner& owner,uint64_t epoch,
		const n150_media::VcsContinuation& chain,const n150_vcs_grant& gate) const
	{
		return fVideoTried && !fReturned && fClient && fContinuation==&chain
			&& fVideoOwner==&owner && !owner.paused() && fProof.valid(epoch)
			&& fProof.id==3 && chain.ready(epoch) && fProof.serial==chain.last()
			&& fGrant.claim==gate.claim && fGrant.install==gate.install
			&& fGrant.bound==gate.bound && fGrant.release==gate.release;
	}
	status_t closeVideo(CandidateEngineOwner& owner)
	{
		if (owner.paused()) return B_BUSY;
		if (!fReturned) return B_OK;
		if (fVideoOwner!=&owner || fVideo.stop()!=B_OK) return B_BUSY;
		fReturned=false;
		fVideoOwner=nullptr;
		return B_OK;
	}
#endif
private:
#ifdef N150_DESKTOP_RCS
	// Separate observation only. The two samples bracket the counter
	// interval and use no AUX mapping. No fields survive this peer turn.
	struct ColdReport {
		RcsClockSource rate[2]{};
		RenderPower power{};
		RcsColdReading readings[3]{};
		RcsColdStatus status=RcsColdStatus::Preimage;
		bool capture(CandidateEngineOwner& owner,volatile uint32_t* page,
			const Topology46d4& topo,const BcsDeviceState& state) {
			const auto e=topo.epoch;
			if (!owner.coldInventory(e,power,rate[0]) || power.dss!=topo.geometryDss)
				return false;
			if (power.valid())
				status=NativeRcsPlatform::coldClock(retainedRender(owner,page),e,state,readings);
			RenderPower after{};
			return status!=RcsColdStatus::Lost && owner.coldInventory(e,after,rate[1])
				&& power.eu==after.eu && power.slices==after.slices && power.dss==after.dss;
		}
#if defined(__HAIKU__) || defined(N150_TEST_VD0_OBSERVATIONS)
		void report(const Topology46d4& topo) const {
			const auto gen=(unsigned long long)topo.epoch;
			dprintf("N150_RCS_COLD_RATE gen=%llu ctc0=%u rpm0=%u ctc1=%u rpm1=%u nominal_hz=%u\n",
				gen,unsigned(rate[0].ctc),unsigned(rate[0].rpm),unsigned(rate[1].ctc),
				unsigned(rate[1].rpm),unsigned(rate[0].nominalHz(rate[1])));
			if (power.valid())
				dprintf("N150_RCS_COLD_TOPO gen=%llu dss_mask=%u eu_disable=%u slice_enable=%u eu_mask_per_dss=%u vcs_mask=%u vecs_mask=%u\n",
					gen,unsigned(power.dss),unsigned(power.eu),unsigned(power.slices),
					unsigned(power.enabledEuMask()),unsigned(topo.vcsPhysical),unsigned(topo.vecsPhysical));
			if (status!=RcsColdStatus::Sampled) {
				dprintf("N150_RCS_COLD_NO_CLOCK gen=%llu reason=%s\n",gen,
					status==RcsColdStatus::Preimage ? "preimage":
					status==RcsColdStatus::Deadline ? "deadline":"unstable");
				return;
			}
			for (unsigned i=0;i<3;i++)
				dprintf("N150_RCS_COLD_CLOCK gen=%llu sample=%u begin_us=%lld end_us=%lld ticks=%llu valid=1\n",
					gen,i,(long long)readings[i].begin,(long long)readings[i].end,
					(unsigned long long)readings[i].ticks);
		}
#endif
	};
#endif
#if defined(N150_DESKTOP_RCS) || defined(N150_DESKTOP_VCS)
	// A cold peer can be parked in Legacy even when BCS is in Execlists.
	// This is checked before any job, backing grant, HWSP or control write.
	// Only an exact, stopped, stable cold state is eligible for a clean
	// return. A stale completion, mode drift or uncertain STOP stays fatal.
	static status_t coldMode(CandidateEngineOwner& owner,volatile uint32_t* page,
		uint64_t epoch,unsigned engine,uint32_t serial,uint64_t completed,bool& notStarted,
		const Topology46d4* topology=nullptr)
	{
		notStarted=false;
		if (!owner.peerHeld(epoch,engine)) return B_BUSY;
		const auto sample=[page] {
			return BcsDeviceState{page[0x234/4],page[0x29c/4],page[0x9c/4],
				page[0x3c/4],page[0xb0/4],page[0xb8/4]};
		};
		const auto state=sample();
		if (!state.inactive(false) || (state.miMode&0x300u)!=0x300u || !state.same(sample())
			|| !owner.peerHeld(epoch,engine)) return B_BUSY;
		if ((state.graphicsMode&8) && (engine!=1 || state.elsq==1)) return B_OK;
		if (state.ringCtl || state.elsq>1) return B_BUSY;
#ifdef N150_DESKTOP_RCS
		ColdReport report{};
		if (engine==1 && (!topology || topology->epoch!=epoch || !topology->canStageRcs()
			|| !report.capture(owner,page,*topology,state) || !owner.peerHeld(epoch,engine)
			|| !state.same(sample()) || !state.same(sample()) || !owner.peerHeld(epoch,engine)))
			return B_BUSY;
#else
		(void)topology;
#endif
		if (!owner.resumePeer(epoch,engine) || owner.paused()) return B_BUSY;
#if defined(N150_DESKTOP_RCS) && (defined(__HAIKU__) || defined(N150_TEST_VD0_OBSERVATIONS))
		if (engine==1) report.report(*topology);
#endif
#ifdef __HAIKU__
		dprintf("N150_PEER_SKIP engine=%u reason=%s loaded=0 returned=1 gen=%llu client=%llu completed_before=%llu\n",
			engine,(state.graphicsMode&8) ? "cold_el":"legacy",(unsigned long long)epoch,
			(unsigned long long)serial,(unsigned long long)completed);
#else
		(void)serial;
		(void)completed;
#endif
		notStarted=true;
		return B_NOT_SUPPORTED;
	}
#endif
#ifdef N150_DESKTOP_RCS
	bool fRenderTried=false;
	NativeRcsPicture fRender;
#ifdef N150_DESKTOP_IRIS
	CandidateEngineOwner* fRenderOwner=nullptr;
#endif
#endif
	static CandidateEngineOwner& self(void* p) { return *static_cast<CandidateEngineOwner*>(p); }
#ifdef N150_DESKTOP_VCS
	bool fVideoTried=false,fReturned=false;
	CandidateEngineOwner* fVideoOwner=nullptr;
	uint32_t fClient=0;
	uint64_t fCompleted=0;
	n150_vcs_grant fGrant{};
	n150_media::VcsParkReturn fProof{};
	n150_media::VcsContinuation* fContinuation=nullptr;
	n150_media::NativeVcsPark fVideo;
#endif
};
}
#endif
