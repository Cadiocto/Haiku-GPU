// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_FRAME_SAMPLER_H
#define RENKU_N150_FRAME_SAMPLER_H

#include <algorithm>
#include <stdint.h>

namespace n150_render {

// Compositor thread only. Times are CPU-side microseconds. The thread can
// wake with no queued damage, or return without touching the framebuffer.
class FrameSampler {
public:
	enum class Wait { Retrace, Timeout, Other };
	struct Mode {
		uint32_t clockKHz;
		uint16_t hTotal,vTotal,width,height;
		bool interlaced;

		uint64_t interval() const
		{
			if (!clockKHz || interlaced || !width || !height
				|| hTotal<width || vTotal<height) return 0;
			return (uint64_t(hTotal)*vTotal*1000+clockKHz/2)/clockKHz;
		}
		bool same(const Mode& m) const
		{
			return clockKHz==m.clockKHz && hTotal==m.hTotal && vTotal==m.vTotal
				&& width==m.width && height==m.height && interlaced==m.interlaced;
		}
	};
	static constexpr unsigned batch=120;
	struct Report {
		uint64_t interval=0,work=0,wait=0;
		uint64_t wake50=0,wake95=0,wake99=0,wakeMax=0,gap95=0,damage95=0;
		unsigned retrace=0,timeout=0,other=0,over=0,gaps=0,damageCount=0;
	};

	bool record(Mode mode,int64_t firstDamage,int64_t wake,int64_t before,
		int64_t after,int64_t end,Wait wait,Report& out)
	{
		if (wake<0 || before<wake || after<before || end<after || firstDamage>end
			|| (fCount && wake<fLast)) {
			fCount=0;
			return false;
		}
		if (!fCount || !fMode.same(mode)) {
			fCount=0;
			fMode=mode;
			fStats={};
			fStats.interval=mode.interval();
		}
		auto& s=fStats;
		if (wait==Wait::Retrace) ++s.retrace;
		else if (wait==Wait::Timeout) ++s.timeout;
		else ++s.other;
		const uint64_t elapsed=end-wake,blocked=after-before;
		s.work+=elapsed-blocked;
		s.wait+=blocked;
		if (s.interval && elapsed-blocked>s.interval) ++s.over;
		if (fCount) {
			const uint64_t gap=end-fLast;
			fGaps[fCount-1]=gap;
			if (s.interval && gap>s.interval+s.interval/2) ++s.gaps;
		}
		fLast=end;
		if (firstDamage>=0) fDamage[s.damageCount++]=end-firstDamage;
		fWake[fCount++]=elapsed;
		if (fCount<batch) return false;
		std::sort(fWake,fWake+batch);
		std::sort(fGaps,fGaps+batch-1);
		std::sort(fDamage,fDamage+s.damageCount);
		s.wake50=fWake[59];
		s.wake95=fWake[113];
		s.wake99=fWake[118];
		s.wakeMax=fWake[119];
		s.gap95=fGaps[113];
		if (s.damageCount) s.damage95=fDamage[(s.damageCount*95+99)/100-1];
		out=s;
		fCount=0;
		return true;
	}
private:
	Mode fMode{};
	Report fStats{};
	unsigned fCount=0;
	int64_t fLast=0;
	uint64_t fWake[batch],fGaps[batch-1],fDamage[batch];
};
}
#endif
