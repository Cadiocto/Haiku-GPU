// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VIDEO_CONVERT_H
#define RENKU_RUN002_VIDEO_CONVERT_H

#include "Run002CpuFrame.h"
#include "Run002YuvDisplay.h"

namespace n150_media {

enum class Conversion { Complete, UseScaler, Invalid };

// A plane upload and a Media Kit copy must interpret the same tags alike.
inline bool describeSdr(const AVFrame& frame,SdrMatrix& matrix,bool allowFullRange)
{
	if ((frame.color_range!=AVCOL_RANGE_MPEG
			&& !(allowFullRange && frame.color_range==AVCOL_RANGE_JPEG))
		|| (frame.format==AV_PIX_FMT_YUVJ420P && frame.color_range!=AVCOL_RANGE_JPEG)
		|| (frame.chroma_location!=AVCHROMA_LOC_UNSPECIFIED
			&& frame.chroma_location!=AVCHROMA_LOC_CENTER && frame.chroma_location!=AVCHROMA_LOC_LEFT))
		return false;
	// Matrix and quantization range describe this YCbCr-to-R'G'B' step.
	// Missing transfer/primaries do not invalidate an explicit SDR matrix.
	// A default swscale context may otherwise apply 601 to tagged 709.
	// Do not infer a missing matrix, convert primaries or tone-map HDR.
	const auto transfer=frame.color_trc;
	const auto primaries=frame.color_primaries;
	const bool standard=transfer==AVCOL_TRC_BT709 || transfer==AVCOL_TRC_UNSPECIFIED;
	const bool unspecified=primaries==AVCOL_PRI_UNSPECIFIED;
	if (frame.colorspace==AVCOL_SPC_BT709 && standard
		&& (unspecified || primaries==AVCOL_PRI_BT709)) {
		matrix=SdrMatrix::Limited709;
	} else if ((frame.colorspace==AVCOL_SPC_BT470BG || frame.colorspace==AVCOL_SPC_SMPTE170M)
		&& (standard || transfer==AVCOL_TRC_SMPTE170M)
		&& (unspecified || primaries==AVCOL_PRI_BT470BG || primaries==AVCOL_PRI_SMPTE170M)) {
		matrix=SdrMatrix::Limited601;
	} else return false;
	return true;
}

namespace detail {
// Reject nonzero high bits before the first write. Do not read stride padding.
inline bool validPlanarTen(const AVFrame& frame)
{
#if defined(__SSE2__)
	auto bits=_mm_setzero_si128();
#endif
	for (int p=0;p<3;++p) {
		const int w=p ? (frame.width+1)/2:frame.width,h=p ? (frame.height+1)/2:frame.height;
		for (int y=0;y<h;++y) {
			const auto* row=frame.data[p]+size_t(y)*frame.linesize[p];
			int x=0;
#if defined(__SSE2__)
			for (;x+8<=w;x+=8) {
				const auto* group=reinterpret_cast<const __m128i*>(row+x*2);
				bits=_mm_or_si128(bits,_mm_loadu_si128(group));
			}
#endif
			for (;x<w;++x) if (row[x*2+1]&0xfc) return false;
		}
	}
#if defined(__SSE2__)
	return _mm_movemask_epi8(_mm_cmpeq_epi16(_mm_srli_epi16(bits,10),
		_mm_setzero_si128()))==0xffff;
#else
	return true;
#endif
}
}

#if defined(__SSE2__)
namespace detail {

template<bool Ten,bool Planar,bool Full>
inline void convertPlanes(const AVFrame& frame,SdrMatrix matrix,uint8_t* dst,uint32_t pitch)
{
	const int w=frame.width&~3,h=frame.height&~3;
	writeBgraPlanes<VideoRotation::None,Ten,Planar,Full>(frame.data[0],frame.data[1],
		frame.data[2],w,h,frame.linesize[0],frame.linesize[1],frame.linesize[2],matrix,dst,pitch);
	// The right and bottom edges may be shorter than a 4x4 SIMD block.
	// Avoid a scaler fallback (and its implicit matrix) for e.g. 854x480.
	// Read only visible samples even at the last byte of a plane.
	if (w==frame.width && h==frame.height) return;
	const auto k=coefficients<Ten,Full>(matrix);
	constexpr int scale=Ten ? 4:1;
	const auto sample=[&](unsigned p,int x,int y) {
		const auto* s=frame.data[p]+size_t(y)*frame.linesize[p]+x*(Ten ? 2:1);
		return Ten ? (int(s[0])+int(s[1])*256)>>(Planar ? 0:6) : int(s[0]);
	};
	const auto channel=[](int v) {
		const int q=v<=0 ? 0:(v+32768*scale)/(65536*scale);
		return uint8_t(q>255 ? 255:q);
	};
	for (int y=w==frame.width ? h:0;y<frame.height;++y) {
		for (int x=y<h ? w:0;x<frame.width;++x) {
			const int l=k.y*(sample(0,x,y)-(Full ? 0:16*scale));
			const int u=sample(1,Planar ? x/2:(x&~1),y/2)-128*scale;
			const int v=sample(Planar ? 2:1,Planar ? x/2:(x|1),y/2)-128*scale;
			auto* pixel=dst+size_t(y)*pitch+4*x;
			pixel[0]=channel(l+k.bu*u);
			pixel[1]=channel(l-k.gu*u-k.gv*v);
			pixel[2]=channel(l+k.rv*v);
			pixel[3]=255;
		}
	}
}

template<bool Ten,bool Planar>
inline void convertPlanes(const AVFrame& frame,SdrMatrix matrix,uint8_t* dst,uint32_t pitch)
{
	if (frame.color_range==AVCOL_RANGE_JPEG)
		convertPlanes<Ten,Planar,true>(frame,matrix,dst,pitch);
	else convertPlanes<Ten,Planar,false>(frame,matrix,dst,pitch);
}
}
#endif

// Called only for a negotiated unscaled B_RGB32 frame. The compositor owns
// screen rotation. Keep the original scaler for deinterlacing, other formats,
// unknown matrix/range, HDR and images which require cropping.
#if defined(__GNUC__)
// Keep the plugin entry point identifiable in the native link audit.
__attribute__((noinline))
#endif
inline Conversion convertVideoBgra(AVFrame* frame,uint8_t* dst,size_t bytes,uint32_t pitch)
{
	if (!frame || !dst || frame->width<=0 || frame->height<=0
		|| uint64_t(frame->width)*4!=pitch || uint64_t(frame->height)*pitch!=bytes
		|| bytes>PTRDIFF_MAX || bytes>UINTPTR_MAX-reinterpret_cast<uintptr_t>(dst))
		return Conversion::Invalid;
#if defined(__SSE2__)
	const bool planar=frame->format==AV_PIX_FMT_YUV420P || frame->format==AV_PIX_FMT_YUV420P10LE
		|| frame->format==AV_PIX_FMT_YUVJ420P;
	const bool ten=frame->format==AV_PIX_FMT_P010LE || frame->format==AV_PIX_FMT_YUV420P10LE;
	if (!planar && frame->format!=AV_PIX_FMT_NV12 && frame->format!=AV_PIX_FMT_P010LE)
		return Conversion::UseScaler;
	if (frame->hw_frames_ctx || frame->decode_error_flags
		|| frame->flags&(AV_FRAME_FLAG_DISCARD|AV_FRAME_FLAG_CORRUPT))
		return Conversion::Invalid;
	const unsigned count=planar ? 3 : 2;
	for (unsigned p=0;p<count;++p) {
		if (!frame->data[p] || !frame->linesize[p]) return Conversion::Invalid;
		if (frame->linesize[p]<0) return Conversion::UseScaler;
	}
	if (!Run002CpuPlanes(frame)) return Conversion::Invalid;
	for (unsigned p=0;p<count;++p) {
		const auto* allocation=av_frame_get_plane_buffer(frame,int(p));
		const uintptr_t start=reinterpret_cast<uintptr_t>(allocation->data);
		const uintptr_t output=reinterpret_cast<uintptr_t>(dst);
		if (allocation->size>UINTPTR_MAX-start
			|| (start<output+bytes && output<start+allocation->size))
			return Conversion::Invalid;
	}
	if (frame->width>16384 || frame->height>16384
		|| frame->crop_top || frame->crop_bottom || frame->crop_left || frame->crop_right
		|| (frame->flags&AV_FRAME_FLAG_INTERLACED))
		return Conversion::UseScaler;
	SdrMatrix matrix;
	if (!describeSdr(*frame,matrix,true)) return Conversion::UseScaler;
	if (ten && planar && !detail::validPlanarTen(*frame)) return Conversion::Invalid;
	if (planar && ten) detail::convertPlanes<true,true>(*frame,matrix,dst,pitch);
	else if (planar) detail::convertPlanes<false,true>(*frame,matrix,dst,pitch);
	else if (ten) detail::convertPlanes<true,false>(*frame,matrix,dst,pitch);
	else detail::convertPlanes<false,false>(*frame,matrix,dst,pitch);
	return Conversion::Complete;
#else
	return Conversion::UseScaler;
#endif
}
}
#endif
