// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_DESKTOP_H
#define RENKU_RUN002_NATIVE_RCS_DESKTOP_H
#include "NativeRcsGrant.h"
#include "NativeRcsBacking.h"
#include "NativeRcsWindow.h"
#ifdef N150_DESKTOP_IRIS
#include "NativeRcsIrisQueue.h"
#endif
#include <new>

namespace n150_copy {
// One serialized instance per retained display. The outer platform holds
// power, the display Work pin and engine exclusion from submit through
// close. Never reuse this binding to run an unvalidated user batch.
class NativeRcsDesktop {
public:
	using Result=RcsExeclist::Result;
	using Unbound=bool (*)(void*,uint64_t);
	NativeRcsDesktop()=default;
	NativeRcsDesktop(const NativeRcsDesktop&)=delete;
	NativeRcsDesktop& operator=(const NativeRcsDesktop&)=delete;

	Result submit(NativeRcsBacking& b,const n150_rcs_grant& gate,
		RcsPlatformLease engine,Unbound unbound,GgttSpan screen,
		const GgttSpan* denied,size_t count,const RcsContextProfile& profile,
		unsigned pat,RcsVertexSource source,RcsBoTicket bo,unsigned variant,int64_t until) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || fBacking) return Result::Busy;
#ifdef N150_DESKTOP_IRIS
		if (fIrisMode) return Result::Rejected;
		fFixedMode=true;
#endif
		const auto rc=prepare(b,gate,engine,unbound,screen,denied,count,pat,variant,until);
		if (rc!=Result::Idle) return rc;
		const auto& layout=fWindowTicket.layout;
		const RcsResources resources{fPlan.image,b.fPolicy,pat,profile,layout.ring,
			layout.context,fWindow->callbacks(),syncPinnedCpuPages,b.fBase+512};
		return fQueue.submit(binding(),resources,source,bo,variant,until);
	}

	Result poll(uint32_t (&pixels)[1024]) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired) return Result::Busy;
		#ifdef N150_DESKTOP_IRIS
		if (fIrisMode) return Result::Rejected;
#endif
		if (!fWindow || overlap(pixels,this,sizeof(*this))
			|| overlap(pixels,fBacking,sizeof(*fBacking))
			|| overlap(pixels,fBacking->fBase,NativeRcsBacking::pages*kGpuPage))
			return Result::Rejected;
		return fQueue.poll(pixels);
	}

	// Always call after submit. The same instance must remain resident
	// when false, including a failed store or a missing STOP proof.
	bool close() {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired) return false;
		if (!fBacking) return true;
#ifdef N150_DESKTOP_IRIS
		if (fIrisBound || fIrisQueue.retained() || fIrisSerial) return false;
#endif
		if (!fQueue.close() || fBacking->fBorrowed || !quiet() || !exclusive(true)
			|| !fGate.sync(&fTicket,true) || !quiet() || !fGate.release(&fTicket)) return false;
		if (fWindow) fWindow->~NativeRcsWindow();
		fWindow=nullptr;
		fBacking->fActive=false;
		fBacking=nullptr;
		fTicket={};
		fPlan={};
		fReturning=false;
		return true;
	}
