// SPDX-License-Identifier: MIT
// Counter-only Linux test of the unmodified BcsLifetime public API.
// A positive synthetic drain deliberately exercises otherwise unreachable
// 32-bit boundaries. Production service owners never renew a hardware tag.
#include "BcsRing.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;

int main()
{
	BcsLifetime life;
	BcsLifetime::Ticket t{},first{};
	using S=BcsLifetime::PrepareStatus;
	uint64_t last=0;
	uint32_t renewals=0;
	auto drained=[](void* token,uint64_t generation) {
		return generation && generation==*static_cast<uint64_t*>(token);
	};
	for (uint64_t count=0;count<UINT32_MAX-1u;++count) {
		const uint32_t tag=count%kBcsMaxTag+1;
		if (count && tag==1) {
			assert(life.prepareChecked(t)==S::Exhausted);
			uint64_t stale=last-1;
			assert(!life.renewTags(&stale,drained));
			assert(life.renewTags(&last,drained));
			++renewals;
		}
		assert(life.prepareChecked(t)==S::Ready);
		if (!count) first=t;
		last=count+(count+1>=kPoison ? 2:1);
		assert(t.tag==tag && t.generation==last && t.sequence==last);
		assert(life.publish(t));
		if (count && tag==1) assert(!life.retire(first,true,true,true,true));
		assert(life.retire(t,true,true,true,true));
	}
	assert(last==UINT32_MAX && t.sequence==last && t.generation==last);
	assert(life.prepareChecked(t)==S::Exhausted && !life.renewTags(&last,drained));
	assert(!life.prepare(t) && life.state()==BcsLifetime::Idle);
	printf("PASS counter model only, terminal=%u sentinel skipped, synthetic drains=%u, no wrap\n",
		t.sequence,renewals);
}
