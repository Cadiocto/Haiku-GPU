// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_PARK_LEASE_H
#define RENKU_RUN002_NATIVE_VCS_PARK_LEASE_H
#include <stdint.h>

namespace n150_media {
// The 11-bit CSB identity and the two 32-bit HWSP completion words
// have distinct lifetimes. Series zero retains the legacy standalone
// queue. Subsequent series require a gap-free service continuation.
struct VcsTag {
	static constexpr uint32_t limit=2046;
	static constexpr uint32_t lastSerial=UINT32_MAX-1; // reserve poison
	static constexpr unsigned series(uint64_t serial) {
		return serial && serial<=lastSerial ? unsigned((serial-1)/limit):UINT32_MAX;
	}
	static constexpr unsigned id(uint64_t serial) {
		return serial && serial<=lastSerial ? unsigned((serial-1)%limit)+1:0;
	}
	static constexpr bool matches(uint64_t serial,unsigned tag,unsigned turn) {
		return tag && tag==id(serial) && turn==series(serial);
	}
};
// Published only after detach or suspension, STOP, empty ELSQ, disabled ring, restored
// cursor and HWSP, and return of the six GGTT entries. Private to the
// kernel owner of this epoch. No receipt is needed before the first LOAD.
struct VcsParkReturn {
	uint64_t epoch;
	uint32_t start,tail,status;
	// Peer v2 requires the ordered VCS batch serial and the CSB tag
	// on every post-LOAD handoff, including a one-shot IDR.
	uint64_t serial=0;
	uint32_t id=0,series=0;
	bool sequential() const { return VcsTag::matches(serial,id,series); }
	bool same(const VcsParkReturn& p) const
	{
		return epoch==p.epoch && start==p.start && tail==p.tail && status==p.status
			&& serial==p.serial && id==p.id && series==p.series;
	}
	bool newer(const VcsParkReturn& p) const
	{
		return valid(p.epoch) && p.valid(epoch) && start==p.start && tail==p.tail
			&& serial>p.serial && ((series || p.series)
				? (sequential() && p.sequential() && series>=p.series)
				: (id>p.id && serial-p.serial>=id-p.id));
	}
	bool valid(uint64_t e) const
	{
		constexpr uint32_t busy=(1u<<30)|(1u<<7)|(15u<<1)|(15u<<17);
		return e && e==epoch && serial && id && id<=VcsTag::limit
			&& (!series || sequential()) && start>=8*0x200000 && start<511*0x200000
			&& !(start&4095) && (start&0x1fffff)<=0x200000-7*4096 && tail==176
			&& !(status&busy) && (status&1)
			&& (!(status&(3u<<14)) || (!(status&(3u<<12)) && (status&(1u<<15))));
	}
};

// Retained exclusive desktop epoch. cookie owns the existing VD0 UC page,
// media power and STOP of every peer, including BCS0. domain identifies
// the exact NativeTranslatedDma that sealed the display and VCS pages.
// held checks VD0 forcewake, GuC exclusion, qualified MOCS3/AUX policy,
// faults, peer STOP and epoch. Do not require VD0 STOP while it executes.
// No page unmap or power release until NativeVcsPark::stop succeeds.
class VcsContinuation;
struct VcsParkLease {
	void* cookie;
	void* domain;
	uint64_t epoch;
	volatile uint32_t* vd0;
	bool (*held)(void*,uint64_t);
	bool (*enter)(void*,uint64_t);
	bool (*leave)(void*,uint64_t);
	int64_t (*clockUs)(void*);
	void (*pauseUs)(void*,unsigned);
	// A fixed IDR remains single-shot. Only the retained display owner
	// may request sequential, independently evicted roots in one pause.
	bool prediction=false;
	VcsContinuation* continuation=nullptr;
};
}
#endif
