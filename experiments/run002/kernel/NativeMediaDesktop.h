// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_MEDIA_DESKTOP_H
#define RENKU_RUN002_NATIVE_MEDIA_DESKTOP_H
#include "RenderMediaFile.h"
#include "hevc/NativeHevcDesktop.h"
#include <new>
#ifdef __HAIKU__
#include <util/kernel_cpp.h>
#endif
#include <stdlib.h>

namespace n150_media {

// Kernel implementation of the private file provider. It lives with
// gN150VideoEngine in the service module, never in the render driver.
// Entering this adapter does not grant VD0 ownership. The display owner
// must qualify one specific delegated client before any claim.
class NativeMediaDesktop {
public:
	struct Claim {
		void* ticket;
		NativeVcsBacking* backing;
		VcsParkLease lease;
		NativeHevcDesktop::Policy hcp;
	};
	struct Policy {
		void* cookie;
		// Side-effect-free proof for exactly (serial, epoch), also while
		// claimed. No speculative profiles or post-detach epoch reuse.
		bool (*describe)(void*,uint32_t,uint64_t,MediaOffer&);
		// Atomically recheck that proof, pin the display epoch, pause
		// peers and reserve the sole video turn. lease.held and final
		// publication must enforce the same file authorization. Keep
		// recovery pins even if further submissions become forbidden.
		// Fill ticket on every path requiring a later give().
		status_t (*claim)(void*,const MediaOffer&,uint32_t,Claim&);
		// Re-enter the owning service lock for attach, HCP operations
		// and detach. Never hold a mutex across calls to userland.
		// Recovery must remain possible after client authorization loss.
		bool (*enter)(void*,bool recovery);
		void (*leave)(void*);
		// Never accept a serial from userspace for HCP.
		uint64_t (*next)(void*);
		// Reconcile the STOP receipt with the retained display lease.
		// A null receipt is legal only before LOAD. Refusal retains the
		// claim and must be retryable without repeating STOP or put_module.
		status_t (*give)(void*,const VcsParkReturn*);
	};
	static constexpr MediaFileProvider provider(Policy& p)
	{
		return {&p,describe,begin,submitHcp,waitHcp,readHcp,end};
	}
private:
	struct Guard {
		NativeMediaDesktop& f;
		const bool locked;
		Guard(NativeMediaDesktop& file,bool recovery=false):f(file),
			locked(f.claim.ticket && f.policy.enter(f.claim.ticket,recovery)) {}
		~Guard() { if (locked) f.policy.leave(f.claim.ticket); }
	};
	static bool describe(void* cookie,uint32_t serial,uint64_t epoch,MediaOffer& out)
	{
		const auto& p=*static_cast<Policy*>(cookie);
		return p.cookie && p.describe && p.claim && p.enter && p.leave && p.give && serial && epoch
			&& p.describe(p.cookie,serial,epoch,out) && (!out.hcp() || p.next);
	}
	static status_t begin(void* cookie,const MediaOffer& offer,const AvcIdrQueue::Binding& b,
		uint32_t profile,MediaChannel& channel)
	{
		MediaOffer now{};
		if (channel.token || !offer.valid(offer.serial,offer.epoch)
			|| !describe(cookie,offer.serial,offer.epoch,now) || !now.same(offer)
			|| b.owner!=(uint64_t(offer.serial)<<32) || b.context>>32!=offer.serial
			|| !uint32_t(b.context) || b.previous || !profile || (profile&(profile-1))
			|| !(profile&offer.profiles) || !b.width || b.width>offer.width
			|| !b.height || b.height>offer.height || !b.count || b.count>offer.targets
			|| b.lowDelay!=(profile==RENKU_AVC_HIGH_IP)) return B_NOT_ALLOWED;
		auto* f=new(std::nothrow) NativeMediaDesktop(*static_cast<Policy*>(cookie),offer);
		if (!f) return B_NO_MEMORY;
		channel.token=f;
		return f->start(b,profile,channel);
	}
	NativeMediaDesktop(Policy& p,const MediaOffer& o):policy(p),offer(o) {}
	status_t start(const AvcIdrQueue::Binding& b,uint32_t profile,MediaChannel& channel)
	{
		if (offer.hcp()) {
			arena=static_cast<uint8_t*>(malloc(AvcLayout::maxNal));
			if (!arena) return B_NO_MEMORY;
			HevcHcp::Binding x{b.owner,b.context,offer.epoch,0,profile,b.width,b.height,b.count,{}};
			memcpy(x.targets,b.targets,b.count*sizeof(b.targets[0]));
			parser=new(std::nothrow) HevcHcp(x,arena,AvcLayout::maxNal);
			if (!parser) return B_NO_MEMORY;
			if (!parser->valid()) return B_BAD_VALUE;
		}
		const auto rc=policy.claim(policy.cookie,offer,profile,claim);
		if (rc!=B_OK) return rc;
		if (!claim.ticket || !claim.backing || claim.lease.epoch!=offer.epoch
			|| !claim.lease.prediction) return B_NOT_ALLOWED;
		Guard guard(*this);
		if (!guard.locked) return B_NOT_ALLOWED;
		if (parser) {
			hcp=new(std::nothrow) NativeHevcDesktop(*parser,claim.hcp);
			if (!hcp) return B_NO_MEMORY;
			const auto result=hcp->start(*claim.backing,claim.lease);
			if (result==B_OK) channel.parser=parser;
			return result;
		}
		const auto result=avc.start(*claim.backing,claim.lease);
		if (result==B_OK) {
			if (gN150VideoEngine.generation(&gN150RenderService)!=offer.epoch
				|| !gN150VideoEngine.lowDelay(offer.epoch)) return B_NOT_ALLOWED;
			channel.avc=&gN150VideoEngine;
			channel.ticket=claim.ticket;
			channel.enter=policy.enter;
			channel.leave=policy.leave;
		}
		return result;
	}
	static status_t submitHcp(void* token)
	{
		auto& f=*static_cast<NativeMediaDesktop*>(token);
		Guard guard(f);
		return guard.locked ? f.hcp->submit(f.policy.next(f.claim.ticket)):B_NOT_ALLOWED;
	}
	static status_t waitHcp(void* token,const VideoTag& t,uint64_t ns,VideoCompletion& out)
	{
		auto& f=*static_cast<NativeMediaDesktop*>(token);
		Guard guard(f);
		return guard.locked ? f.hcp->wait(t,ns,out):B_NOT_ALLOWED;
	}
	static bool readHcp(void* token,const VideoTag& t,const LinearSurface& l,uint8_t* dst,size_t n)
	{
		auto& f=*static_cast<NativeMediaDesktop*>(token);
		Guard guard(f);
		return guard.locked && f.hcp->read(t,l,dst,n);
	}
	static status_t end(void* token,bool submitted)
	{
		auto* f=static_cast<NativeMediaDesktop*>(token);
		if (f->claim.ticket) {
			VcsParkReturn proof{};
			{
				Guard guard(*f,true);
				if (!guard.locked) return B_BUSY;
				const auto stop=f->hcp ? f->hcp->close():f->avc.stop();
				if (stop!=B_OK) return stop;
				const bool receipt=f->hcp ? f->hcp->receipt(proof):f->avc.receipt(proof);
				if ((submitted && !receipt) || (receipt && !proof.valid(f->offer.epoch))) return B_BUSY;
			}
			const auto rc=f->policy.give(f->claim.ticket,proof.epoch ? &proof:nullptr);
			if (rc!=B_OK) return rc;
		}
		delete f->hcp;
		delete f->parser;
		if (f->arena) memset(f->arena,0,AvcLayout::maxNal);
		free(f->arena);
		delete f;
		return B_OK;
	}
	Policy& policy;
	const MediaOffer offer;
	Claim claim{};
	NativeVcsPark avc;
	uint8_t* arena=nullptr;
	HevcHcp* parser=nullptr;
	NativeHevcDesktop* hcp=nullptr;
};
}
#endif
