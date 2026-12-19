// SPDX-License-Identifier: MIT
#include "../experiments/run002/GgttPlan.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;
int main()
{
	bool slots[16];
	for (bool& slot : slots) slot = true;
	slots[0] = false; slots[11] = false;
	const GgttSpan window{0x800000, 16 * 4096};
	const GgttSpan scanout{0x805800, 8192};
	const GgttSpan deny{0x809123, 32};
	GgttPlan plan{};
	assert(planGgtt(window, scanout, &deny, 1, slots, 16, plan));
	assert(plan.context.offset == 0x801000 && plan.context.bytes == 16384);
	assert(plan.ring.offset == 0x808000 && plan.hwsp.offset == 0x80a000
		&& plan.evidence.offset == 0x80c000);
	uint32_t ring[kRingWords]{};
	RingTails tails{};
	assert(packBcsRing({plan.ring.offset, plan.hwsp.offset, plan.evidence.offset,
		plan.context.offset, 1, 2}, ring, kRingWords, tails));
	for (bool& slot : slots) slot = false;
	assert(!planGgtt(window, scanout, &deny, 1, slots, 16, plan));
	assert(plan.context.offset == 0x801000);
	assert(!planGgtt({0xfffff000, 16 * 4096}, scanout, &deny, 1, slots, 16, plan));
	puts("PASS: fenced GGTT slot planning and staged-ring integration");
}
