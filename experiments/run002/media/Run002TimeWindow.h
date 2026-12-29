// SPDX-License-Identifier: MIT
// Media Kit passes integer microseconds. Derive seek and display times
// independently from the original stream ticks before either is rounded.
#pragma once
#include <stdint.h>

namespace n150_media {
struct TimeWindow {
	int64_t floorUs,dueUs;
};

// AV_NOPTS_VALUE is INT64_MIN. Reserve it for missing timestamps in both
// outputs. Preroll packets and reordered DTS can precede the stream origin.
inline bool timeWindow(int64_t stamp,int64_t start,int num,int den,TimeWindow& out)
{
	if (stamp==INT64_MIN || num<=0 || den<=0) return false;
	const __int128 delta=__int128(stamp)-(start==INT64_MIN ? 0:start);
	// (2^64-1)*(2^31-1)*10^6 fits a signed 128-bit intermediate on x86_64.
	const __int128 scaled=delta*num*1000000;
	const __int128 us=scaled/den;
	const auto remainder=scaled%den;
	const auto lo=us-(remainder<0);
	const auto hi=us+(remainder>0);
	if (lo<=INT64_MIN || hi>INT64_MAX) return false;
	out={int64_t(lo),int64_t(hi)};
	return true;
}

// Media Kit uses the lower bound for cuts and the decoder reorders the
// upper bound with the picture. Keep the existing truncation rule for DTS.
inline bool packetTime(int64_t pts,int64_t dts,int64_t duration,int64_t start,
	int num,int den,TimeWindow& picture,int64_t& decodeUs,int64_t& durationUs)
{
	// FFmpeg uses zero for an unknown duration. Some demuxers also use
	// AV_NOPTS_VALUE. Neither means the packet itself should be dropped.
	if (duration==INT64_MIN) duration=0;
	TimeWindow p{},d{},span{};
	if (duration<0 || !timeWindow(duration,0,num,den,span)
		|| (dts!=INT64_MIN && !timeWindow(dts,start,num,den,d))
		|| (pts!=INT64_MIN && !timeWindow(pts,start,num,den,p))) return false;
	decodeUs=dts==INT64_MIN ? INT64_MIN:(d.floorUs<0 ? d.dueUs:d.floorUs);
	// The stock reader uses DTS only for media_header.start_time when
	// PTS is absent. Leave packet.pts unknown so the decoder can reorder.
	picture=pts==INT64_MIN ? TimeWindow{decodeUs,INT64_MIN}:p;
	durationUs=span.floorUs;
	return true;
}
}
