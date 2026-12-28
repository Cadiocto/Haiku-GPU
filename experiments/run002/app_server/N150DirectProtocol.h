// SPDX-License-Identifier: MIT
#pragma once
#include "Run002StreamWire.h"
#include "N150DirectSlot.h"
#include <string.h>

namespace n150_direct {
// One private stream per socket. Seek closes the old worker and starts
// another one. Neither a VA ID nor a texture name is a transferable handle.
constexpr uint32_t version=0x18415602;
constexpr uint32_t present=6,discard=7;
struct Track {
	uint32_t matrix,range,primaries,trc,chroma,reserved;
	bool valid() const {
		return !reserved && matrix<AVCOL_SPC_NB && range<AVCOL_RANGE_NB
			&& primaries<AVCOL_PRI_NB && trc<AVCOL_TRC_NB && chroma<AVCHROMA_LOC_NB;
	}
};
static_assert(sizeof(Track)==24,"local track ABI");

// Preserve the original four-byte codec tag and its terminating zero.
// B_CODEC_TYPE_INFO has 48 bytes. Copy by value to avoid alignment issues.
template<size_t N>
inline void remember(unsigned char (&data)[N],const AVCodecParameters& p)
{
	static_assert(N>=8+sizeof(Track),"media_format metadata");
	const Track t{uint32_t(p.color_space),uint32_t(p.color_range),uint32_t(p.color_primaries),
		uint32_t(p.color_trc),uint32_t(p.chroma_location),version};
	memcpy(data+8,&t,sizeof(t));
}
template<size_t N>
inline void restore(const unsigned char (&data)[N],AVCodecContext& context)
{
	static_assert(N>=8+sizeof(Track),"media_format metadata");
	Track t{};
	memcpy(&t,data+8,sizeof(t));
	if (t.reserved!=version) return;
	t.reserved=0;
	if (!t.valid()) return;
	context.colorspace=AVColorSpace(t.matrix);
	context.color_range=AVColorRange(t.range);
	context.color_primaries=AVColorPrimaries(t.primaries);
	context.color_trc=AVColorTransferCharacteristic(t.trc);
	context.chroma_sample_location=AVChromaLocation(t.chroma);
}
}
