// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_TRANSITION_CLOCK_H
#define RENKU_RUN002_TRANSITION_CLOCK_H
#include <stdint.h>
namespace n150_copy {
// One platform instance, one serialized boot transaction. This is a lower
// bound, not a time source. A refused sample never erases a known bound.
// The platform owns this object until its final reference is released.
class TransitionClock {
public:
	bool observe(uint64_t now)
	{
		if (!now || now>uint64_t(INT64_MAX) || now<fLast) return false;
		fLast=now;
		return true;
	}
	uint64_t last() const { return fLast; }
private:
	uint64_t fLast=0;
};
static_assert(sizeof(TransitionClock)==8);
}
#endif
