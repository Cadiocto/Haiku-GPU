// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_FRAME_RING_H
#define RENKU_RUN002_FRAME_RING_H
#include "BcsRing.h"
#include "LargeBlt.h"

namespace n150_copy {
// One serialized owner, one inactive ring. The immutable source is a complete
// snapshot. Commands in a list have disjoint writes. Each subsequent list
// must name the last retired sequence. This object owns no HW resources.
struct FrameKey {
	uint64_t epoch;
	BcsLifetime::Ticket ticket;
};
struct FrameObservation {
	FrameKey key;
	uint32_t sequence,nonce,inverse;
	bool switchedAway,idle,visible,clean;
};

class FrameRing {
public:
	FrameRing() = default;
	FrameRing(const FrameRing&) = delete;
	FrameRing& operator=(const FrameRing&) = delete;
	// Bind once per platform owner. Input GGTT offsets must be checked
	// against that owner's active reservation by the caller.
	bool bind(uint64_t epoch,RingInput ggtt);
	// The driver supplies a private kernel copy of list and the retained
	// ring page. Never supply a user/chip pointer, or overlapping inputs.
	bool stage(uint64_t epoch,uint32_t after,const FrameList& list,uint32_t* ring,
		size_t words,RingTails& tails,FrameKey& key);
	bool cancel(FrameKey key);
	bool publish(FrameKey key);
	bool observe(const FrameObservation& proof);
	bool uncertain(FrameKey key);
	bool renew(uint64_t epoch,void* cookie,bool (*proveDrained)(void*,uint64_t));
	BcsLifetime::State state() const { return fLifetime.state(); }
	uint32_t completed() const { return fCompleted; }

private:
	bool matches(FrameKey key) const;
	uint64_t fEpoch=0;
	uint32_t fCompleted=0;
	RingInput fInput{};
	BcsLifetime::Ticket fActive{};
	BcsLifetime fLifetime;
};
}
#endif
