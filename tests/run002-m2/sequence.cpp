// SPDX-License-Identifier: MIT
// Counter-only Linux test of the unmodified BcsLifetime public API.
// A positive synthetic drain deliberately exercises otherwise unreachable
// 32-bit boundaries. The native drain is tested separately by --long.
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
	for (uint64_t count=0;count<UINT32_MAX-3u;++count) {
		const uint32_t tag=count%kBcsMaxTag+1;
		if (count && tag==1) {
			assert(life.prepareChecked(t)==S::Exhausted);
			uint64_t stale=last-1;
			assert(!life.renewTags(&stale,drained));
			if (!renewals) {
				assert(!life.renewTags(&life,[](void* p,uint64_t) {
					auto& owner=*static_cast<BcsLifetime*>(p);
					BcsLifetime::Ticket none{};
					assert(owner.prepareChecked(none)==S::Busy);
					assert(!owner.renewTags(nullptr,[](void*,uint64_t){ return true; }));
					return false;
				}));
			}
			assert(life.renewTags(&last,drained));
			assert(!life.renewTags(&last,drained));
			++renewals;
		}
		assert(life.prepareChecked(t)==S::Ready);
		if (!count) first=t;
		// Independent skip list: sequence poison, then the two
		// sequences whose products poison either evidence word.
		++last;
		if (last==kPoison || last==0x5c46d14du || last==0x8f6c722au) ++last;
		assert(t.series==renewals+1);
		const uint32_t nonce=t.sequence*0x9e3779b9u;
		assert(nonce && nonce!=kPoison && ~nonce!=kPoison);
		assert(t.tag==tag && t.generation==last && t.sequence==last);
		if (count && tag==1) {
			auto stale=t;
			--stale.series;
			assert(!life.publish(stale) && !life.cancelBeforePublish(stale));
		}
		assert(life.publish(t));
		if (count && tag==1) assert(!life.retire(first,true,true,true,true));
		assert(life.retire(t,true,true,true,true));
	}
	assert(last==UINT32_MAX && t.sequence==last && t.generation==last);
	assert(life.prepareChecked(t)==S::Exhausted && !life.renewTags(&last,drained));
	assert(!life.prepare(t) && life.state()==BcsLifetime::Idle);
	printf("PASS counter model only, terminal=%u three sentinel collisions skipped, synthetic drains=%u, no wrap\n",
		t.sequence,renewals);
}
