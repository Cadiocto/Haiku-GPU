// SPDX-License-Identifier: MIT
#pragma once
#include "Run002StreamWire.h"
#include "N150DirectSlot.h"
#include <string.h>
#include <stdio.h>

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
// Player-local choices. These values never travel over the Direct ABI.
// A copyback worker acquires VD0 only, without an EGL/GL peer. Media Kit
// receives actual NV12/P010 planes with a v3 completion record.
constexpr uint32_t copyHighIp=0x18495003,copyHcpIp=0x18495004;
// Automatic selection still compares every byte of the included corpus.
// An explicit prequalified track must select one measured bit depth.
// Neither mode is allowed on the GL claim or on an ordinary v1 socket.
constexpr uint32_t copyVp9_8=0x18495005,copyVp9_10=0x18495006;
inline bool copyConnection(uint32_t mode)
{
	return mode==copyHighIp || mode==copyHcpIp || mode==copyVp9_8 || mode==copyVp9_10;
}
// Separate single-file measurement. No automatic selection, no software
// substitution, and no controller opens except the one measured worker.
inline bool vldMinute(const char* mode)
{
	return mode && !strcmp(mode,"renku-ip-minute");
}
inline uint32_t requestedConnection(const char* mode)
{
	if (vldMinute(mode)) return copyHighIp;
	if (mode && !strcmp(mode,"renku-ip-copy")) return copyHighIp;
	if (mode && !strcmp(mode,"renku-hcp-copy")) return copyHcpIp;
	if (mode && !strcmp(mode,"renku-vp9-8-copy")) return copyVp9_8;
	if (mode && !strcmp(mode,"renku-vp9-10-copy")) return copyVp9_10;
	if (mode && !strcmp(mode,"renku-ip")) return trustedHighIp;
	if (mode && !strcmp(mode,"renku-hcp")) return trustedHcpIp;
	return 0;
}
inline bool matchesCodec(uint32_t connection,unsigned codec)
{
	return !connection || ((connection==trustedHighIp || connection==copyHighIp) && codec==1)
		|| ((connection==trustedHcpIp || connection==copyHcpIp) && codec==2)
		|| ((connection==copyVp9_8 || connection==copyVp9_10) && codec==4);
}
inline bool hcpMetadata(const AVCodecParameters& p)
{
	return p.codec_id==AV_CODEC_ID_HEVC && p.video_delay==0
		&& p.field_order==AV_FIELD_PROGRESSIVE && n150_stream::sizeOk(p.width,p.height)
		&& p.width<=3840 && p.height<=2160
		&& ((p.profile==AV_PROFILE_HEVC_MAIN && p.format==AV_PIX_FMT_YUV420P)
			|| (p.profile==AV_PROFILE_HEVC_MAIN_10 && p.format==AV_PIX_FMT_YUV420P10LE));
}
inline uint32_t vp9Copy(const AVCodecParameters& p)
{
	// The shipped Matroska files have no field-order element. Interlaced
	// metadata must still be rejected. Match every file byte below.
	if (p.codec_id!=AV_CODEC_ID_VP9 || p.video_delay
		|| !n150_stream::vp9CopySize(p.width,p.height)
		|| (p.field_order!=AV_FIELD_PROGRESSIVE && p.field_order!=AV_FIELD_UNKNOWN)) return 0;
	if (p.profile==AV_PROFILE_VP9_0 && p.format==AV_PIX_FMT_YUV420P) return copyVp9_8;
	if (p.profile==AV_PROFILE_VP9_2 && p.format==AV_PIX_FMT_YUV420P10LE) return copyVp9_10;
	return 0;
}
// No arbitrary track is promoted based on its metadata.
// For automatic playback compare the whole seekable stream against the
// installed, build-verified corpus. ReadAt preserves the demuxer's cursor.
// This selects a decoder only. All fd, SPS and per-picture checks remain.
template<class ReadAt>
inline uint32_t includedMovie(const AVCodecParameters& p,int64_t bytes,ReadAt readAt)
{
	if (p.width!=256 || p.height!=144 || bytes<=0 || bytes>262144) return 0;
	const auto vp9=vp9Copy(p);
	const bool avc=ipMetadata(p);
	if (!vp9 && !avc && !hcpMetadata(p)) return 0;
	const char* name=vp9==copyVp9_8 ? "/boot/system/data/n150-test/vp9-8.mkv"
		:vp9==copyVp9_10 ? "/boot/system/data/n150-test/vp9-10.mkv"
		:avc ? "/boot/system/data/n150-test/h264-ip.mkv"
		:p.profile==AV_PROFILE_HEVC_MAIN ? "/boot/system/data/n150-test/hevc-main.mkv"
		:"/boot/system/data/n150-test/hevc-main10.mkv";
	FILE* fp=fopen(name,"rb");
	if (!fp) return 0;
	unsigned char source[1024],reference[1024];
	bool ok=true;
	for (size_t pos=0;ok && pos<size_t(bytes);) {
		const auto left=size_t(bytes)-pos,n=left>sizeof(source) ? sizeof(source):left;
		ok=fread(reference,1,n,fp)==n && readAt(pos,source,n)==int64_t(n)
			&& !memcmp(reference,source,n);
		pos+=n;
	}
	ok=ok && fgetc(fp)==EOF && !ferror(fp);
	if (fclose(fp) || !ok) return 0;
	return vp9 ? vp9:avc ? copyHighIp:copyHcpIp;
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

template<size_t N>
inline uint32_t playbackConnection(const char* mode,bool tagged,const unsigned char (&data)[N])
{
	static_assert(N>=8+sizeof(Track),"media_format metadata");
	if (tagged && mode && !strcmp(mode,"auto-direct")) {
		Track t{};
		memcpy(&t,data+8,sizeof(t));
		return copyConnection(t.reserved) ? t.reserved:0;
	}
	return requestedConnection(mode);
}

// Preserve the original four-byte codec tag and its terminating zero.
// B_CODEC_TYPE_INFO has 48 bytes. Copy by value to avoid alignment issues.
template<size_t N>
inline void remember(unsigned char (&data)[N],const AVCodecParameters& p,uint32_t requested=0)
{
	static_assert(N>=8+sizeof(Track),"media_format metadata");
	const Track t{uint32_t(p.color_space),uint32_t(p.color_range),uint32_t(p.color_primaries),
		uint32_t(p.color_trc),uint32_t(p.chroma_location),
		(requested==trustedHighIp || requested==copyHighIp) && ipMetadata(p) ? requested:
		(requested==trustedHcpIp || requested==copyHcpIp) && hcpMetadata(p) ? requested:
		requested && requested==vp9Copy(p) ? requested:version};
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
