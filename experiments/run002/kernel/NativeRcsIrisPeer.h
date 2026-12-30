// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_IRIS_PEER_H
#define RENKU_RUN002_NATIVE_RCS_IRIS_PEER_H
#ifdef N150_DESKTOP_IRIS
#include "NativePeerSession.h"
#include "NativeRcsIrisPort.h"
#include <new>
#ifdef N150_DESKTOP_IRIS_PORT
#include <module.h>
#endif

namespace n150_copy {
// One kernel resident, preauthorized control file. The parent pins the
// reference, callbacks and identity until release. It serializes connect,
// control, service and close under the same guard as the desktop queue.
// No field of this structure is read from the file or a user buffer.
struct RcsIrisPeerPolicy {
	void* cookie;
	int32_t team;
	uint32_t serial;
	uint64_t epoch;
	rcs_file::Device device;
	uint32_t timestampHz;
	bool contextIsolation;
	RenderPower census;
	RcsIrisProgram reference;
	bool (*live)(void*,uint64_t,uint32_t);
	bool (*timestamp)(void*,uint64_t,uint64_t&);
	bool (*resetStats)(void*,uint64_t,uint32_t,rcs_file::ResetCounts&);
};
#ifdef N150_DESKTOP_IRIS_PORT
// Private control profile only. No user payload or caller-selected program.
// reference supplies a pinned, independently certified kernel allocation.
// authorize is a pure policy query under the display mutex. Return an empty
// reference in policy. All callbacks stay valid until the final module put.
#define RENKU_IRIS_AUTHORITY "generic/n150_offscreen_review/iris_authority/v1"
struct RcsIrisAuthority {
	module_info info;
	uint32_t version,size;
	bool (*reference)(uint64_t publisher,RcsIrisProgram&);
	bool (*authorize)(uint64_t publisher,int32_t team,uint64_t epoch,uint32_t serial,
		RcsIrisPeerPolicy&);
};
#endif
class NativeRcsIrisPeer {
	friend class NativeIrisIssuer;
	using Ticket=rcs_file::Ticket;
public:
	NativeRcsIrisPeer()=default;
	NativeRcsIrisPeer(const NativeRcsIrisPeer&)=delete;
	NativeRcsIrisPeer& operator=(const NativeRcsIrisPeer&)=delete;
	bool inherit(const RcsParkReturn& proof,uint64_t epoch) {
		if (fOwner || fPrevious.epoch || retained() || !fDesktop.inheritIris(proof,epoch))
			return false;
		fPrevious=proof;
		return true;
	}
	bool connect(CandidateEngineOwner& owner,const RcsIrisPeerPolicy& p,
		const n150_rcs_grant& gate) {
		Topology46d4 topo{};
		if (fOwner || (fPrevious.epoch && !fPrevious.valid(p.epoch))
			|| !p.cookie || !p.live || !p.serial || !p.epoch || p.team<=0
			|| !p.timestampHz || p.timestampHz>INT32_MAX || !p.contextIsolation
			|| !p.reference.bytes || p.reference.size!=65536 || !p.census.valid()
			|| gate.version!=1 || gate.size!=sizeof(gate) || !gate.claim || !gate.holds
			|| !gate.load || !gate.store || !gate.sync || !gate.release
			|| !p.live(p.cookie,p.epoch,p.serial) || owner.paused() || !owner.active(p.epoch)
			|| !owner.topology(topo) || topo.epoch!=p.epoch || !topo.canStageRcs()
			|| topo.geometryDss!=p.census.dss) return false;
		fOwner=&owner;
		fPolicy=p;
		fGate=gate;
		RcsIrisSessionOwner o{};
		o.cookie=this;
		o.team=p.team;
		o.serial=p.serial;
		o.epoch=p.epoch;
		o.device=p.device;
		o.hardware.timestampHz=p.timestampHz;
		o.hardware.contextIsolation=p.contextIsolation;
		const uint16_t enabled=p.census.enabledEuMask();
		for (unsigned i=0;i<6;i++) if (p.census.dss&(1u<<i)) {
			o.hardware.euMasks[i]=enabled;
			o.hardware.dss=i+1;
		}
		o.reference=p.reference;
		o.live=[](void* c,uint64_t e,uint32_t s) { return self(c).live(e,s); };
		o.begin=[](void* c,uint64_t e,const Ticket& t,RcsIrisLease& l) {
			return self(c).begin(e,t,&l,nullptr);
		};
		o.beginScrub=[](void* c,uint64_t e,const Ticket& t,NativeRcsIrisBacking& b) {
			return self(c).begin(e,t,nullptr,&b);
		};
		o.end=[](void* c,uint64_t e,const Ticket& t,bool ok) { return self(c).end(e,t,ok); };
		o.clockUs=[](void*) -> int64_t { return system_time(); };
		o.delay=[](void*,unsigned us) { snooze(us); };
		if (p.timestamp) o.timestamp=[](void* c,uint64_t g,uint64_t& t) {
			const auto& q=self(c).fPolicy;
			return q.timestamp(q.cookie,g,t);
		};
		if (p.resetStats) o.resetStats=[](void* c,uint64_t g,uint32_t ctx,rcs_file::ResetCounts& r) {
			const auto& q=self(c).fPolicy;
			return q.resetStats(q.cookie,g,ctx,r);
		};
		if (fSession.open(o,fDesktop)) return true;
		// open() validates the live file a second time before publishing
		// its provider. No queue or device resources have been acquired.
		fOwner=nullptr;
		fPolicy={};
		fGate={};
		return false;
	}
	// Retain fPrevious and the desktop queue (including its physical tag
	// counter). Only the software file and its authorization are replaced.
	bool disconnect(uint64_t epoch,uint32_t serial) {
		if (!fOwner || retained() || fBorrowed || fScrub || fTicket.cookie
			|| fPolicy.serial!=serial || fPolicy.epoch!=epoch
			|| !fSession.disconnect(epoch,serial)) return false;
		fOwner=nullptr;
		fPolicy={};
		fGate={};
		return true;
	}
	const RcsFileProvider* provider() const { return fSession.provider(); }
	rcs_file::Event service() { return fSession.service(); }
	bool retained() const { return fLost || fHeld || fSession.retained() || fPlatform.retained(); }
private:
	static NativeRcsIrisPeer& self(void* p){ return *static_cast<NativeRcsIrisPeer*>(p); }
	bool live(uint64_t e,uint32_t serial) const {
		return !fLost && e==fPolicy.epoch && serial==fPolicy.serial
			&& fPolicy.live(fPolicy.cookie,e,serial) && fOwner->active(e)
			&& (!fHeld || fOwner->peerHeld(e,1));
	}
	bool lost(){ fLost=true; return false; }
	bool decline(uint64_t e) {
		if (!live(e,fPolicy.serial) || fPlatform.retained()
			|| (fBorrowed && !fOwner->returnIris(e,&fDesktop))
			|| !fOwner->resumePeer(e,1)) return lost();
		fBorrowed=fHeld=false;
		return false;
	}
	bool begin(uint64_t e,const Ticket& t,RcsIrisLease* out,NativeRcsIrisBacking* scrub) {
		Topology46d4 topo{};
		if (fHeld || !t.cookie || !live(e,t.generation) || fOwner->paused()
			|| !fOwner->topology(topo) || topo.epoch!=e || topo.geometryDss!=fPolicy.census.dss
			|| (scrub && (!fPrevious.valid(e) || !fDesktop.retiredIris(e,t)))) return false;
		auto* page=fOwner->pausePeer(e,1);
		if (!page) return fOwner->paused() ? lost():false;
		fHeld=true;
		if (!live(e,fPolicy.serial)) return lost();
		auto* pool=fOwner->borrowIris(e,&fDesktop,
			[](void* c,uint64_t g,const Ticket& k) {
				return static_cast<NativeRcsDesktop*>(c)->retiredIris(g,k);
			});
		if (!pool) return decline(e);
		fBorrowed=true;
		if (scrub) {
			if (scrub!=pool) return decline(e);
		} else {
			RenderPower a{},b{};
			GgttSpan screen{};
			unsigned pat=4;
			RcsContextProfile profile{};
			auto* backing=fOwner->render(e,screen,fDenied,pat);
			const auto& census=fPolicy.census;
			const auto graphics=page[0x29c/4],mi=page[0x9c/4];
			const bool wa=backing && pat==3 && graphics!=UINT32_MAX && (graphics&8)
				&& mi!=UINT32_MAX && (mi&0x300u)==0x300u
				&& page[0x234/4]==(fPrevious.epoch ? fPrevious.status:1u);
			const bool aux=wa && fOwner->renderPower(e,a) && fOwner->renderPower(e,b);
			if (!aux || a.eu!=census.eu || a.slices!=census.slices
				|| !nativeRcsProfile(topo,{a.eu,a.slices,a.dss},{b.eu,b.slices,b.dss},
					wa,aux,profile)) return decline(e);
			if (!fPlatform.open(NativePeerSession::retainedRender(*fOwner,page),
				topo,fPrevious.epoch ? &fPrevious:nullptr)) return decline(e);
			*out={backing,fGate,fPlatform.lease(),NativeRcsPlatform::unbound,
				screen,fDenied,4,profile,pool};
		}
		fScrub=scrub!=nullptr;
		fTicket=t;
		return true;
	}
	bool end(uint64_t e,const Ticket& t,bool completed) {
		if (!fHeld || !fBorrowed || !live(e,t.generation) || !t.cookie
			|| t.cookie!=fTicket.cookie || t.sequence!=fTicket.sequence
			|| t.generation!=fTicket.generation || (completed && fScrub)) return lost();
		RcsParkReturn proof{};
		if (!fScrub) {
			if (!fPlatform.finish() || fPlatform.retained()) return lost();
			proof=fPlatform.returned();
			if (completed ? (!proof.valid(e) || (fPrevious.epoch && !proof.newer(fPrevious)))
				: proof.epoch!=0) return lost();
		}
		if (!fOwner->returnIris(e,&fDesktop)
			|| !fOwner->resumePeer(e,1,nullptr,completed ? &proof:nullptr)) return lost();
		if (completed) fPrevious=proof;
		// Platform::open is deliberately single use. Keep the desktop's
		// slot and ticket history while dropping only the returned pin.
		if (!fScrub) {
			fPlatform.~NativeRcsPlatform();
			new(&fPlatform) NativeRcsPlatform();
		}
		fBorrowed=fHeld=fScrub=false;
		fTicket={};
		return true;
	}
	CandidateEngineOwner* fOwner=nullptr;
	RcsIrisPeerPolicy fPolicy{};
	n150_rcs_grant fGate{};
	NativeRcsDesktop fDesktop;
	NativeRcsIrisSession fSession;
	NativeRcsPlatform fPlatform;
	GgttSpan fDenied[4]{};
	RcsParkReturn fPrevious{};
	Ticket fTicket{};
	bool fHeld=false,fBorrowed=false,fScrub=false,fLost=false;
};
}
#endif
#endif
