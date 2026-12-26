// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_TRANSACTION_H
#define RENKU_RUN002_RENDER_TRANSACTION_H
#include "CopyJob.h"
#include "TransitionClock.h"
namespace n150_copy {
// Serialized render service only. The caller owns the client buffers up to
// this synchronous return. No transition can re-submit a published ticket.
template<class Owner,class Sample,class Stopping,class Wait>
JobStatus renderTransaction(Owner& owner,TransitionClock& clock,uint64_t client,
	const BltRequest& blt,const void* source,void* destination,
	Sample sample,Stopping stopping,Wait wait)
{
	constexpr uint64_t budget=90000;
	const auto observe=[&]() {
		const int64_t tick=sample();
		return tick>0 && clock.observe(uint64_t(tick));
	};
	if (stopping() || !observe()) return JobStatus::Blocked;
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
	const auto submitted=owner.submit(client,deadline,start);
	if (submitted==JobStatus::Busy || submitted==JobStatus::Blocked)
		return cancelPrepared();
	switch (submitted) {
		case JobStatus::Submitted: break;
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
		const auto state=owner.poll(evidence,&entry);
		if (state==JobStatus::Busy || state==JobStatus::Pending) {
			if (i!=999) wait();
			continue;
		}
		if (state==JobStatus::Verified || state==JobStatus::Mismatch) {
			const auto proof=owner.proofClock();
			if (proof<=start || proof>=deadline || !clock.observe(proof)
				|| !observe() || stopping()) return JobStatus::Quarantine;
			return state;
		}
		if (state==JobStatus::CleanupPending) return state;
		return retain();
	}
	return retain();
}
}
#endif
