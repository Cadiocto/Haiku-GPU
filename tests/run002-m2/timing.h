// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
struct Timing {
	using Clock=std::chrono::steady_clock;
	unsigned calls=0,blts=0,failed=0;
	uint64_t reads=0,writes=0;
	uint64_t samples[2048]{};
	static uint64_t now() {
		return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
			Clock::now().time_since_epoch()).count());
	}
	void print() {
		printf("M2 ioctl=%u upload=%llu download=%llu attempted=%u failed=%u\n",calls,
			(unsigned long long)writes,(unsigned long long)reads,blts+failed,failed);
		if (blts<4) return;
		std::sort(samples+1,samples+blts);
		const auto p=[&](unsigned q) {
			return (unsigned long long)samples[((blts-1)*q+99)/100];
		};
		uint64_t overhead[10001]{};
		for (auto& t:overhead) {
			const auto a=now();
			t=now()-a;
		}
		std::sort(overhead,overhead+10001);
		printf("M2 Linux wall ns, successes only, model, synchronous ioctl incl CPU device simulation. "
			"clock_pair_p50=%llu cold=%llu repeated=%u p50=%llu p95=%llu p99=%llu max=%llu\n",
			(unsigned long long)overhead[5000],(unsigned long long)samples[0],blts-1,p(50),p(95),p(99),p(100));
	}
};
