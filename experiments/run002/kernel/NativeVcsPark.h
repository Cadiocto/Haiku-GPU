// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_PARK_H
#define RENKU_RUN002_NATIVE_VCS_PARK_H
#include "NativeVcsParkLease.h"
#include "NativeVcsPlatform.h"

namespace n150_tiles { class NativeTileDesktop; }

namespace n150_media {

// The caller owns an active platform pin. Exclusive STOP and matching
// queue receipts are prerequisites, not instructions to reset any ring.
// This observer performs no MMIO store. If VALID remains set, all GGTT,
// VT-d and HWSP backing stays pinned even after a matching CSB and stamp.
struct VcsEvict {
	using C=VcsContext;
	static bool stopped(const volatile uint32_t* r,uint32_t hws,uint32_t cursor,
		uint32_t start,const VcsEviction& proof,bool allowValid)
	{
		const auto mi=r[0x9c/4],gfx=r[0x29c/4],status=r[0x234/4];
		constexpr uint32_t busy=(1u<<30)|(1u<<7)|(15u<<1)|(15u<<17);
		if (mi==UINT32_MAX || (mi&0x300u)!=0x300u || gfx==UINT32_MAX || !(gfx&8)
			|| (status&busy) || r[0xb0/4] || r[0xb8/4] || (r[0xd0/4]&5)
			|| r[0x80/4]!=hws || (r[0x3a0/4]&0xffff)!=cursor) return false;
		for (unsigned i=0;i<16;++i) if (r[0x510/4+i]) return false;
		if (proof.loaded) {
			if (!proof.id || proof.id>VcsTag::limit || (proof.series && !proof.sequential()) || !proof.serial || !start
				|| (proof.cursor!=2 && proof.cursor!=0x2002)
				|| proof.error==C::poison || proof.conceal==C::poison
				|| status!=proof.status || !(status&1)
				|| ((status&(3u<<14)) && ((status&(3u<<12)) || !(status&(1u<<15)))))
				return false;
		} else if (proof.series || proof.serial || proof.id || proof.cursor || proof.status || proof.error
			|| proof.conceal || start || (status&(3u<<14))) return false;
		const auto tail=proof.loaded ? C::tail:0;
		return r[0x30/4]==tail && r[0x34/4]==tail && r[0x38/4]==start
			&& r[0x3c/4]<=unsigned(allowValid && proof.loaded)
			&& r[0x9c/4]==mi && r[0x29c/4]==gfx && r[0x234/4]==status;
	}
	static bool receipt(const VcsGlobals& g,const VcsEviction& proof)
	{
		const volatile uint64_t* page=g.status();
		const auto* s=reinterpret_cast<const volatile uint32_t*>(page);
		const auto id=proof.id;
		if (proof.series && (!proof.loaded || !proof.sequential())) return false;
		if (s[0xbc/4]!=(proof.loaded ? 2u:0u) || s[0xc8/4]) return false;
		__atomic_thread_fence(__ATOMIC_SEQ_CST);
		for (unsigned i=0;i<12;++i) {
			uint64_t word=UINT64_MAX;
			if (proof.loaded && i==1)
				word=(UINT64_C(0x7ff)<<47)|(uint64_t(id)<<15)|9;
			if (proof.loaded && i==2)
				word=(uint64_t(id)<<47)|(UINT64_C(0x7ff)<<15)|8;
			if (page[0x40/8+i]!=word) return false;
		}
		const volatile uint32_t* ring=g.ring();
		if (proof.loaded && (ring[4]!=proof.stamp() || ring[35]!=proof.stamp())) return false;
		const auto breadcrumb=proof.loaded ? proof.stamp():C::poison;
		if (s[C::pre/4]!=breadcrumb || s[C::done/4]!=breadcrumb
			|| s[C::errors/4]!=(proof.loaded ? proof.error:C::poison)
			|| s[C::conceal/4]!=(proof.loaded ? proof.conceal:C::poison)) return false;
		__atomic_thread_fence(__ATOMIC_SEQ_CST);
		return s[0xbc/4]==(proof.loaded ? 2u:0u);
	}
	static bool observe(const VcsParkLease& l,const VcsGlobals& g,const VcsEviction& p)
	{
		if (!g.valid() || !l.epoch || !l.cookie || !l.held || !l.vd0 || uintptr_t(l.vd0)%4096
			|| !l.clockUs || !l.pauseUs || uintptr_t(l.vd0)-uintptr_t(g.cpu)<g.pages*4096)
			return false;
		const auto start=l.clockUs(l.cookie);
		if (start<=0 || start>INT64_MAX-20000) return false;
		auto last=start;
		const auto within=[&] {
			const auto now=l.clockUs(l.cookie);
			if (now<last || now-start>=20000) return false;
			last=now;
			return true;
		};
		const auto sample=[&](bool wait) {
			return within() && l.held(l.cookie,l.epoch) && within()
				&& stopped(l.vd0,g.hwsp(),p.cursor,p.loaded ? g.base:0,p,wait) && within();
		};
		for (unsigned i=0;i<4000;++i) {
			if (!sample(true)) return false;
			if (!l.vd0[0x3c/4]) {
				// Separate cache synchronizations across independent samples.
				for (unsigned j=0;j<2;++j) {
					if (!sample(false) || !n150_copy::syncPinnedVtdTables(g.cpu,2)
						|| !receipt(g,p) || !sample(false)) return false;
				}
				return true;
			}
			if (i+1<4000) l.pauseUs(l.cookie,5);
		}
		return false;
	}
};

// IDR or a sequence of fully evicted frames. The parent retains the mapping,
// display lease and every backing allocation until stop() succeeds.
class NativeVcsPark {
public:
	NativeVcsPark()=default;
	NativeVcsPark(const NativeVcsPark&)=delete;
	NativeVcsPark& operator=(const NativeVcsPark&)=delete;
	status_t start(NativeVcsBacking& b,const VcsParkLease& l,VcsHcpLease* hcp=nullptr)
	{
		if (l.continuation && hcp) return B_NOT_ALLOWED;
		return startApproved(b,l,hcp);
	}
private:
	// HCP handover is internal to the owner that checked the profile,
	// stepping policy and pre-sealed storage. A receipt grants none of them.
	friend class NativeHevcDesktop;
	friend class n150_tiles::NativeTileDesktop;
	status_t startApproved(NativeVcsBacking& b,const VcsParkLease& l,VcsHcpLease* hcp,bool avp=false)
	{
		if (lease.epoch) return B_BUSY;
		if (avp && (!hcp || !VcsContext::avpModel)) return B_NOT_SUPPORTED;
		if ((l.continuation && hcp && !l.continuation->ready(l.epoch)) || !l.epoch || !l.cookie || !l.domain || !l.vd0 || uintptr_t(l.vd0)%4096 || !l.held
			|| (l.prediction && !b.hasPredictionPool())
			|| (hcp && (!l.prediction || !b.hasHcpPool()))
			|| !l.enter || !l.leave || !l.clockUs || !l.pauseUs || !b.domain(l.domain,l.epoch)
			|| !b.releasable() || !b.held(l.epoch,nullptr) || !l.held(l.cookie,l.epoch))
			return B_NOT_ALLOWED;
		lease=l;
		backing=&b;
		const auto rc=binding.start(b,{this,l.domain,l.epoch,l.vd0,held,enter,leave,
			evict,clockUs,pauseUs,l.prediction,l.continuation},hcp);
		if (rc==B_OK && l.continuation) {
			auto& c=*l.continuation;
			retired=c.eviction;
			retiredBase=c.proof.start;
			lastTurn=c.proof.serial;
			c.backing=&b;
			c.hcp=hcp!=nullptr;
			c.avp=avp;
			c.state=VcsContinuation::Active;
		}
		active=rc==B_OK;
		return rc;
	}
public:
	bool initialStop()
	{
		return active && !closed && !suspended && !pinned && !lost && lease.prediction
			&& ((!retired.loaded && !lastTurn) || (lease.continuation && retired.loaded
				&& lastTurn && lastTurn==retired.serial)) && stopped();
	}
	// A detached codec may validate the last VCS-owned STOP in place.
	// Does not publish a return certificate or permit peer handover.
	bool stoppedVideo(uint64_t serial)
	{
		return active && !closed && !suspended && !pinned && !lost && lease.prediction
			&& retired.loaded && serial && retired.serial==serial && stopped();
	}
	bool receipt(VcsParkReturn& out) const
	{
		out={};
		if (!closed || !retired.loaded || lost || pinned
			|| (lease.continuation && retired.serial<=lastTurn)) return false;
		const auto proof=witness();
		if (!proof.valid(lease.epoch)) return false;
		out=proof;
		return true;
	}
#ifdef N150_DESKTOP_SESSION
	// Hide the reusable kernel AVC generation, prove retirement under
	// STOP and forget the borrowed UC address before BCS is resumed.
	// The display owner still owes resumePeer with this exact witness.
	status_t suspend(VcsParkReturn& out)
	{
		out={};
		const auto proof=witness();
		if (lease.continuation || !active || closed || pinned || lost || suspended || !lease.prediction
			|| !retired.loaded || !proof.valid(lease.epoch) || !proof.serial
			|| proof.serial<=lastTurn || !backing->releasable()) return B_NOT_ALLOWED;
		if (!stopped() || !binding.suspend(proof)) { lost=true; return B_BUSY; }
		suspended=true;
		lastTurn=proof.serial;
		lease.vd0=nullptr;
		out=proof;
		return B_OK;
	}
	// The same service first reacquires the platform after an intervening
	// BCS turn. CPU mappings may differ. The exact epoch, callbacks,
	// disabled VD0 image, serial and CSB tag must all survive.
	status_t resume(NativeVcsBacking& b,const VcsParkLease& l,const VcsParkReturn& proof)
	{
		if (!active || !suspended || closed || lost || pinned || !l.prediction
			|| !proof.valid(l.epoch) || proof.serial!=lastTurn || !proof.same(witness())
			|| &b!=backing || !b.releasable() || lease.epoch!=l.epoch
			|| lease.cookie!=l.cookie || lease.domain!=l.domain || lease.held!=l.held
			|| lease.enter!=l.enter || lease.leave!=l.leave || lease.clockUs!=l.clockUs
			|| lease.pauseUs!=l.pauseUs || !l.vd0 || uintptr_t(l.vd0)%4096
			|| !b.domain(l.domain,l.epoch) || !b.held(l.epoch,nullptr)
			|| !l.held(l.cookie,l.epoch)) return B_NOT_ALLOWED;
		lease.vd0=l.vd0;
		suspended=false;
		if (!stopped() || !binding.resume(proof,l.vd0)) { lost=true; return B_BUSY; }
		return B_OK;
	}
#endif
	status_t stop()
	{
		if (!lease.epoch || closed) return B_OK;
		if (!active) return pinned || lost ? B_BUSY:B_OK;
		// First serialize against all callers by detaching the provider.
		const auto rc=binding.stop();
		if (rc!=B_OK) return rc;
		if (lost || pinned || !backing->releasable()) return B_BUSY;
		if (suspended) {
			// The platform already owns the page again. Never sample it.
			if (lease.vd0 || !lastTurn || lastTurn!=retired.serial) return B_BUSY;
			closed=true;
			return B_OK;
		}
		if (!held(this,lease.epoch) || !backing->held(lease.epoch,nullptr)) {
			lost=true;
			return B_BUSY;
		}
		if (!enter(this,lease.epoch)) return B_BUSY;
		const auto checked=[&] {
			return held(this,lease.epoch)
				&& VcsEvict::stopped(lease.vd0,0,0,retiredBase,retired,false);
		};
		const bool stable=checked() && checked();
		const bool left=leave(this,lease.epoch);
		if (!stable || !left) { lost=true; return B_BUSY; }
		// If there was no new fully evicted picture, leave this chain
		// consumed. In particular never republish an inherited receipt.
		if (lease.continuation && retired.loaded && retired.serial>lastTurn)
			binding.checkpoint(witness(),retired);
		closed=true;
		return B_OK;
	}
private:
	VcsParkReturn witness() const
	{
		return {lease.epoch,retiredBase,VcsContext::tail,retired.status,retired.serial,retired.id,retired.series};
	}
	bool stopped()
	{
		if (!lease.vd0 || !enter(this,lease.epoch)) return false;
		const auto sample=[&] {
			return backing->held(lease.epoch,nullptr) && held(this,lease.epoch)
				&& VcsEvict::stopped(lease.vd0,0,0,retiredBase,retired,false);
		};
		const bool ok=sample() && sample();
		return leave(this,lease.epoch) && ok;
	}
	static NativeVcsPark& self(void* p) { return *static_cast<NativeVcsPark*>(p); }
	static bool held(void* p,uint64_t e)
	{
		auto& d=self(p);
		return !d.closed && !d.lost && !d.suspended && e && e==d.lease.epoch && d.lease.held(d.lease.cookie,e);
	}
	static bool enter(void* p,uint64_t e)
	{
		auto& d=self(p);
		if (d.pinned || !held(p,e) || !d.lease.enter(d.lease.cookie,e)) return false;
		d.pinned=true;
		return true;
	}
	static bool leave(void* p,uint64_t e)
	{
		auto& d=self(p);
		if (!d.pinned || !e || e!=d.lease.epoch) { d.lost=true; return false; }
		d.pinned=false;
		if (!d.lease.leave(d.lease.cookie,e)) d.lost=true;
		return held(p,e);
	}
	static bool evict(void* p,uint64_t e,const VcsGlobals& g,const VcsEviction& proof)
	{
		auto& d=self(p);
		const auto command=[&] { return !proof.loaded || d.backing->stamped(e,proof.serial); };
		const bool repeat=d.retired.loaded;
		const auto observe=[&] {
			if (!repeat) return VcsEvict::observe(d.lease,g,proof);
			if (!d.lease.prediction || g.base!=d.retiredBase || !g.valid()) return false;
			if (proof.loaded) {
				const bool next=d.lease.continuation
					? proof.sequential() && d.retired.sequential()
						&& proof.serial==d.retired.serial+1
					: !proof.series && !d.retired.series && proof.serial>d.retired.serial
						&& proof.id==d.retired.id+1;
				return next && VcsEvict::observe(d.lease,g,proof);
			}
			// A withdrawal before LOAD must preserve the previous disabled
			// ring, but the new HWSP must still contain the initial poison.
			if (proof.series || proof.id || proof.serial || proof.cursor || proof.status || proof.error
				|| proof.conceal) return false;
			for (unsigned i=0;i<2;++i)
				if (!VcsEvict::stopped(d.lease.vd0,g.hwsp(),0,d.retiredBase,d.retired,false)
					|| !n150_copy::syncPinnedVtdTables(g.cpu,2) || !VcsEvict::receipt(g,proof)
					|| !VcsEvict::stopped(d.lease.vd0,g.hwsp(),0,d.retiredBase,d.retired,false))
					return false;
			return true;
		};
		if (!d.pinned || !held(p,e) || !command() || !observe() || !command() || !held(p,e)) {
			d.lost=true;
			return false;
		}
		if (proof.loaded) {
			d.retired=proof;
			d.retiredBase=g.base;
		}
		return true;
	}
	static int64_t clockUs(void* p)
	{
		auto& l=self(p).lease;
		return l.clockUs(l.cookie);
	}
	static void pauseUs(void* p,unsigned us)
	{
		auto& l=self(p).lease;
		l.pauseUs(l.cookie,us);
	}
	VcsParkLease lease{};
	NativeVcsBacking* backing=nullptr;
	NativeVcsBinding binding;
	VcsEviction retired{};
	uint32_t retiredBase=0;
	uint64_t lastTurn=0;
	bool active=false,closed=false,pinned=false,lost=false,suspended=false;
};
}
#endif