private:
	Result prepare(NativeRcsBacking& b,const n150_rcs_grant& gate,
		RcsPlatformLease engine,Unbound unbound,GgttSpan screen,
		const GgttSpan* denied,size_t count,unsigned pat,unsigned variant,int64_t until) {
		if (gate.version!=1 || gate.size!=sizeof(gate) || !gate.claim || !gate.holds
			|| !gate.release || !gate.load || !gate.store || !gate.sync || !engine.regs
			|| !engine.cookie || !engine.exclusive || !engine.enter || !engine.leave
			|| !engine.clock || !engine.bind || !engine.unbind || !engine.park || !unbound
			|| !ggttSpan(screen) || (!denied && count) || count>64 || !b.fEpoch
			|| !engine.exclusive(engine.cookie,b.fEpoch) || !unbound(engine.cookie,b.fEpoch)
			|| until<=0 || pat>3 || variant>3 || !b.acquire(b.fEpoch)) return Result::Rejected;
		fBacking=&b;
		fGate=gate;
		fEngine=engine;
		fAbsent=unbound;
		if (!fGate.claim(b.fEpoch,uint64_t(until),&fTicket)) {
			b.fActive=false;
			fBacking=nullptr;
			return Result::Busy;
		}
		if (!validTicket() || !exclusive(false) || !quiet() || !b.seed()
			|| !exclusive(false) || !quiet()) return Result::Rejected;
		// Record exactly what the sealed kernel grant calls inactive. A
		// client may not nominate a slot or manufacture a return word.
		for (unsigned i=0;i<18;++i)
			if (!fGate.load(&fTicket,fTicket.slots[i],fInactive+i,false)
				|| (fInactive[i]&3)) return Result::Rejected;
		const uint64_t base=fTicket.index*kLeaseWindow;
		const auto span=[&](unsigned i,unsigned n)->GgttSpan {
			return {base+fTicket.slots[i]*kGpuPage,n*kGpuPage};
		};
		const RcsWindowLayout layout{span(0,1),span(1,1),span(2,kRcsContextPages)};
		fWindowTicket={b.fEpoch,fTicket.serial,{base,kLeaseWindow},layout};
		fPlan={b.borrow(),b.fPolicy,b.fBase,b.fBus[0]};
		fWindow=new(fStorage) NativeRcsWindow(fWindowTicket,authority(),io(),
			fPlan,screen,denied,count);
		return Result::Idle;
	}
	static NativeRcsDesktop& get(void* p) { return *static_cast<NativeRcsDesktop*>(p); }
	static bool overlap(const void* out,const void* p,size_t bytes) {
		const auto a=uintptr_t(out),b=uintptr_t(p);
		return a>=b ? a-b<bytes : b-a<kGpuPage;
	}
	bool validTicket() const {
		if (!fTicket.serial || fTicket.epoch!=fBacking->fEpoch || fTicket.reserved
			|| fTicket.index<8 || fTicket.index>=511) return false;
		for (unsigned i=0;i<18;++i) {
			const auto s=fTicket.slots[i];
			if (s>=511 || (i>2 && s!=fTicket.slots[2]+i-2)) return false;
			for (unsigned j=0;j<i;++j) if (s==fTicket.slots[j]) return false;
		}
		return true;
	}
	bool quiet() const { return fAbsent(fEngine.cookie,fBacking->fEpoch); }
	bool exclusive(bool recovery) const {
		return fBacking && fEngine.exclusive(fEngine.cookie,fBacking->fEpoch)
			&& fGate.holds(&fTicket,recovery);
	}
	bool owns(const RcsWindowTicket& w) const {
		const auto& t=fWindowTicket;
		return t.epoch==w.epoch && t.serial==w.serial && sameSpan(t.window,w.window)
			&& sameSpan(t.layout.ring,w.layout.ring) && sameSpan(t.layout.hwsp,w.layout.hwsp)
			&& sameSpan(t.layout.context,w.layout.context);
	}
	RcsWindowAuthority authority() {
		return {this,[](void* p,const RcsWindowTicket& t,const RcsDmaPlan& plan,bool recovery) {
				auto& q=get(p);
				if (!q.owns(t) || plan.hwsp!=q.fPlan.hwsp || plan.statusDma!=q.fPlan.statusDma
					|| plan.image.cookie!=q.fBacking || !q.fBacking->fBorrowed) return false;
				if (recovery) q.fReturning=true;
				return recovery==q.fReturning && q.fGate.holds(&q.fTicket,recovery);
			},[](void* p,const RcsWindowTicket& t) {
				auto& q=get(p);
				return q.owns(t) && q.quiet();
			}};
	}
	unsigned index(uint64_t at) const {
		const auto offset=at-fWindowTicket.window.offset;
		return offset<kLeaseWindow && !(offset%kGpuPage) ? unsigned(offset/kGpuPage):512;
	}
	GgttIo io() {
		return {this,[](void* p) {
				auto& q=get(p);
				return q.fGate.holds(&q.fTicket,q.fReturning);
			},[](void* p,uint64_t at,uint64_t& word) {
				auto& q=get(p);
				const unsigned index=q.index(at);
				if (!q.fGate.load(&q.fTicket,index,&word,q.fReturning)) return false;
				// The zero-based window adapter works in logical entries.
				// A slot is empty only on an exact raw match. A changed
				// inactive payload, including zero, is never equivalent.
				for (unsigned i=0;i<18;++i) if (index==q.fTicket.slots[i]) {
					if (word==q.fInactive[i]) word=0;
					else if (!(word&1)) return false;
					break;
				}
				return true;
			},[](void* p,uint64_t at,uint64_t word) {
				auto& q=get(p);
				return q.fReturning==!word && q.exclusive(q.fReturning) && q.quiet()
					&& q.fBacking->live() && q.fGate.store(&q.fTicket,q.index(at),word);
			},[](void* p) {
				auto& q=get(p);
				return q.exclusive(q.fReturning) && q.quiet() && q.fGate.sync(&q.fTicket,q.fReturning);
			}};
	}
	// The engine's transaction epoch is the unique grant serial. Every
	// callback re-associates it with the unchanged platform display epoch.
	bool current(uint64_t serial) const {
		return fWindow && serial==fTicket.serial && exclusive(fReturning) && fBacking->live();
	}
	RcsKernelBinding binding() {
		return {this,fEngine.regs,fPlan.hwsp,fWindowTicket.layout.hwsp,fPlan.statusDma,
			[](void* p)->uint64_t {
				auto& q=get(p);
				return q.current(q.fTicket.serial) && q.quiet() ? q.fTicket.serial:0;
			},[](void* p,uint64_t s) { return get(p).current(s); },
			[](void* p,uint64_t s) {
				auto& q=get(p);
				return q.current(s) && q.fEngine.enter(q.fEngine.cookie,q.fTicket.epoch);
			},[](void* p,uint64_t s) {
				auto& q=get(p);
				return q.fEngine.leave(q.fEngine.cookie,q.fTicket.epoch) && q.current(s);
			},[](void* p,uint64_t s) {
				auto& q=get(p);
				return q.current(s) && q.fBacking->refresh();
			},[](void* p,uint64_t s) {
				auto& q=get(p);
				return q.current(s) && q.fEngine.park(q.fEngine.cookie,q.fTicket.epoch) && q.current(s);
			},[](void* p,uint64_t s) {
				auto& q=get(p);
				if (!q.current(s) || !q.fEngine.unbind(q.fEngine.cookie,q.fTicket.epoch)
					|| !q.quiet() || !q.current(s)) return false;
#ifdef N150_DESKTOP_IRIS
				if (q.fIrisMode && !q.dropIris()) return false;
#endif
				return q.current(s);
			},[](void* p,uint64_t s) {
				auto& q=get(p);
				return q.current(s) && !q.fBacking->fBorrowed && q.quiet();
			},[](void* p) {
				const auto& e=get(p).fEngine;
				return e.clock(e.cookie);
			},[](void* p,uint64_t s,GgttSpan status) {
				auto& q=get(p);
				return q.current(s) && q.quiet() && sameSpan(status,q.fWindowTicket.layout.hwsp)
					&& q.fWindow->callbacks().live(q.fWindow,s) && q.fBacking->refresh()
#ifdef N150_DESKTOP_RCS
					&& (!q.fEngine.select || q.fEngine.select(q.fEngine.cookie,q.fWindowTicket))
#endif
					&& q.fEngine.bind(q.fEngine.cookie,q.fTicket.epoch,status) && q.current(s)
					&& q.fBacking->refresh() && q.fWindow->callbacks().live(q.fWindow,s);
			}};
	}
