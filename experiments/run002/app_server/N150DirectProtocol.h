// SPDX-License-Identifier: MIT
#pragma once
#include "Run002StreamWire.h"
#include "N150DirectSlot.h"
#include <string.h>

namespace n150_direct {
// One private stream per socket. Seek closes the old worker and starts
// another one. Neither a VA ID nor a texture name is a transferable handle.
constexpr uint32_t version=0x18415602;
// Only a caller that has independently restricted the source to AVC High
// I/P may request this connection. The metadata is a negative filter, not
// evidence that arbitrary High content satisfies the reference constraints.
constexpr uint32_t trustedHighIp=0x18495001;
inline bool ipMetadata(const AVCodecParameters& p)
{
	return p.codec_id==AV_CODEC_ID_H264 && p.profile==AV_PROFILE_H264_HIGH
		&& p.format==AV_PIX_FMT_YUV420P && p.video_delay==0
		&& p.field_order==AV_FIELD_PROGRESSIVE && n150_stream::sizeOk(p.width,p.height)
		&& p.width<=1920 && p.height<=1088;
}
// Explicitly prequalified HEVC I/P only. Metadata cannot prove the
// reference, tile, slice or weighting restrictions enforced downstream.
constexpr uint32_t trustedHcpIp=0x18495002;
inline uint32_t requestedConnection(const char* mode)
{
	if (mode && !strcmp(mode,"renku-ip")) return trustedHighIp;
	if (mode && !strcmp(mode,"renku-hcp")) return trustedHcpIp;
	return 0;
}
inline bool matchesCodec(uint32_t connection,unsigned codec)
{
	return !connection || (connection==trustedHighIp && codec==1)
		|| (connection==trustedHcpIp && codec==2);
}
inline bool hcpMetadata(const AVCodecParameters& p)
{
	return p.codec_id==AV_CODEC_ID_HEVC && p.video_delay==0
		&& p.field_order==AV_FIELD_PROGRESSIVE && n150_stream::sizeOk(p.width,p.height)
		&& p.width<=3840 && p.height<=2160
		&& ((p.profile==AV_PROFILE_HEVC_MAIN && p.format==AV_PIX_FMT_YUV420P)
			|| (p.profile==AV_PROFILE_HEVC_MAIN_10 && p.format==AV_PIX_FMT_YUV420P10LE));
}
constexpr uint32_t present=6,discard=7;
struct Track {
	uint32_t matrix,range,primaries,trc,chroma,reserved;
	bool valid() const {
		return (!reserved || reserved==trustedHighIp || reserved==trustedHcpIp) && matrix<AVCOL_SPC_NB && range<AVCOL_RANGE_NB
			&& primaries<AVCOL_PRI_NB && trc<AVCOL_TRC_NB && chroma<AVCHROMA_LOC_NB;
	}
};
static_assert(sizeof(Track)==24,"local track ABI");

// Preserve the original four-byte codec tag and its terminating zero.
// B_CODEC_TYPE_INFO has 48 bytes. Copy by value to avoid alignment issues.
template<size_t N>
inline void remember(unsigned char (&data)[N],const AVCodecParameters& p,uint32_t requested=0)
{
	static_assert(N>=8+sizeof(Track),"media_format metadata");
	const Track t{uint32_t(p.color_space),uint32_t(p.color_range),uint32_t(p.color_primaries),
		uint32_t(p.color_trc),uint32_t(p.chroma_location),
		requested==trustedHighIp && ipMetadata(p) ? trustedHighIp:
		requested==trustedHcpIp && hcpMetadata(p) ? trustedHcpIp:version};
	memcpy(data+8,&t,sizeof(t));
}
template<size_t N>
inline bool restore(const unsigned char (&data)[N],AVCodecContext& context,uint32_t requested=0)
{
	static_assert(N>=8+sizeof(Track),"media_format metadata");
	Track t{};
	memcpy(&t,data+8,sizeof(t));
	if (t.reserved!=(requested ? requested:version)
		|| !matchesCodec(requested,n150_stream::codecBit(context.codec_id))) return false;
	t.reserved=0;
	if (!t.valid()) return false;
	context.colorspace=AVColorSpace(t.matrix);
	context.color_range=AVColorRange(t.range);
	context.color_primaries=AVColorPrimaries(t.primaries);
	context.color_trc=AVColorTransferCharacteristic(t.trc);
	context.chroma_sample_location=AVChromaLocation(t.chroma);
	return true;
}
}
