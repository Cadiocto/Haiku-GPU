// SPDX-License-Identifier: MIT
#pragma once
#include <chrono>
#include <cstdint>
#include "RenderAbi.h"

namespace m2meter {
using Clock=std::chrono::steady_clock;
inline uint64_t nanos(Clock::duration d)
{
	return std::chrono::duration_cast<std::chrono::nanoseconds>(d).count();
}
struct Measurement {
	uint64_t controls=0,blits=0,upload=0,download=0,ioctlNs=0,blitNs=0;
};
inline Measurement total{};
struct Sample {
	bool blit;
	Clock::time_point start;
	explicit Sample(const n150_render_command& c)
		:blit(c.operation==N150_RENDER_COPY || c.operation==N150_RENDER_FILL),
		start(Clock::now())
	{
		++total.controls;
		if (c.operation==N150_RENDER_READ) total.download+=c.size;
		if (c.operation==N150_RENDER_WRITE) total.upload+=c.size;
		if (blit) ++total.blits;
	}
	~Sample()
	{
		const auto ns=nanos(Clock::now()-start);
		total.ioctlNs+=ns;
		if (blit) total.blitNs+=ns;
	}
};
}
