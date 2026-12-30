// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_PLATFORM_H
#define RENKU_RUN002_NATIVE_VCS_PLATFORM_H
#include "NativeVcsQueue.h"
#include "NativeVcsGrant.h"

namespace n150_media {

// Retained owner of one qualified cold VCS0. Uses its existing uncached
// mapping and power/fault interlocks, never remaps BAR0 or changes VT-d.
// held verifies exact PCI/revision, MOCS3, AUX, GuC exclusion, VD0 power,
// peer STOP, scanout, DMA epoch and fault state. enter/leave bracket each
// transaction. evict must prove VCS0 context and ring fetch have ceased
// and return the disabled empty ring under acknowledged STOP. No reset,
// speculative context replacement, HWS adoption or interrupt setup here.
struct VcsColdOwner {
	void* cookie;
	void* domain;
	uint64_t epoch;
	volatile uint32_t* vd0;
	bool (*held)(void*,uint64_t);
	bool (*enter)(void*,uint64_t);
	bool (*leave)(void*,uint64_t);
	bool (*evict)(void*,uint64_t,const VcsGlobals&,const VcsEviction&);
	int64_t (*clockUs)(void*);
	void (*pauseUs)(void*,unsigned);
	bool prediction=false;
	VcsContinuation* continuation=nullptr;
};

class NativeVcsPlatform {
public:
	NativeVcsPlatform()=default;
	NativeVcsPlatform(const NativeVcsPlatform&)=delete;
	NativeVcsPlatform& operator=(const NativeVcsPlatform&)=delete;
	VcsPlatformLease prepare(NativeVcsBacking& b,const VcsColdOwner& o,const n150_vcs_grant& gate)
	{
		if (owner.epoch || !o.cookie || !o.domain || !o.epoch || !o.vd0 || uintptr_t(o.vd0)%4096
			|| !o.held || !o.enter || !o.leave || !o.evict || !o.clockUs || !o.pauseUs
			|| (o.prediction && !b.hasPredictionPool())
			|| gate.version!=1 || gate.size!=sizeof(gate) || !gate.claim || !gate.install
			|| !gate.bound || !gate.release || !b.domain(o.domain,o.epoch) || !b.releasable()
			|| !b.held(o.epoch,nullptr) || !o.held(o.cookie,o.epoch)) return {};
		if (auto* c=o.continuation) {
			if (!o.prediction || (c->state!=VcsContinuation::Cold
				&& (!c->ready(o.epoch) || c->backing!=&b || !c->iova || !c->ticket
					|| memcmp(&c->gate,&gate,sizeof(gate))))) return {};
			prior=c->proof;
			completed=prior.serial;
			lastTicket=c->ticket;
			lastIova=c->iova;
		}
		owner=o;
		// Discovery may sample the retained, already powered page. Never
		// enable the engine or claim GGTT space just to probe capabilities.
		if (!pin([&] { return parked(); })) return {};
		grant=gate;
		return {this,o.epoch,o.vd0,0,held,evicted,bind,bound,enter,leave,stop,unbind,
			clockUs,pauseUs,o.domain,claim,o.prediction ? renew:nullptr,false,o.continuation};
	}
	bool checkpoint(const VcsParkReturn& proof,const VcsEviction& retired)
	{
		auto* c=owner.continuation;
		if (!c || c->state!=VcsContinuation::Active || lost || spent || pending || pendingRoot
			|| installed || hws || started || image.cpu || ticket.serial || !lastIova || !lastTicket
			|| !proof.same(prior) || !proof.valid(owner.epoch) || !retired.loaded
			|| !proof.sequential() || completed!=proof.serial || c->visibleSerial!=completed
			|| (c->proof.epoch && !proof.newer(c->proof))) return false;
		// A forced drain can return a stopped VD0 to BCS. Only the exact
		// status sampled for the acknowledged codec can seed a later file.
		const auto& seen=c->observed;
		if (!seen.loaded || !c->clean(retired) || retired.serial!=seen.serial
			|| retired.series!=seen.series || retired.id!=seen.id || retired.cursor!=seen.cursor || retired.status!=seen.status
			|| retired.error!=seen.error || retired.conceal!=seen.conceal) return false;
		c->proof=proof;
		c->eviction=retired;
		c->iova=lastIova;
		c->ticket=lastTicket;
		c->gate=grant;
		c->state=VcsContinuation::Stopped;
		return true;
	}
	bool remap(const VcsParkReturn& proof,volatile uint32_t* page)
	{
		if (!owner.prediction || !proof.valid(owner.epoch) || !proof.same(prior)
			|| !completed || completed!=proof.serial || pending || pendingRoot
			|| !lastTicket || !lastIova || ticket.serial || image.cpu || installed
			|| hws || started || lost || spent || bool(page)==bool(owner.vd0)
			|| uintptr_t(page)%4096) return false;
		if (page) owner.vd0=page;
		if (!pin([&] { return parked() && parked(); })) return false;
		owner.vd0=page;
		return true;
	}
private:
	static NativeVcsPlatform& get(void* p) { return *static_cast<NativeVcsPlatform*>(p); }
	bool live(uint64_t e) const
	{
		return e && e==owner.epoch && !lost && owner.held(owner.cookie,e);
	}
	static bool held(void* p,uint64_t e) { return !get(p).spent && get(p).live(e); }
	static int64_t clockUs(void* p)
	{
		auto& o=get(p).owner;
		return o.clockUs(o.cookie);
	}
	static void pauseUs(void* p,unsigned us)
	{
		auto& o=get(p).owner;
		o.pauseUs(o.cookie,us);
	}
	static bool enter(void* p,uint64_t e)
	{
		auto& d=get(p);
		return d.live(e) && d.owner.enter(d.owner.cookie,e);
	}
	static bool leave(void* p,uint64_t e)
	{
		auto& d=get(p);
		if (!d.owner.leave(d.owner.cookie,e)) d.lost=true;
		return d.live(e);
	}
	template<class Func> bool pin(Func fn)
	{
		if (!enter(this,owner.epoch)) return false;
		const bool ok=live(owner.epoch) && fn();
		return leave(this,owner.epoch) && ok;
	}
	bool idle(bool stopped) const
	{
		auto* r=owner.vd0;
		const auto mi=r[0x9c/4], mode=r[0x29c/4];
		constexpr uint32_t busy=(1u<<30)|(1u<<7)|(15u<<1)|(15u<<17);
		return mi!=UINT32_MAX && (mi&0x300u)==(stopped ? 0x300u:0x200u)
			&& mode!=UINT32_MAX && (mode&8) && !(r[0x234/4]&busy)
			&& !r[0xb0/4] && !r[0xb8/4] && !(r[0xd0/4]&5);
	}
	bool disabled() const
	{
		auto* r=owner.vd0;
		for (unsigned i=0;i<16;++i) if (r[0x510/4+i]) return false;
		if (prior.epoch) return prior.valid(owner.epoch) && r[0x234/4]==prior.status
			&& r[0x30/4]==prior.tail && r[0x34/4]==prior.tail
			&& r[0x38/4]==prior.start && !r[0x3c/4];
		return !r[0x30/4] && !r[0x34/4] && !r[0x38/4] && !r[0x3c/4];
	}
	bool parked() const
	{
		const auto* r=owner.vd0;
		const auto status=r[0x234/4];
		return (prior.epoch || !(status&(3u<<14))) && idle(true) && disabled() && !r[0x80/4]
			&& !(r[0x3a0/4]&0xffff) && idle(true) && r[0x234/4]==status;
	}
	static bool evicted(void* p,uint64_t e)
	{
		auto& d=get(p);
		return d.live(e) && !d.installed && !d.hws && !d.started;
	}
	static bool renew(void* p,uint64_t e,uint64_t root,uint64_t serial,VcsParkReturn& out)
	{
		auto& d=get(p);
		if (!d.owner.prediction || !held(p,e) || !evicted(p,e) || d.ticket.serial
			|| !root || !serial || d.pending || serial<=d.completed
			|| !d.pin([&] { return d.parked() && d.parked(); })) return false;
		d.pending=serial;
		d.pendingRoot=root;
		out=d.prior;
		return true;
	}
	static uint32_t claim(void* p,uint64_t e)
	{
		auto& d=get(p);
		if (!evicted(p,e) || d.spent || d.ticket.serial
			|| (d.owner.prediction && (!d.pending || !d.pendingRoot))) return 0;
		const int64_t now=clockUs(p);
		if (now<=0 || now>INT64_MAX-90000 || !d.live(e)
			|| !d.grant.claim(e,uint64_t(now)+90000,&d.ticket)) return 0;
		if (d.ticket.serial<=d.lastTicket || d.ticket.epoch!=e || !d.ticket.base || d.ticket.reserved
			|| d.ticket.base%4096 || !d.live(e)) {
			d.lost=true;
			return 0;
		}
		d.lastTicket=d.ticket.serial;
		return d.ticket.base;
	}
	bool matches(const VcsGlobals& g) const
	{
		return ticket.serial && g.base==ticket.base && g.iova==image.iova && g.cpu==image.cpu;
	}
	static bool bound(void* p,uint64_t e,const VcsGlobals& g)
	{
		auto& d=get(p);
		return d.live(e) && d.installed && d.hws && d.matches(g)
			&& d.grant.bound(&d.ticket,g.iova);
	}
	// The cold owner holds peer engines, power and the single UC mapping.
	// Poll the STOP_RING masked write under a bounded monotonic clock.
	bool transition(bool stop)
	{
		const auto start=clockUs(this);
		if (start<=0 || start>INT64_MAX-20000 || !bound(this,owner.epoch,image)
			|| !idle(!stop) || owner.vd0[0x80/4]!=image.hwsp() || (!stop && !disabled()))
			return false;
		auto* mi=owner.vd0+0x9c/4;
		*mi=0x01000000u|(stop ? 0x100u:0);
		if (*mi==UINT32_MAX) return false;
		auto last=start;
		for (unsigned i=0;i<4000;++i) {
			const auto now=clockUs(this);
			if (now<last || now-start>=20000 || !live(owner.epoch)) return false;
			last=now;
			if (idle(stop)) return bound(this,owner.epoch,image) && idle(stop);
			if (i+1<4000) pauseUs(this,5);
		}
		return false;
	}
	static bool bind(void* p,uint64_t e,const VcsGlobals& g)
	{
		auto& d=get(p);
		if (!evicted(p,e) || !g.valid() || !d.ticket.serial || g.base!=d.ticket.base) return false;
		if (d.owner.prediction) {
			const auto* lrca=g.cpu+3*1024;
			if (!d.pending || (uint64_t(lrca[0x31])<<32|lrca[0x33])!=d.pendingRoot
				|| (d.prior.epoch && (d.prior.start!=g.base || d.lastIova!=g.iova))) return false;
		}
		d.image=g;
		return d.pin([&] {
			if (!d.parked() || !d.grant.install(&d.ticket,g.iova)) return false;
			d.installed=true;
			if (!d.grant.bound(&d.ticket,g.iova) || !d.live(e) || !d.parked()) return false;
			d.hws=true;
			auto* h=d.owner.vd0+0x80/4;
			*h=g.hwsp();
			if (*h!=g.hwsp() || !d.idle(true) || !d.disabled()) return false;
			d.started=true;
			if (d.transition(false)) return true;
			d.lost=true;
			return false;
		});
	}
	static bool stop(void* p,uint64_t e)
	{
		auto& d=get(p);
		if (!d.started || !d.live(e) || !d.pin([&] { return d.transition(true); })) return false;
		d.started=false;
		return true;
	}
	// A completed, disabled logical ring may leave its original pointers
	// behind. Do not rewrite HEAD/TAIL/START to invent a cold receipt.
	bool returned(const VcsGlobals& g,const VcsEviction& proof) const
	{
		if (!proof.loaded) return disabled();
		auto* r=owner.vd0;
		for (unsigned i=0;i<16;++i) if (r[0x510/4+i]) return false;
		return r[0x38/4]==g.base && r[0x30/4]==VcsContext::tail
			&& r[0x34/4]==VcsContext::tail && !r[0x3c/4] && r[0x234/4]==proof.status;
	}
	static bool unbind(void* p,uint64_t e,const VcsGlobals& g,const VcsEviction& proof)
	{
		auto& d=get(p);
		if (!d.live(e) || !d.ticket.serial || g.base!=d.ticket.base
			|| (d.installed && !d.matches(g))) return false;
		if (d.owner.prediction && proof.loaded
			&& (!d.pending || proof.serial!=d.pending || proof.serial<=d.completed)) return false;
		if (d.started && !stop(p,e)) return false;
		if (d.hws && !d.pin([&] {
			auto* r=d.owner.vd0;
			if (!bound(p,e,g) || !d.idle(true) || r[0x80/4]!=g.hwsp()) return false;
			for (unsigned i=0;i<16;++i) if (r[0x510/4+i]) return false;
			if (!d.owner.evict(d.owner.cookie,e,g,proof) || !bound(p,e,g) || !d.idle(true)
				|| !d.returned(g,proof) || r[0x80/4]!=g.hwsp()) return false;
			const auto cursor=r[0x3a0/4]&0xffff;
			if (cursor!=proof.cursor || (cursor && cursor!=2 && cursor!=0x2002)) return false;
			r[0x80/4]=0;
			if (r[0x80/4] || !bound(p,e,g) || !d.idle(true) || !d.returned(g,proof)) return false;
			if (cursor) {
				if ((r[0x3a0/4]&0xffff)!=cursor) return false;
				r[0x3a0/4]=0xffff0000;
			}
			return d.idle(true) && d.returned(g,proof) && !r[0x80/4] && !(r[0x3a0/4]&0xffff);
		})) return false;
		d.hws=false;
		if (!d.live(e) || !d.grant.release(&d.ticket)) return false;
		if (d.owner.prediction && proof.loaded) {
			d.prior={e,g.base,VcsContext::tail,proof.status,proof.serial,proof.id,proof.series};
			d.completed=proof.serial;
			d.lastIova=g.iova;
			d.pending=d.pendingRoot=0;
		} else d.spent=proof.loaded || d.owner.prediction;
		d.installed=false;
		d.ticket={};
		d.image={};
		return d.live(e);
	}
	VcsColdOwner owner{};
	n150_vcs_grant grant{};
	n150_vcs_ticket ticket{};
	VcsGlobals image{};
	VcsParkReturn prior{};
	uint64_t pending=0,pendingRoot=0,completed=0,lastIova=0,lastTicket=0;
	bool installed=false,hws=false,started=false,lost=false,spent=false;
};

// Resident kernel-only binding. The display owner serializes start and
// stop and retains this object and all underlying leases on failed stop.
class NativeVcsBinding {
public:
	status_t start(NativeVcsBacking&,const VcsColdOwner&,VcsHcpLease* = nullptr);
	status_t stop();
	bool checkpoint(const VcsParkReturn& proof,const VcsEviction& retired)
	{
		return fHardware.checkpoint(proof,retired);
	}
#ifdef N150_DESKTOP_SESSION
	bool suspend(const VcsParkReturn& proof)
	{
		return fProvider.suspend(proof) && fHardware.remap(proof,nullptr);
	}
	bool resume(const VcsParkReturn& proof,volatile uint32_t* page)
	{
		return page && fHardware.remap(proof,page) && fProvider.resume(proof,page);
	}
#endif
private:
	NativeVcsPlatform fHardware;
	NativeVcsProvider fProvider;
};
}
#endif
