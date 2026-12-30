// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_IRIS_SESSION_H
#define RENKU_RUN002_NATIVE_RCS_IRIS_SESSION_H
#ifdef N150_DESKTOP_IRIS
#include "NativeRcsDesktop.h"

namespace n150_copy {
// One authorized file at a time, retaining the ticket counter. This is a
// control workload, not a registration for arbitrary GL command streams.
// The display owner supplies all memory, topology and timing. The only
// programmable input trusted here is a separate, pinned kernel reference.
struct RcsIrisLease {
	NativeRcsBacking* globals;
	n150_rcs_grant gate;
	RcsPlatformLease engine;
	NativeRcsDesktop::Unbound unbound;
	GgttSpan screen;
	const GgttSpan* denied;
	size_t count;
	RcsContextProfile profile;
	NativeRcsIrisBacking* pool;
};
struct RcsIrisSessionOwner {
	void* cookie;
	int32_t team;
	uint32_t serial;
	uint64_t epoch;
	rcs_file::Device device;
	rcs_file::Hardware hardware;
	RcsIrisProgram reference;
	// Display lock serializes operations. Validate identity even when
	// entering from release, where the client's team may no longer exist.
	bool (*live)(void*,uint64_t,uint32_t);
	// begin=false must leave the display unchanged. End is paired only
	// with a clean refusal or a proven eviction and restored GGTT window.
	bool (*begin)(void*,uint64_t,const rcs_file::Ticket&,RcsIrisLease&);
	bool (*end)(void*,uint64_t,const rcs_file::Ticket&,bool completed);
	// The production domain is active only during a Work pin. Reacquire
	// the same backing for scrub, without a new submission or GGTT lease.
	bool (*beginScrub)(void*,uint64_t,const rcs_file::Ticket&,NativeRcsIrisBacking&);
	int64_t (*clockUs)(void*); // same origin as RcsPlatformLease::clock
	void (*delay)(void*,unsigned);
	bool (*timestamp)(void*,uint64_t,uint64_t&);
	bool (*resetStats)(void*,uint64_t,uint32_t,rcs_file::ResetCounts&);
};
class NativeRcsIrisSession {
	using Event=rcs_file::Event;
	using Ticket=rcs_file::Ticket;
public:
	NativeRcsIrisSession()=default;
	NativeRcsIrisSession(const NativeRcsIrisSession&)=delete;
	NativeRcsIrisSession& operator=(const NativeRcsIrisSession&)=delete;
	bool open(const RcsIrisSessionOwner& o,NativeRcsDesktop& desktop) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || fOwner.cookie || o.team<=0 || !o.serial || !o.epoch
			|| !o.cookie || !o.live || !o.begin || !o.end || !o.clockUs || !o.delay
			|| !o.reference.bytes || o.reference.size!=65536 || !o.hardware.contextIsolation
			|| !o.hardware.timestampHz || !o.hardware.dss || o.hardware.dss>6
			|| !o.beginScrub || !o.live(o.cookie,o.epoch,o.serial))
			return false;
		fOwner=o;
		fDesktop=&desktop;
		fProvider={this,
			[](void* p,uint64_t g){ return self(p).ready(g); },
			[](void* p,rcs_file::Device& d) {
				auto& s=self(p);
				if (!s.live()) return false;
				d=s.fOwner.device;
				return true;
			},[](void* p,rcs_file::Hardware& h) {
				auto& s=self(p);
				if (!s.live()) return false;
				h=s.fOwner.hardware;
				return true;
			},[](void* p,const rcs_file::Job& j,Ticket& out){ return self(p).submit(j,out); },
			[](void* p,const Ticket& t,int64_t ns,Ticket& out){ return self(p).observe(t,ns,out); }};
		if (o.timestamp) fProvider.timestamp=[](void* p,uint64_t g,uint64_t& ticks) {
			auto& s=self(p);
			return s.ready(g) && s.fOwner.timestamp(s.fOwner.cookie,g,ticks) && s.ready(g);
		};
		if (o.resetStats) fProvider.resetStats=[](void* p,uint64_t g,uint32_t ctx,
			rcs_file::ResetCounts& stats) {
			auto& s=self(p);
			return s.ready(g) && s.fOwner.resetStats(s.fOwner.cookie,g,ctx,stats) && s.ready(g);
		};
		fProvider.clockNs=[](void* p)->int64_t {
			auto& s=self(p);
			const auto us=s.live()?s.time():-1;
			return us<0 ? -1:us*1000;
		};
		fProvider.releaseCompleted=[](void* p,const Ticket& t){ return self(p).release(t); };
		fProvider.allowClient=[](void* p,int32_t team,uint64_t e,uint32_t serial) {
			const auto& s=self(p);
			return team==s.fOwner.team && e==s.fOwner.epoch && s.ready(serial);
		};
		return true;
	}
	const RcsFileProvider* provider() const { return fOwner.cookie ? &fProvider:nullptr; }
	// The parent may service the queue without a waiting userspace thread.
	// An evicted ticket is still owed to this file exactly once. The parent
	// must serialize this pump with file control and release.
	Event service() {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || !fOwner.cookie) return Event::Refused;
		if (fLost) return Event::Lost;
		if (!fPending.cookie) return fUnreported ? Event::Completed:Event::Refused;
		const Ticket t=fPending;
		return progress(t,0);
	}
	bool retained() const { return fBusy || fLost || fPending.cookie || fDone.cookie; }
	// Called with the display mutex after the last VFS binding was
	// removed. Keep the cookie high-water mark across clean file closes.
	bool disconnect(uint64_t epoch,uint32_t serial) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || !fOwner.cookie || fOwner.epoch!=epoch || fOwner.serial!=serial
			|| fLost || fScrubbing || fUnreported || fPending.cookie || fDone.cookie
			|| (fContext && !fReleased) || (fPool && !fPool->releasable())) return false;
		fOwner={};
		fProvider={};
		fDesktop=nullptr;
		fPool=nullptr;
		fReleased=false;
		fContext=fVm=0;
		fLast=fLimit=0;
		return true;
	}
