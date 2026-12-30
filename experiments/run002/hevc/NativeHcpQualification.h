// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_HCP_QUALIFICATION_H
#define RENKU_RUN002_NATIVE_HCP_QUALIFICATION_H
#include "NativeHevcProbe.h"
#ifdef N150_DESKTOP_TILE_FILE
#include "../media/NativeVp9Probe.h"
#endif
#include <new>
#ifdef __HAIKU__
#include <util/kernel_cpp.h>
#endif
namespace n150_media {

// Retain this with the desktop owner. Only a fresh pair of independent
// profile tests can make an additional family eligible for publication.
// The service authenticates the manual display file under its lock. An
// uncertain STOP or failed peer return keeps the test and its pins alive.
template<class Probe,uint32_t Low,uint32_t High,uint64_t Base>
class HcpPair {
public:
	HcpPair()=default;
	HcpPair(const HcpPair&)=delete;
	HcpPair& operator=(const HcpPair&)=delete;
	using Clock=int64_t (*)(void*);
	using Pause=void (*)(void*,unsigned);
	bool pending() const { return state==Pending; }
	void invalidate() { if (state==Pending || state==Pair) state=Failed; }
	bool blocked() const { return state!=Cold && state!=Published; }
	bool uncertain() const { return retained!=nullptr; }
	// A refused pause and a failed identity check both map to
	// B_NOT_SUPPORTED. Only the latter can still be Cold. Recheck
	// the same board and VD0 before reporting this diagnostic.
	template<class Owner>
	bool coldRefusal(Owner& owner,uint64_t epoch,status_t rc,uint32_t requested,uint64_t serial) const
	{
		return rc==B_NOT_SUPPORTED && state==Cold && !retained && requested==Low && serial==Base
			&& NativeHcpPolicy::eligible(owner,epoch,requested,false);
	}
	uint32_t current() const { return profile; }
	uint64_t last() const { return final.serial; }

	template<class Owner>
	status_t run(Owner& owner,VcsContinuation& chain,uint64_t publisher,uint64_t epoch,
		uint32_t file,uint64_t completed,uint32_t requested,Clock clock,Pause pause)
	{
		const bool high=state==First;
		const uint64_t base=Base+(high ? 3:0);
		if ((!high && state!=Cold) || !publisher || !epoch || !file || !completed
			|| completed==UINT64_MAX || !clock || !pause || !chain.ready(epoch)
			|| chain.last()!=base || requested!=(high ? High:Low)
			|| (high && (!same(&owner,chain,publisher,epoch,file) || completed<=before)))
			return B_NOT_ALLOWED;
		if (!NativeHcpPolicy::eligible(owner,epoch,requested,false)) return B_NOT_SUPPORTED;
		const NativeHevcDesktop::Policy guard{this,[](void* p,uint64_t e,uint32_t m,bool wa){
			auto& self=*static_cast<HcpPair*>(p);
			return self.state==Testing && self.profile==m && self.generation==e
				&& NativeHcpPolicy::retained(*static_cast<Owner*>(self.parent),e,m,wa);
		},false};
		auto* job=new(std::nothrow) Probe(epoch,file,requested,guard);
		if (!job) return B_NO_MEMORY;
		state=Testing;
		parent=&owner;
		continuation=&chain;
		source=publisher;
		generation=epoch;
		client=file;
		before=completed;
		profile=requested;
		retained=job;
		auto* page=owner.pausePeer(epoch,2);
		if (!page) {
			state=Failed;
			if (owner.paused()) return B_BUSY;
			delete retained;
			retained=nullptr;
			return B_NOT_SUPPORTED;
		}
		auto* backing=owner.video(epoch);
		const VcsParkLease lease{&owner,owner.peerDomain(),epoch,page,
			[](void* p,uint64_t e){ return static_cast<Owner*>(p)->peerHeld(e,2); },
			[](void* p,uint64_t e){ return static_cast<Owner*>(p)->pinPeer(e,2); },
			[](void* p,uint64_t e){ return static_cast<Owner*>(p)->unpinPeer(e,2); },
			clock,pause,true,&chain};
		status_t rc=backing && NativeHcpPolicy::retained(owner,epoch,requested,false)
			? job->start(*backing,lease):B_NOT_ALLOWED;
		for (unsigned i=0;i<3 && rc==B_OK;++i) rc=job->step();
		VcsParkReturn proof{};
		const auto stop=job->close(proof);
		const bool loaded=stop==B_OK && proof.valid(epoch);
		const bool returned=stop==B_OK && (loaded || rc!=B_OK)
			&& owner.resumePeer(epoch,2,loaded ? &proof:nullptr);
		const bool accepted=returned && loaded && !owner.paused() && rc==B_OK
			&& proof.serial==base+3 && proof.id==proof.serial
			&& (!high || proof.newer(final)) && job->acknowledge(proof)
			&& chain.ready(epoch) && chain.last()==proof.serial;
#ifdef __HAIKU__
		dprintf("N150_HCP_PROBE gen=%llu client=%lu profile=%lu first=%llu last=%llu id=%lu "
			"verified=%lu y_errors=%lu uv_errors=%lu rc=%ld stop=%ld returned=%u completed_before=%llu\n",
			(unsigned long long)epoch,(unsigned long)file,(unsigned long)profile,
			(unsigned long long)(base+1),(unsigned long long)proof.serial,(unsigned long)proof.id,
			(unsigned long)job->frames(),(unsigned long)job->yErrors(),(unsigned long)job->uvErrors(),
			long(rc),long(stop),unsigned(returned),(unsigned long long)before);
#endif
		state=Failed;
		if (!returned || owner.paused()) return B_BUSY;
		delete retained;
		retained=nullptr;
		if (!accepted) return B_BAD_DATA;
		final=proof;
		state=Pending;
		return B_OK;
	}
	template<class Owner>
	bool resume(Owner& owner,VcsContinuation& chain,uint64_t publisher,uint64_t epoch,
		uint32_t file,uint64_t completed)
	{
		if (!pending()) return false;
		state=Failed;
		if (!same(&owner,chain,publisher,epoch,file) || before+1!=completed
			|| !final.valid(epoch) || !chain.ready(epoch) || chain.last()!=final.serial
			|| !NativeHcpPolicy::eligible(owner,epoch,profile,false)) return false;
		if (profile==Low && !proved && final.serial==Base+3) state=First;
		else if (profile==High && proved==Low && final.serial==Base+6)
			state=Pair;
		else return false;
		proved|=profile;
		return true;
	}
private:
	friend class NativeMediaIssuer;
	bool same(void* owner,VcsContinuation& chain,uint64_t publisher,uint64_t epoch,uint32_t file) const
	{
		return source==publisher && generation==epoch && client==file && parent==owner
			&& continuation==&chain;
	}
	enum { Cold, Testing, Pending, First, Pair, Published, Failed } state=Cold;
	Probe* retained=nullptr;
	void* parent=nullptr;
	VcsContinuation* continuation=nullptr;
	uint64_t source=0,generation=0,before=0;
	uint32_t client=0,profile=0,proved=0;
	VcsParkReturn final{};
};
using NativeHcpQualification=HcpPair<NativeHevcProbe,RENKU_HEVC_MAIN,RENKU_HEVC_MAIN10,19>;
#ifdef N150_DESKTOP_TILE_FILE
using NativeVp9Qualification=HcpPair<NativeVp9Probe,RENKU_VP9_0,RENKU_VP9_2,41>;
#endif
}
#endif
