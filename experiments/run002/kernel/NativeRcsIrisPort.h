// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_IRIS_PORT_H
#define RENKU_RUN002_NATIVE_RCS_IRIS_PORT_H
#ifdef N150_DESKTOP_IRIS
#include "NativeRcsProvider.h"

namespace n150_copy {
// Signature of the pinned Haiku generic/dpc/v1 queue_dpc operation.
// The publisher owns the dedicated queue and module reference. Never use
// a synchronous executor, or join/delete a queue while holding Guard.
struct RcsIrisPollQueue {
	void* queue;
	int32_t (*post)(void*,void (*)(void*),void*);
	// Runs under Guard after the last poll, never on a lost or uncertain
	// callback. May retry a deferred VFS unbind, never join this worker.
	void (*idle)()=nullptr;
};
// This stack object exists only inside the successful unbind callback.
// It cannot be made from an fd number, a user receipt or a timeout.
class RcsIrisReturn {
	template<class> friend class NativeRcsIrisPort;
	RcsIrisReturn(uint64_t e,uint32_t s) : epoch(e),serial(s) {}
public:
	RcsIrisReturn(const RcsIrisReturn&)=delete;
	RcsIrisReturn& operator=(const RcsIrisReturn&)=delete;
	const uint64_t epoch;
	const uint32_t serial;
};
// One kernel-only connection per qualified open. The display publisher
// may reserve the Arena before an epoch exists. It binds the actual session
// once, under Guard, after obtaining the display epoch. The table outlives
// every file callback, including VFS release in a different team.
template<class Guard>
class NativeRcsIrisPort {
	using Ticket=rcs_file::Ticket;
	using Event=rcs_file::Event;
public:
	NativeRcsIrisPort()=default;
	NativeRcsIrisPort(const NativeRcsIrisPort&)=delete;
	NativeRcsIrisPort& operator=(const NativeRcsIrisPort&)=delete;
	using Delay=void (*)(unsigned);
	const RcsFileProvider* reserve(Delay delay) {
		if (!delay || fDelay) return nullptr;
		fDelay=delay;
		fPort={this,
			[](void* c,uint64_t g) {
				Guard guard;
				const auto* p=self(c).target();
				return p && p->ready(p->cookie,g);
			},[](void* c,rcs_file::Device& d) {
				Guard guard;
				const auto* p=self(c).target();
				return p && p->identify(p->cookie,d);
			},[](void* c,rcs_file::Hardware& h) {
				Guard guard;
				const auto* p=self(c).target();
				return p && p->hardware(p->cookie,h);
			},[](void* c,const rcs_file::Job& j,Ticket& out) {
				Guard guard;
				const auto* p=self(c).target();
				// Arm first. The callback also takes Guard, so it cannot
				// reach the engine until submission has returned.
				if (!p || !self(c).arm()) return Event::Refused;
				return p->submit(p->cookie,j,out);
			},[](void* c,const Ticket& t,int64_t until,Ticket& out) {
				return self(c).observe(t,until,out);
			}};
		fPort.timestamp=[](void* c,uint64_t g,uint64_t& t) {
			Guard guard;
			const auto* p=self(c).target();
			return p && p->timestamp && p->timestamp(p->cookie,g,t);
		};
		fPort.resetStats=[](void* c,uint64_t g,uint32_t ctx,rcs_file::ResetCounts& stats) {
			Guard guard;
			const auto* p=self(c).target();
			return p && p->resetStats && p->resetStats(p->cookie,g,ctx,stats);
		};
		fPort.clockNs=[](void* c)->int64_t {
			Guard guard;
			const auto* p=self(c).target();
			return p ? p->clockNs(p->cookie):-1;
		};
		fPort.releaseCompleted=[](void* c,const Ticket& t) {
			Guard guard;
			const auto* p=self(c).target();
			return p && p->releaseCompleted(p->cookie,t);
		};
		// NativeRenderService::allowedRole already owns the display lock.
		fPort.allowClient=[](void* c,int32_t team,uint64_t e,uint32_t serial) {
			const auto* p=self(c).target();
			return p && p->allowClient(p->cookie,team,e,serial);
		};
		fTimestamp=fPort.timestamp;
		fResetStats=fPort.resetStats;
		return &fPort;
	}
	bool reserved(const RcsFileProvider* p) const {
		return fDelay && !fLost && !fTarget && p==&fPort;
	}
	// Called only under Guard after VFS release. A queued or ambiguous
	// callback may still refer to the current file. Retry from idle or
	// a later open, never detach underneath the worker.
	template<class Owner> bool unbindOwner(Owner& owner,uint64_t epoch,uint32_t serial) {
		return unbindOwner(owner,epoch,serial,[](const RcsIrisReturn&){});
	}
	template<class Owner,class Closed> bool unbindOwner(Owner& owner,uint64_t epoch,
		uint32_t serial,Closed closed) {
		if (!fTarget || fOwner!=&owner || fLost || fScheduled || fUncertain
			|| fTarget!=owner.provider() || !owner.disconnect(epoch,serial)) return false;
		fTarget=nullptr;
		fOwner=nullptr;
		fPump=nullptr;
		fPort.timestamp=fTimestamp;
		fPort.resetStats=fResetStats;
		closed(RcsIrisReturn(epoch,serial));
		return true;
	}
	bool scheduled() const { return fScheduled; } // under Guard
	// A failed post never entered submit. A late callback in that state
	// can only clear its wakeup flag. All other pending work must retire.
	bool withdraw() {
		if (fScheduled && !fUncertain) return false;
		fLost=true;
		return true;
	}
	// Call under Guard only AFTER delete_dpc_queue joined the dedicated
	// worker outside Guard. Never discard an active engine ticket.
	bool drained(void* queue) {
		if (!queue || queue!=fQueue.queue || (fScheduled && !fUncertain)) return false;
		fQueue={};
		fScheduled=fUncertain=false;
		fLost=true;
		return true;
	}
	template<class Owner> bool bindOwner(Owner& owner,RcsIrisPollQueue queue) {
		if (!queue.queue || !queue.post || !bind(owner.provider())) return false;
		fQueue=queue;
		fOwner=&owner;
		fPump=[](void* c){ return static_cast<Owner*>(c)->service(); };
		return true;
	}
	// Discovery alone permits no engine submission.
	bool bind(const RcsFileProvider* p) {
		if (!fDelay || fLost || fTarget || !hasIrisPoolOwner(p) || p->cookie==this || !p->clockNs)
			return false;
		// No file can pass allowClient before binding. Preserve the
		// distinction between unavailable probes and failed observations.
		if (!p->timestamp) fPort.timestamp=nullptr;
		if (!p->resetStats) fPort.resetStats=nullptr;
		fTarget=p;
		return true;
	}
private:
	static NativeRcsIrisPort& self(void* p){ return *static_cast<NativeRcsIrisPort*>(p); }
	const RcsFileProvider* target() const { return fLost ? nullptr:fTarget; }
	bool arm() {
		if (!fPump || fLost) return false;
		if (fScheduled) return true;
		fScheduled=true;
		if (fQueue.post(fQueue.queue,[](void* c){ self(c).pump(); },this)==0) return true;
		// A failed wakeup can leave a callback enqueued. The owner's
		// pinned queue outlives even that callback. No work was submitted.
		// Keep teardown blocked until the late callback has returned or
		// the publisher has synchronously drained its dedicated queue.
		fLost=fUncertain=true;
		return false;
	}
	void pump() {
		int64_t last=-1;
		for (;;) {
			{
				Guard guard;
				if (!fScheduled) return;
				if (fUncertain) {
					fScheduled=fUncertain=false;
					return;
				}
				// A concurrent file wait may have reported or released
				// the result. service() never consumes the file's event.
				const auto state=fPump(fOwner);
				if (state!=Event::Pending) {
					fScheduled=false;
					if (state==Event::Lost) fLost=true;
					else if (!fLost && fQueue.idle) fQueue.idle();
					return;
				}
				const auto now=fTarget->clockNs(fTarget->cookie);
				if (now<=last) {
					fScheduled=false;
					fLost=true;
					return;
				}
				last=now;
			}
			fDelay(50);
		}
	}
	Event observe(const Ticket& t,int64_t until,Ticket& out) {
		int64_t last=-1;
		for (;;) {
			unsigned wait=0;
			{
				Guard guard;
				const auto* p=target();
				if (!p) return fLost ? Event::Lost:Event::Refused;
				// Single nonblocking poll. The session, not this caller,
				// owns the original dispatch deadline and any eviction.
				const auto status=p->observe(p->cookie,t,0,out);
				if (status!=Event::Pending || until<=0) return status;
				const auto now=p->clockNs(p->cookie);
				if (now<=last) {
					fLost=true;
					return Event::Lost;
				}
				if (now>=until || until-now<1000) return Event::Pending;
				last=now;
				const auto left=(until-now)/1000;
				wait=left>50 ? 50:unsigned(left);
			}
			// A frame or the parent's service pump may now take Guard.
			// Keep the VFS file lock and pinned ticket, not the display lock.
			fDelay(wait);
		}
	}
	Delay fDelay=nullptr;
	RcsFileProvider fPort{};
	decltype(fPort.timestamp) fTimestamp=nullptr;
	decltype(fPort.resetStats) fResetStats=nullptr;
	const RcsFileProvider* fTarget=nullptr;
	RcsIrisPollQueue fQueue{};
	void* fOwner=nullptr;
	Event (*fPump)(void*)=nullptr;
	bool fLost=false,fScheduled=false,fUncertain=false;
};
}
#endif
#endif
