// SPDX-License-Identifier: MIT
#pragma once
#include <chrono>
#include <cstdint>
using Timer=std::chrono::steady_clock;
inline int64_t elapsed(Timer::time_point start) {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(Timer::now()-start).count();
}
struct Model {
	bool open=false,drop=false,audit=false,gap=false;
	unsigned opens=0,closes=0,sequence=0,transfers=0,blits=0;
	int64_t ioctlNs=0,upload=0,download=0;
#ifdef PAIR_CLOCK
	int64_t ioctlCpuNs=0;
#endif
	unsigned gapFromEnd=0;
};
extern Model model;