private:
	static NativeRcsIrisSession& self(void* p){ return *static_cast<NativeRcsIrisSession*>(p); }
	static bool same(const Ticket& a,const Ticket& b) {
		return a.cookie && a.cookie==b.cookie && a.generation==b.generation && a.sequence==b.sequence;
	}
	bool live() const {
		return !fLost && !fReleased && fOwner.live(fOwner.cookie,fOwner.epoch,fOwner.serial);
	}
	bool ready(uint64_t g) const { return !fScrubbing && g==fOwner.serial && live(); }
	int64_t time() const {
		auto us=fOwner.clockUs(fOwner.cookie);
		return us>=0 && us<=INT64_MAX/1000 ? us:-1;
	}
	// Only the kernel job outcome. User GL pixels and file return have
	// their own independent witnesses. Keep the sizes, never GEM bytes.
	Event report(Event event,const char* stage) const {
#ifdef __HAIKU__
		dprintf("N150_RCS_IRIS gen=%llu team=%ld file=%lu seq=%llu slot=%lu bytes=%lu "
			"objects=%lu returned=%u state=%s stage=%s\n",
			(unsigned long long)fOwner.epoch,long(fOwner.team),(unsigned long)fOwner.serial,
			(unsigned long long)fAttempt,(unsigned long)fSlot,(unsigned long)fBytes,
			(unsigned long)fObjects,unsigned(event!=Event::Lost),
			event==Event::Lost ? "lost":event==Event::Completed ? "completed":"refused",stage);
#else
		(void)stage;
#endif
		return event;
	}
	Event lost() {
		fLost=true;
		return report(Event::Lost,fStage);
	}
	Event submit(const rcs_file::Job& j,Ticket& out) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || fPending.cookie || fUnreported || !ready(j.generation))
			return Event::Refused;
		fAttempt=j.sequence;
		fSlot=j.slot;
		fBytes=j.bytes;
		fObjects=j.count;
		// A second context is allowed only after the same file and VM
		// retired both shaderless initializers. A rejected writer cannot
		// replace the established reader or consume its retirement ticket.
		if (fSerial==UINT64_MAX || !irisControlSlot(j.slot,j.sequence)
			|| j.sequence!=1+fDone.sequence || !j.context || !j.vm
			|| (fContext && (fVm!=j.vm || (fContext!=j.context
				&& (!fPool || (!fPool->writerTransition(j,fDone,fContext)
					&& !fPool->readerTransition(j,fDone,fContext)))))))
			return report(Event::Refused,"profile");
		const auto at=time();
		if (at<0 || at>INT64_MAX/1000-kBudgetUs) return report(Event::Refused,"clock");
		const Ticket ticket{j.generation,j.sequence,++fSerial};
		RcsIrisLease lease{};
		fStage="loan";
		if (!fOwner.begin(fOwner.cookie,fOwner.epoch,ticket,lease))
			return live() ? report(Event::Refused,fStage):lost();
		fLimit=at+kBudgetUs;
		fLast=at;
		if (!live() || !lease.pool || (fPool && fPool!=lease.pool)
			|| !lease.pool->reserved() || !lease.pool->releasable()) return lost();
		fPool=lease.pool;
		auto status=Event::Refused;
		if (lease.globals)
			status=fDesktop->submitIris(*lease.globals,*fPool,lease.gate,lease.engine,lease.unbound,
				lease.screen,lease.denied,lease.count,lease.profile,j,ticket,
				j.slot ? fOwner.reference:RcsIrisProgram{},fLimit,&fStage);
		if (status==Event::Refused) {
			const auto* refused=fStage;
			fStage="cancel";
			if (!live() || !fDesktop->close() || !fPool->releasable()
				|| (!fDone.cookie && !fPool->scrubRejected(fOwner.epoch))
				|| !fOwner.end(fOwner.cookie,fOwner.epoch,ticket,false) || !live()) return lost();
			return report(status,refused);
		}
		if (status!=Event::Queued || !live()) return lost();
		fStage="completion";
		fContext=j.context;
		fVm=j.vm;
		fPending=out=ticket;
		return Event::Queued;
	}
	Event observe(const Ticket& t,int64_t ns,Ticket& out) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || (!same(t,fPending) && !(fUnreported && same(t,fDone))))
			return Event::Refused;
		if (!live()) return lost();
		const auto result=fUnreported ? Event::Completed:progress(t,ns);
		if (result==Event::Completed) {
			out=fDone;
			fUnreported=false;
		}
		return result;
	}
	Event progress(const Ticket& t,int64_t ns) {
		for (;;) {
			if (!live()) return lost();
			const auto status=fDesktop->pollIris(t);
			if (status==Event::Completed) {
				fStage="return";
				if (!live() || !fDesktop->retiredIris(fOwner.epoch,t) || !fDesktop->close()
					|| !fPool->releasable() || !fOwner.end(fOwner.cookie,fOwner.epoch,t,true)
					|| !live()) return lost();
				fDone=t;
				fUnreported=true;
				fPending={};
				return report(status,fStage);
			}
			const auto now=time();
			if (status!=Event::Pending || now<fLast || now>=fLimit || !live()) return lost();
			fLast=now;
			// A caller timeout leaves the device deadline and ticket intact.
			if (ns<=now*1000) return Event::Pending;
			const auto left=(ns-now*1000)/1000;
			if (!left) return Event::Pending;
			const auto remaining=left<fLimit-now ? left:fLimit-now;
			fOwner.delay(fOwner.cookie,remaining>50 ? 50:unsigned(remaining));
			if (time()<=now) return lost();
		}
	}
	bool release(const Ticket& t) {
		rcs_detail::Transaction lock(fBusy);
		if (!lock.acquired || fPending.cookie || fUnreported || !same(t,fDone) || !live()
			|| !fDesktop->retiredIris(fOwner.epoch,t) || !fPool) return false;
		if (!fScrubbing) {
			if (!fOwner.beginScrub(fOwner.cookie,fOwner.epoch,t,*fPool)) return false;
			fScrubbing=true;
		}
		if (!live() || !fPool->releaseGeneration(fOwner.epoch,t)) return false;
		if (!fOwner.end(fOwner.cookie,fOwner.epoch,t,false)) {
			fStage="scrub";
			(void)lost();
			return false;
		}
		fScrubbing=false;
		fReleased=true;
		fDone={};
		return true;
	}
	static constexpr int64_t kBudgetUs=350000;
	RcsIrisSessionOwner fOwner{};
	RcsFileProvider fProvider{};
	NativeRcsDesktop* fDesktop=nullptr;
	NativeRcsIrisBacking* fPool=nullptr;
	Ticket fPending{},fDone{};
	const char* fStage="open";
	uint64_t fSerial=0,fAttempt=0;
	uint32_t fSlot=0,fBytes=0,fObjects=0;
	uint32_t fContext=0,fVm=0;
	int64_t fLast=0,fLimit=0;
	bool fBusy=false,fLost=false,fReleased=false,fUnreported=false,fScrubbing=false;
};
}
#endif
#endif