#ifdef N150_DESKTOP_IRIS
	NativeRcsIrisQueue fIrisQueue;
	uint64_t fIrisSerial=0;
	bool fIrisMode=false,fFixedMode=false,fIrisBound=false;
	bool dropIris() {
		if (!quiet() || !fWindow) return false;
		if (fIrisSerial) {
			const auto w=fWindow->callbacks();
			if (!w.revoke(w.cookie,fIrisSerial) || !fWindow->detached(fTicket.epoch))
				return false;
			fIrisSerial=0;
		}
		auto& image=fPlan.image;
		return !fBacking->fBorrowed || image.drop(image.cookie);
	}
	static bool mapped(void* p,uint64_t epoch,uint64_t serial,const rcs_file::Ticket&,
		GgttSpan ring,GgttSpan ctx,const DmaPage (&g)[kRcsGlobalPages],GgttSpan status,
		uint64_t statusBus) {
		auto& q=get(p);
		const auto& w=q.fWindowTicket;
		if (w.epoch!=epoch || w.serial!=serial || serial!=q.fIrisSerial || !q.current(serial)
			|| !sameSpan(w.layout.ring,ring) || !sameSpan(w.layout.context,ctx)
			|| !sameSpan(w.layout.hwsp,status) || q.fPlan.statusDma!=statusBus) return false;
		for (unsigned i=0;i<kRcsGlobalPages;++i) {
			const unsigned page=1+kRcsVmPages+i;
			if (g[i].dma!=q.fBacking->fBus[page]
				|| g[i].cpu!=q.fBacking->fBase+page*512) return false;
		}
		const auto lease=q.fWindow->callbacks();
		return lease.live(lease.cookie,serial) && q.current(serial);
	}
