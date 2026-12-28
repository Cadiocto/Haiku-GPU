// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_DESKTOP_H
#define RENKU_RUN002_NATIVE_RCS_DESKTOP_H
#include "NativeRcsGrant.h"
#include "NativeRcsBacking.h"
#include "NativeRcsWindow.h"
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
		const uint64_t base=fTicket.index*kLeaseWindow;
		const auto span=[&](unsigned i,unsigned n)->GgttSpan {
			return {base+fTicket.slots[i]*kGpuPage,n*kGpuPage};
		};
		const RcsWindowLayout layout{span(0,1),span(1,1),span(2,kRcsContextPages)};
		fWindowTicket={b.fEpoch,fTicket.serial,{base,kLeaseWindow},layout};
		fPlan={b.borrow(),b.fPolicy,b.fBase,b.fBus[0]};
		fWindow=new(fStorage) NativeRcsWindow(fWindowTicket,authority(),io(),
			fPlan,screen,denied,count);
		const RcsResources resources{fPlan.image,b.fPolicy,pat,profile,layout.ring,
			layout.context,fWindow->callbacks(),syncPinnedCpuPages,b.fBase+512};
		return fQueue.submit(binding(),resources,source,bo,variant,until);
	}

	Result poll(uint32_t (&pixels)[1024]) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired) return Result::Busy;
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
				return q.fGate.load(&q.fTicket,q.index(at),&word,q.fReturning);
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
				return q.current(s) && q.fEngine.unbind(q.fEngine.cookie,q.fTicket.epoch)
					&& q.quiet() && q.current(s);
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
	NativeRcsBacking* fBacking=nullptr;
	n150_rcs_grant fGate{};
	n150_rcs_ticket fTicket{};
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
