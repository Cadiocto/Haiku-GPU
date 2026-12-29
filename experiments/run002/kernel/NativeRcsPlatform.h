// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_PLATFORM_H
#define RENKU_RUN002_NATIVE_RCS_PLATFORM_H

#include "NativeRcsWindow.h"
#include "NativeRcsParkLease.h"
#include "BcsDeviceState.h"
#include "BcsCsb.h"
#include "TransitionClock.h"
#include "EngineTopology46d4.h"

#ifdef N150_DESKTOP_RCS
namespace n150_copy {

// The retained display owns the sole writable UC page at BAR0+0x2000.
// The owner pins power, PCI identity, VT-d, firmware exclusion, the GT
// fault monitor, cache policy and exclusion of BCS/VCS until finish().
// enter/leave also cover posting reads. There is NO fallback mapping and
// no mode takeover, reset, interrupt or forcewake register write here.
struct RcsRetainedOwner {
	void* cookie;
	volatile uint32_t* regs;
	bool (*held)(void*,uint64_t);
	bool (*enter)(void*,uint64_t,bool recovery);
	bool (*leave)(void*,uint64_t,bool recovery);
	int64_t (*clock)(void*); // monotonic microseconds
	void (*delay)(void*,unsigned);
};

// Optional timing for the *same* raw read, under the retained pin. Use
// system_time in the kernel. Do not include lease acquisition, MMIO health
// checks or release in the uncertainty of the counter observation.
struct RcsTimestampWindow {
	void* cookie;
	int64_t (*clockUs)(void*);
	int64_t begin=0,end=0;
	bool bounded() const { return begin>0 && end>=begin && end-begin<=50; }
};

struct RcsColdReading {
	int64_t begin,end;
	uint64_t ticks;
	// Invert the quantized inequalities of NativeRcsIrisMeasurements::rate.
	// Keep only triples with a common representable rate. The actual
	// nominal frequency remains independent and may disagree with it.
	bool consistent(const RcsColdReading& prev,uint64_t& lo,uint64_t& hi) const {
		if (begin-prev.end<10000 || end-prev.begin>1000000 || ticks<=prev.ticks)
			return false;
		const auto delta=ticks-prev.ticks;
		if (delta<1000 || delta>uint64_t(INT32_MAX)+1) return false;
		const auto lower=(delta-1)*1000000/uint64_t(end-prev.begin+1)+1;
		const auto upper=((delta+1)*1000000-1)/uint64_t(begin-prev.end-1);
		if (lower>lo) lo=lower;
		if (upper<hi) hi=upper;
		return lo<=hi;
	}
};
enum class RcsColdStatus { Sampled, Preimage, Deadline, Unstable, Lost };

namespace rcs_detail {
struct UcRegisters {
	static void store(volatile uint32_t* regs,unsigned offset,uint32_t value) {
		regs[offset/4]=value;
	}
};

// Gen12.0 RCS0. The submission owner checks the two HWSP events, image
// and per-draw nonce. This layer can only bind, park and restore an engine
// whose cold preimage was independently observed under the parent pin.
template<class Registers>
class Platform {
public:
	Platform()=default;
	Platform(const Platform&)=delete;
	Platform& operator=(const Platform&)=delete;

	bool open(RcsRetainedOwner owner,const Topology46d4& topo,
		const RcsParkReturn* previous=nullptr) {
		const RcsParkReturn prior=previous ? *previous:RcsParkReturn{};
		if (fEpoch || fLost || (previous && (!prior.valid(topo.epoch)
			|| prior.tag>=2046 || prior.serial==UINT64_MAX)) || !topo.canStageRcs() || !owner.cookie || !owner.regs
			|| uintptr_t(owner.regs)%kGpuPage || !owner.held || !owner.enter
			|| !owner.leave || !owner.clock || !owner.delay) return false;
		fEpoch=topo.epoch;
		fOwner=owner;
		if (!start(false)) return false;
		fGraphics=read(0x29c);
		fMi=read(0x9c);
		fMask=read(0x98);
		fIrq=read(0x218);
		fStatus=read(0x234);
		// A repeat admission must reconstruct the previous endpoint before
		// the owner is allowed to select a new GGTT grant.
		const auto baseline=[this](uint32_t reg) { return read(reg-0x2000); };
		const bool admitted=previous ? prior.matches(fEpoch,baseline):fStatus==1;
		const bool ok=admitted && now()>0 && healthy() && fMi!=UINT32_MAX && (fMi&0x300u)==0x300u
			&& (fGraphics&8u) && !(fIrq&0x83u) && pristine() && pristine()
			&& (!previous || prior.matches(fEpoch,baseline));
		if (!end() || !ok) return lost();
		if (previous) {
			fSerial=prior.serial;
			fLastTag=prior.tag;
		}
		fOpen=true;
		return true;
	}