public:
	bool inheritIris(const RcsParkReturn& proof,uint64_t epoch) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || fFixedMode || fIrisMode || fBacking || fIrisBound
			|| !fIrisQueue.inherit(proof,epoch)) return false;
		fIrisMode=true;
		return true;
	}
	// Serialized by the parent display session. Success here only queues a
	// cold initializer. Caller always invokes close after the last poll.
	rcs_file::Event submitIris(NativeRcsBacking& b,NativeRcsIrisBacking& pool,
		const n150_rcs_grant& gate,RcsPlatformLease engine,Unbound unbound,
		GgttSpan screen,const GgttSpan* denied,size_t count,const RcsContextProfile& profile,
		const rcs_file::Job& job,const rcs_file::Ticket& ticket,RcsIrisProgram program,
		int64_t until,const char** stage=nullptr) {
		using Event=rcs_file::Event;
		if (stage) *stage="gate";
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || fBacking || fFixedMode || fIrisBound || !fIrisQueue.available(job.slot)
			|| !pool.reserved() || !pool.releasable() || !ticket.cookie
			|| ticket.generation!=job.generation || ticket.sequence!=job.sequence
			|| !irisControlSlot(job.slot,job.sequence) || until==INT64_MAX)
			return Event::Refused;
		fIrisMode=true;
		if (prepare(b,gate,engine,unbound,screen,denied,count,0,0,until)!=Result::Idle)
			return Event::Refused;
		const auto& layout=fWindowTicket.layout;
		const auto lease=fWindow->callbacks();
		auto& image=fPlan.image;
		if (!image.hold(image.cookie)) return Event::Refused;
		const auto fail=[&] {
			if (!dropIris() || (!pool.releasable() && !pool.cancel(b.fEpoch)))
				return Event::Lost;
			return Event::Refused;
		};
		// Recheck physical page identities and permissions against the
		// parent's sealed ledger. No new mapping on an active domain.
		uint64_t bus[NativeRcsBacking::pages-1]{};
		if (!mapPinnedPages(b.fBase+512,NativeRcsBacking::pages-1,image,b.fPolicy,bus,
			[](unsigned i){ return NativeRcsBacking::writable(i+1); })
			|| !image.stillUsable(image.cookie)) return fail();
		DmaPage globals[kRcsGlobalPages]{};
		for (unsigned i=0;i<kRcsGlobalPages;++i)
			globals[i]={b.fBase+512*(1+kRcsVmPages+i),bus[kRcsVmPages+i]};
		if (stage) *stage="snapshot";
		const auto* snapshot=pool.snapshot(b.fEpoch,job);
		if (!snapshot) return fail();
		if (stage) *stage="command";
		RcsIrisContext cold;
		if (!cold.stage(profile,layout.ring,layout.context,globals,*snapshot,ticket)
			|| !irisColdControlSlot(job.slot,job.sequence)) return fail();
		if (stage) *stage="window";
		if (!lease.install(lease.cookie,layout.ring,layout.context,globals,fIrisSerial)
			|| fIrisSerial!=fTicket.serial || !lease.live(lease.cookie,fIrisSerial)) return fail();
		if (stage) *stage="bind";
		if (!pool.bindIris(b.fEpoch,ticket,cold,
			cold.computeSetupOnly() ? RcsIrisProgram{}:program)) return fail();
		fIrisBound=true;
		if (stage) *stage="publish";
		const auto result=fIrisQueue.start(pool,ticket,binding(),mapped,until);
		return result==Event::Queued ? result:Event::Lost;
	}
	rcs_file::Event pollIris(const rcs_file::Ticket& ticket) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || !fIrisBound) return rcs_file::Event::Refused;
		const auto result=fIrisQueue.poll(ticket);
		if (result==rcs_file::Event::Completed) fIrisBound=false;
		return result;
	}
	bool retiredIris(uint64_t e,const rcs_file::Ticket& t) const {
		return fIrisQueue.retired(e,t);
	}
private:
#endif
	NativeRcsBacking* fBacking=nullptr;
	n150_rcs_grant fGate{};
	n150_rcs_ticket fTicket{};
	uint64_t fInactive[18]{};
	RcsPlatformLease fEngine{};
	Unbound fAbsent=nullptr;
	RcsDmaPlan fPlan{};
	RcsWindowTicket fWindowTicket{};
	NativeRcsWindow* fWindow=nullptr;
	alignas(NativeRcsWindow) unsigned char fStorage[sizeof(NativeRcsWindow)]{};
	RcsExeclist fQueue;
	bool fBusy=false,fReturning=false;
};
}
#endif
