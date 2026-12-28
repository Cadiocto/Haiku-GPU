// SPDX-License-Identifier: MIT
#include "N150FrameSampler.h"
#include <cassert>
#include <cstdio>
using Sampler=n150_render::FrameSampler;
int main()
{
	const Sampler::Mode slow{123750,2200,1125,1920,1080,false};
	const Sampler::Mode fast{148500,2200,1125,1920,1080,false};
	assert(slow.interval()==20000 && fast.interval()==16667);
	auto unavailable=fast;
	unavailable.interlaced=true;
	assert(!unavailable.interval() && !Sampler::Mode{}.interval());
	Sampler s;
	Sampler::Report r{};
	using Wait=Sampler::Wait;
	assert(!s.record(fast,0,1,2,3,7,Wait::Retrace,r));
	assert(!s.record(fast,0,6,7,9,10,Wait::Timeout,r)); // backward edge
	assert(!s.record(fast,0,10,12,11,15,Wait::Timeout,r));
	assert(!s.record(fast,0,17,18,18,19,Wait::Retrace,r));
	int64_t now=20;
	for (auto mode:{slow,unavailable}) {
		for (unsigned i=1;i<=120;++i) {
			const int64_t end=now+i*400;
			const auto wait=i<=40 ? Wait::Retrace:i<=80 ? Wait::Timeout:Wait::Other;
			const bool ready=s.record(mode,i&1 ? now-10:-1,now,now+3,now+103,end,wait,r);
			assert(ready==(i==120));
			now=end+100;
		}
		assert(r.interval==mode.interval() && r.retrace==40 && r.timeout==40 && r.other==40);
		assert(r.wake50==24000 && r.wake95==45600 && r.wake99==47600 && r.wakeMax==48000);
		assert(r.wait==12000 && r.work==2892000 && r.gap95==46100);
		assert(r.damageCount==60 && r.damage95==45210);
		assert(r.over==(mode.interlaced ? 0u:70u) && r.gaps==(mode.interlaced ? 0u:46u));
	}
	puts("PASS TL16 compositor 50/60 Hz and unknown, clock and mode reset, timeout separate, "
		"120-batch percentiles, CPU damage to return only");
}