	// Call only after NativeRcsDesktop::close returned true. A single
	// lost posting read retains the physical lease for the parent.
	bool finish() {
		if (!fOpen || fSelected || !unbound(this,fEpoch)) return false;
		fOpen=false;
		return true;
	}
	bool retained() const { return fOpen || fLost || fPin || fSelected; }
	bool failed() const { return fLost; }
	RcsParkReturn returned() const {
		if (retained() || !fRetiredStatus || fStatus!=fRetiredStatus) return {};
		return {fEpoch,fRetiredStatus,fGraphics,fMi,fMask,fIrq,fLastTag,fRetiredSerial};
	}

	// i915_gem_read_render_timestamp() asks for 0x2358|1 on Gen12.
	// Keep the BAR offset private. The timestamp is never a completion.
	bool timestamp(uint64_t e,uint64_t& ticks,RcsTimestampWindow* window=nullptr) {
		if ((window && !window->clockUs) || !current(e) || fParked || !start(false)) return false;
		uint64_t local=0;
		auto sample=window ? *window:RcsTimestampWindow{};
		const auto result=readCounter(local,window ? &sample:nullptr);
		if (!end() || result!=CounterRead::Success) return lost();
		// Publish only a stable pair after the *last* owner check.
		if (window) *window=sample;
		ticks=local;
		return true;
	}

	// Read-only cold observation. Never sets fOpen, hands out a lease,
	// selects a context or accepts an active Execlists endpoint.
	static RcsColdStatus coldClock(RcsRetainedOwner owner,uint64_t epoch,
		const BcsDeviceState& state,RcsColdReading (&out)[3]) {
		using Result=RcsColdStatus;
		if (!epoch || !owner.cookie || !owner.regs || uintptr_t(owner.regs)%kGpuPage
			|| !owner.held || !owner.enter || !owner.leave || !owner.clock || !owner.delay
			|| !state.inactive(false) || (state.miMode&0x300u)!=0x300u || state.ringCtl
			|| state.elsq>1 || ((state.graphicsMode&8) && state.elsq)) return Result::Lost;
		Platform p;
		p.fOwner=owner;
		p.fEpoch=epoch;
		p.fGraphics=state.graphicsMode;
		p.fMi=state.miMode;
		p.fStatus=state.elsq;
		if (!p.held()) return Result::Lost;
		const auto at=owner.clock(owner.cookie);
		if (at<=0 || at>INT64_MAX-350000) return Result::Deadline;
		const auto until=at+350000;
		int64_t last=at;
		uint64_t lo=1,hi=INT32_MAX;
		RcsColdReading readings[3]{};
		for (unsigned i=0;i<3;i++) {
			if (i) {
				if (!p.held()) return Result::Lost;
				const auto before=owner.clock(owner.cookie);
				if (before<last || before>=until-11000) return Result::Deadline;
				owner.delay(owner.cookie,11000);
				last=before;
			}
			const auto begin=owner.clock(owner.cookie);
			if (!p.held()) return Result::Lost;
			if (begin<last || begin>=until) return Result::Deadline;
			if (!p.start(false)) return Result::Lost;
			const auto status=p.coldSample(!i,begin,until,readings[i]);
			if (!p.end() || status==Result::Lost) return Result::Lost;
			last=owner.clock(owner.cookie);
			if (last<begin || last>=until) return Result::Deadline;
			if (status!=Result::Sampled) return status;
			const auto& sample=readings[i];
			if (sample.end>last || (i && !sample.consistent(readings[i-1],lo,hi)))
				return Result::Unstable;
		}
		for (unsigned i=0;i<3;++i) out[i]=readings[i];
		return Result::Sampled;
	}

