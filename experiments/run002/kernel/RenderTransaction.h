// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_TRANSACTION_H
#define RENKU_RUN002_RENDER_TRANSACTION_H
#include <string.h>
#include "CopyJob.h"
#include "TransitionClock.h"
namespace n150_copy {
// A synchronously rejected cancellation may leave a prepared or published
// ticket pointing at its CPU destination. Keep that destination in the
// serialized resident service, independent of the file's surface lifetime.
// CopyJob consumes the source synchronously in prepareBlt. Only destination
// can be borrowed across submit/poll. Never place this object on kernel stack.
class RenderOutput {
public:
	template<class Request=BltRequest,class Run> JobStatus execute(const Request& blt,
		const void* source,void* destination,Run run)
	{
		if (fRetained) return JobStatus::Quarantine;
		const bool copy=needsSource(blt);
		const auto from=uintptr_t(source),to=uintptr_t(destination);
		if (!validBltRequest(blt) || !to || to>UINTPTR_MAX-kBacking
			|| (copy ? (!from || from>UINTPTR_MAX-kBacking
				|| (from<to ? to-from:from-to)<kBacking) : from!=0))
			return JobStatus::Blocked;
		fRetained=true;
		memcpy(fResult,destination,kBacking);
		const auto state=run(fResult);
		switch (state) {
			case JobStatus::Verified:
				memcpy(destination,fResult,kBacking);
				break;
			case JobStatus::Mismatch:
			case JobStatus::Blocked:
			case JobStatus::Busy:
			case JobStatus::StageFailed:
			case JobStatus::Cancelled:
			case JobStatus::Exhausted:
				break;
			case JobStatus::CleanupPending:
			case JobStatus::PublicationUncertain:
			case JobStatus::Quarantine:
				return state;
			default:
				return JobStatus::Quarantine;
		}
		clearAfterRetirement();
		return state;
	}

	void clearAfterRetirement()
	{
		memset(fResult,0,sizeof(fResult));
		fRetained=false;
	}
private:
	uint8_t fResult[kBacking]{};
	bool fRetained=false;
};

struct RenderTimes {
	uint64_t prepare=0,submit=0,poll=0,proof=0;
	bool submitted=false;
	unsigned polls=0,waits=0;
	uint64_t waitUs=0;
};
// Serialized render service only. The caller owns the client buffers up to
// this synchronous return. No transition can re-submit a published ticket.
template<class Owner,class Sample,class Stopping,class Wait,class Request=BltRequest>
JobStatus renderTransaction(Owner& owner,TransitionClock& clock,uint64_t client,
	const Request& blt,const void* source,void* destination,
	Sample sample,Stopping stopping,Wait wait,RenderTimes* times=nullptr)
{
	constexpr uint64_t budget=90000;
	const auto observe=[&]() {
		const int64_t tick=sample();
		return tick>0 && clock.observe(uint64_t(tick));
	};
	if (stopping() || !observe()) return JobStatus::Blocked;
	if (times) times->prepare=clock.last();
	const auto ready=owner.prepareBlt(client,blt,source,destination);
	switch (ready) {
		case JobStatus::Ready: break;
		case JobStatus::Blocked:
		case JobStatus::Busy:
		case JobStatus::StageFailed:
		case JobStatus::Exhausted:
		case JobStatus::CleanupPending: return ready;
		default: return JobStatus::Quarantine;
	}
	const auto cancelPrepared=[&]() {
		const auto rc=owner.cancel(client);
		return rc==JobStatus::Cancelled ? rc : JobStatus::Quarantine;
	};
	if (!observe() || clock.last()>uint64_t(INT64_MAX)-budget || stopping())
		return cancelPrepared();
	const uint64_t start=clock.last(),deadline=start+budget;
	if (times) times->submit=start;
	const auto submitted=owner.submit(client,deadline,start);
	if (submitted==JobStatus::Busy || submitted==JobStatus::Blocked)
		return cancelPrepared();
	switch (submitted) {
		case JobStatus::Submitted: if (times) times->submitted=true; break;
		case JobStatus::Cancelled:
		case JobStatus::PublicationUncertain:
		case JobStatus::CleanupPending: return submitted;
		default: return JobStatus::Quarantine;
	}

	// After LOAD the client can go away while private DMA remains held.
	// close(client) on a published job detaches its output pointer. It
	// cannot cancel the hardware job or release unretired storage.
	const auto retain=[&]() {
		(void)owner.cancel(client);
		return JobStatus::Quarantine;
	};
	Check evidence{Result::BadInput,0,0};
	for (unsigned i=0;i<1000;++i) {
		if (stopping() || !observe() || clock.last()>=deadline) return retain();
		const uint64_t entry=clock.last();
		if (times && !i) times->poll=entry;
		if (times) ++times->polls;
		const auto state=owner.poll(evidence,&entry);
		if (state==JobStatus::Busy || state==JobStatus::Pending) {
			if (i!=999) {
				if (times) ++times->waits;
#ifdef __HAIKU__
				const auto began=times ? system_time() : 0;
#endif
				wait();
#ifdef __HAIKU__
				if (times) times->waitUs+=system_time()-began;
#endif
			}
			continue;
		}
		if (state==JobStatus::Verified || state==JobStatus::Mismatch) {
			const auto proof=owner.proofClock();
			if (proof<=start || proof>=deadline || !clock.observe(proof)
				|| !observe() || stopping()) return JobStatus::Quarantine;
			if (times) times->proof=proof;
			return state;
		}
		if (state==JobStatus::CleanupPending) return state;
		return retain();
	}
	return retain();
}
}
#endif