	RcsPlatformLease lease() {
		if (!fOpen || fLost) return {};
		return {this,fOwner.regs,
			[](void* p,uint64_t e){ return self(p).current(e); },
			[](void* p,uint64_t e){ return self(p).enter(e); },
			[](void* p,uint64_t e){ return self(p).leave(e); },
			[](void* p,uint64_t e,GgttSpan s){ return self(p).bind(e,s); },
			[](void* p,uint64_t e){ return self(p).park(e); },
			[](void* p,uint64_t e){ return self(p).unbind(e); },
			[](void* p){ return self(p).now(); },
			[](void* p,const RcsWindowTicket& t){ return self(p).select(t); }};
	}
	static bool unbound(void* p,uint64_t e) {
		auto& q=self(p);
		if (!q.current(e) || q.fSelected || !q.start(true)) return false;
		const bool ok=q.healthy() && q.pristine() && q.pristine();
		return (q.end() && ok) || q.lost();
	}

private:
	// Caller must own the pin on entry and check its release before
	// publishing any value. Counter instability is distinct from pin loss.
	enum class CounterRead { Success, Unstable, Lost };
	CounterRead readCounter(uint64_t& ticks,RcsTimestampWindow* window) {
		int64_t begin=0,finish=0;
		bool ok=healthy();
		uint32_t lo=0,hi=0;
		bool stable=false;
		for (unsigned i=0;ok && i<3;++i) {
			if (window) {
				begin=window->clockUs(window->cookie);
#if defined(__x86_64__)
				asm volatile("lfence" ::: "memory");
#endif
			}
			hi=read(0x35c);
			lo=read(0x358);
			if (hi!=UINT32_MAX && hi==read(0x35c)) {
				if (window) {
#if defined(__x86_64__)
					asm volatile("lfence" ::: "memory");
#endif
					finish=window->clockUs(window->cookie);
				}
				stable=true;
				break;
			}
			ok=held() && healthy();
		}
		if (!ok || !healthy()) return CounterRead::Lost;
		if (!stable) return CounterRead::Unstable;
		if (window) { window->begin=begin; window->end=finish; }
		ticks=(uint64_t(hi)<<32)|lo;
		return CounterRead::Success;
	}

	RcsColdStatus coldSample(bool first,int64_t begin,int64_t until,RcsColdReading& out) {
		using Result=RcsColdStatus;
		if (first) {
			fMask=read(0x98);
			fIrq=read(0x218);
		}
		if (!healthy() || read(0x9c)!=fMi || read(0x234)!=fStatus || read(0x3c))
			return Result::Lost;
		if (fMask==UINT32_MAX || (fIrq&0x83u) || !zeroContext())
			return first ? Result::Preimage:Result::Lost;
		if (!pristine()) return Result::Lost;
		const auto at=fOwner.clock(fOwner.cookie);
		if (at<begin || at>=until) return Result::Deadline;
		RcsTimestampWindow window{fOwner.cookie,fOwner.clock};
		uint64_t ticks=0;
		const auto result=readCounter(ticks,&window);
		if (result==CounterRead::Lost || !held() || !pristine() || !pristine()) return Result::Lost;
		if (result!=CounterRead::Success || !window.bounded() || window.begin<at)
			return Result::Unstable;
		if (window.end>=until) return Result::Deadline;
		out={window.begin,window.end,ticks};
		return Result::Sampled;
	}

	static Platform& self(void* p) { return *static_cast<Platform*>(p); }
	bool lost() { fLost=true; return false; }
	uint32_t read(unsigned reg) const { return fOwner.regs[reg/4]; }
	bool held() const { return !fLost && fOwner.held(fOwner.cookie,fEpoch); }
	bool current(uint64_t e) const { return fOpen && fEpoch==e && held(); }
	int64_t now() {
		const auto at=fOwner.clock(fOwner.cookie);
		if (at<=0 || !fClock.observe(uint64_t(at))) { lost(); return -1; }
		return at;
	}
	bool start(bool recovery) {
		if (fPin || !held() || !fOwner.enter(fOwner.cookie,fEpoch,recovery)) return false;
		fPin=true;
		fRecovery=recovery;
		if (held()) return true;
		(void)end();
		return lost();
	}
	bool end() {
		if (!fPin || !fOwner.leave(fOwner.cookie,fEpoch,fRecovery)) return lost();
		fPin=false;
		return held() || lost();
	}
	bool healthy() const {
		return fPin && fGraphics!=UINT32_MAX && read(0x29c)==fGraphics
			&& read(0x98)==fMask && read(0x218)==fIrq
			&& !read(0xb0) && !read(0xb8) && !(read(0xd0)&5u);
	}
	bool empty() const {
		for (unsigned i=0;i<16;++i) if (read(0x510+i*4)) return false;
		return true;
	}
	bool sq() const {
		if (read(0x510)!=(uint32_t(fLayout.context.offset)|0x11d)) return false;
		const auto tag=read(0x514);
		if (!tag || (tag&31) || (tag>>5)>2046 || (tag>>5)<=fLastTag || (fTag && fTag!=tag)) return false;
		for (unsigned i=2;i<16;++i) if (read(0x510+i*4)) return false;
		return true;
	}
	RingRegisters ring() const { return {read(0x38),read(0x34),read(0x30),read(0x3c)}; }
	bool zeroContext() const {
		return !read(0x80) && !(read(0x3a0)&0xffff) && empty() && ring().same({});
	}
	bool pristine() const {
		return healthy() && read(0x9c)==fMi && read(0x234)==fStatus && zeroContext();
	}
	bool select(const RcsWindowTicket& ticket) {
		if (!current(ticket.epoch) || fSelected || fPin || ticket.serial<=fSerial
			|| !ggttSpan(ticket.window) || ticket.window.bytes!=kLeaseWindow
			|| ticket.window.offset%kLeaseWindow || ticket.window.offset<8*kLeaseWindow
			|| ticket.window.offset>=511*kLeaseWindow) return false;
		const auto fits=[&](GgttSpan s,unsigned pages) {
			return ggttSpan(s) && s.bytes==pages*kGpuPage && s.offset%kGpuPage==0
				&& s.offset>=ticket.window.offset
				&& s.offset+s.bytes<=ticket.window.offset+kLeaseWindow-kGpuPage;
		};
		const auto& l=ticket.layout;
		if (!fits(l.ring,1) || !fits(l.context,kRcsContextPages) || !fits(l.hwsp,1)
			|| overlaps(l.ring,l.hwsp) || overlaps(l.ring,l.context)
			|| overlaps(l.hwsp,l.context) || !unbound(this,fEpoch)) return false;
		fSerial=ticket.serial;
		fLayout=l;
		fSelected=true;
		return true;
	}
	bool enter(uint64_t e) {
		if (!current(e) || !fBound || !start(fParked)) return false;
		if (healthy() && read(0x80)==fLayout.hwsp.offset) return true;
		(void)end();
		return lost();
	}
	bool leave(uint64_t e) {
		const bool ok=e==fEpoch && fBound && fPin && healthy() && read(0x80)==fLayout.hwsp.offset;
		return (end() && ok) || lost();
	}
	// A posted write is never repeated after an uncertain transition.
	// All source and destination checks execute inside the same pin.
	bool setStop(bool stop,bool completed=false) {
		const auto begin=now();
		if (begin<0 || begin>INT64_MAX-20000 || !held() || !healthy()
			|| read(0x9c)!=(stop ? fMi&~0x100u:fMi)
			|| read(0x80)!=fLayout.hwsp.offset || !stable(completed)) return false;
		Registers::store(fOwner.regs,0x9c,0x1000000u|(stop?0x100u:0u));
		const auto posted=read(0x9c);
		if (posted==UINT32_MAX) return false;
		for (unsigned n=0;n<4000;++n) {
			const auto at=now();
			if (at<0 || at>=begin+20000 || !held() || !healthy()
				|| read(0x80)!=fLayout.hwsp.offset || !stable(completed)) return false;
			const auto mi=read(0x9c);
			if (mi==(stop ? fMi:fMi&~0x100u)) return read(0x9c)==mi;
			if ((mi&~0x300u)!=(fMi&~0x300u)) return false;
			if (n+1<4000) fOwner.delay(fOwner.cookie,5);
		}
		return false;
	}
	bool stable(bool completed) const {
		return completed ? sq() && read(0x234)==fRetiredStatus && ring().same(fRetired)
				&& (read(0x3a0)&0xffff)==fCursor
			: empty() && read(0x234)==fStatus && ring().same({}) && !(read(0x3a0)&0xffff);
	}
	bool bind(uint64_t e,GgttSpan status) {
		if (!current(e) || !fSelected || fBound || status.offset!=fLayout.hwsp.offset
			|| status.bytes!=kGpuPage || !start(false)) return false;
		if (!pristine() || !held() || !pristine()) { (void)end(); return lost(); }
		Registers::store(fOwner.regs,0x80,uint32_t(status.offset));
		const bool ok=read(0x80)==status.offset && setStop(false);
		if (!end() || !ok) return lost();
		fBound=true;
		return true;
	}
	bool park(uint64_t e) {
		if (!current(e) || !fBound || fParked || !start(true)) return false;
		fRetiredStatus=read(0x234);
		fRetired=ring();
		fCursor=read(0x3a0)&0xffff;
		fTag=read(0x514);
		const BcsDeviceState state{fRetiredStatus,fGraphics,read(0x9c),fRetired.ctl,
			read(0xb0),read(0xb8)};
		const bool ok=state.execlistsIdle(true) && fRetired.start==fLayout.ring.offset
			&& fRetired.head==24 && fRetired.tail==24 && fRetired.ctl<=1
			&& CsbCursor::completed(fCursor) && stable(true) && setStop(true,true);
		if (!end() || !ok) return lost();
		fParked=true;
		return true;
	}
	bool restore() {
		// If bind succeeded but arm failed, no SQ word or LOAD was
		// published. A different endpoint is never treated as that case.
		if (!fParked && !setStop(true,false)) return false;
		auto expected=fParked ? fRetired:RingRegisters{};
		auto status=fParked ? fRetiredStatus:fStatus;
		auto hws=uint32_t(fLayout.hwsp.offset);
		auto cursor=fParked ? fCursor:0u;
		const auto safe=[&]() {
			return held() && healthy() && read(0x9c)==fMi && read(0x234)==status
				&& read(0x80)==hws && (read(0x3a0)&0xffff)==cursor
				&& empty() && expected.same(ring());
		};
		// STOP acknowledged, both SQ ports cleared by RcsExeclist,
		// context switched away. Disable the retired ring first. A failed
		// posting read must retain the PTEs, pin and original DMA owner.
		const auto clear=[&](unsigned reg,uint32_t& previous) {
			if (!safe()) return false;
			if (previous) {
				Registers::store(fOwner.regs,reg,0);
				if (read(reg)!=0) return false;
				previous=0;
			}
			return safe();
		};
		if (!clear(0x3c,expected.ctl) || !clear(0x34,expected.head)
			|| !clear(0x30,expected.tail) || !clear(0x38,expected.start)
			|| !clear(0x80,hws)) return false;
		if (cursor) {
			if (!safe()) return false;
			Registers::store(fOwner.regs,0x3a0,CsbCursor::command);
			if (read(0x3a0)&0xffff) return false;
			cursor=0;
		}
		if (!safe()) return false;
		// EL_STATUS is read-only. Track only the actual value proven at
		// retirement, never a new sample after a failed teardown.
		fStatus=status;
		return pristine() && pristine();
	}
	bool unbind(uint64_t e) {
		if (!current(e) || fPin) return false;
		if (!fSelected) return unbound(this,e);
		if (!start(true)) return false;
		const bool ok=fBound ? restore():pristine() && pristine();
		if (!end() || !ok) return lost();
		if (fParked) {
			fLastTag=fTag>>5;
			fRetiredSerial=fSerial;
		}
		fSelected=fBound=fParked=false;
		fTag=fCursor=0;
		fLayout={};
		return unbound(this,e);
	}

	RcsRetainedOwner fOwner{};
	RcsWindowLayout fLayout{};
	TransitionClock fClock;
	RingRegisters fRetired{};
	uint64_t fEpoch=0,fSerial=0,fRetiredSerial=0;
	uint32_t fLastTag=0;
	uint32_t fGraphics=0,fMi=0,fMask=0,fIrq=0,fStatus=0,fRetiredStatus=0,fTag=0,fCursor=0;
	bool fPin=false,fRecovery=false,fSelected=false,fBound=false,fParked=false;
	bool fOpen=false,fLost=false;
};
}
using NativeRcsPlatform=rcs_detail::Platform<rcs_detail::UcRegisters>;
}
#endif
#endif
