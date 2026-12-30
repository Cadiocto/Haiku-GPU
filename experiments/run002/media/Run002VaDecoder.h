// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VA_DECODER_H
#define RENKU_RUN002_VA_DECODER_H

#include "Run002VaProfile.h"
#include "Run002VaPlayback.h"
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/mathematics.h>
}

namespace n150_media {

// The decoder returns reordered timestamps in packet time base. Media Kit
// uses microseconds, including when a gap or a repeated PTS is intentional.
// Never substitute packet DTS, packet order or nominal FPS.
inline bool decodedTime(const AVFrame& frame, AVRational base, int64_t& us)
{
	const int64_t stamp=frame.best_effort_timestamp==AV_NOPTS_VALUE
		? frame.pts : frame.best_effort_timestamp;
	if (stamp<0 || base.num<=0 || base.den<=0) return false;
	const int64_t scale=int64_t(base.num)*1000000;
	const int64_t part=av_rescale(stamp%base.den,scale,base.den);
	if (part<0 || stamp/base.den>(INT64_MAX-part)/scale) return false;
	us=stamp/base.den*scale+part;
	return true;
}

// One dedicated, serialized FFmpeg worker. A newly allocated codec context
// owns the initialized VA device. Its native owner supplies the validated
// codec mask for *this* display. The worker reserves opaque and get_format
// until avcodec_free_context. Do not copy, move or destroy this gate before
// that point. On failure reopen a separate software decoder if required.
class VaDecoder {
public:
	VaDecoder()=default;
	VaDecoder(const VaDecoder&)=delete;
	VaDecoder& operator=(const VaDecoder&)=delete;

	static bool ipPoolSize(int count) { return count>=2 && count<=20; }
	static bool hcpPoolSize(int count) { return count>=3 && count<=20; }

	bool attach(AVCodecContext& codec, uint32_t codecs, unsigned requiredDepth=0)
	{
		const auto display=displayOf(codec.hw_device_ctx);
		if (fOwner || !display || !codecs || codec.opaque || avcodec_is_open(&codec)
			|| (requiredDepth && requiredDepth!=8 && requiredDepth!=10)
			|| ((codecs&RENKU_N150_CODEC_AVC_IP_ONLY) && (codecs!=RENKU_N150_CODEC_AVC_IP_ONLY
				|| codec.codec_id!=AV_CODEC_ID_H264 || codec.extra_hw_frames>0))
			|| ((codecs&RENKU_N150_CODEC_HCP_IP_ONLY) && (codecs!=RENKU_N150_CODEC_HCP_IP_ONLY
				|| codec.codec_id!=AV_CODEC_ID_HEVC || codec.extra_hw_frames>0
				|| codec.width<16 || codec.height<16 || codec.width>3840 || codec.height>2160
				|| ((codec.width|codec.height)&1)))
			|| codec.hw_frames_ctx || codec.thread_count!=1
			|| codec.get_format!=avcodec_default_get_format
			|| (codec.hwaccel_flags&AV_HWACCEL_FLAG_ALLOW_PROFILE_MISMATCH)) return false;
		if (codecs==RENKU_N150_CODEC_AVC_IP_ONLY && (codec.width<16 || codec.height<16
			|| codec.width>1920 || codec.height>1088 || ((codec.width|codec.height)&1))) return false;
		fVisibleWidth=codec.width;
		fVisibleHeight=codec.height;
		fOwner=&codec;
		fCodecs=codecs;
		fRequiredDepth=requiredDepth;
		fDisplay=display;
		codec.opaque=this;
		codec.get_format=choose;
		return true;
	}

	// Resolve any failed context, target and configuration cleanup on the
	// same serialized worker before tearing down the display.
	const VaProbe& probe() const { return fProbe; }
	VAStatus releaseProbe() { return fProbe.releaseRetained(); }

	template<size_t Count>
	bool submit(VaPlayback<Count>& out, const AVFrame& frame) const
	{
		int64_t us;
		return owns(frame,us) && out.submit(us,&frame);
	}

	bool owns(const AVFrame& frame,int64_t& us) const
	{
		if (!fOwner || !fProbe.advertised() || !fOwner->hw_frames_ctx
			|| !frame.hw_frames_ctx || !frame.hw_frames_ctx->buffer
			|| fOwner->hw_frames_ctx->size<sizeof(AVHWFramesContext)
			|| fOwner->hw_frames_ctx->buffer!=frame.hw_frames_ctx->buffer
			|| fOwner->hw_frames_ctx->data!=frame.hw_frames_ctx->data
			|| frame.hw_frames_ctx->size<sizeof(AVHWFramesContext)
			|| !frame.hw_frames_ctx->data || displayOf(fOwner->hw_device_ctx)!=fDisplay)
			return false;
		const auto* pool=reinterpret_cast<const AVHWFramesContext*>(frame.hw_frames_ctx->data);
		if (fRequiredDepth && fOwner->codec_id==AV_CODEC_ID_VP9
			&& (frame.width!=fVisibleWidth || frame.height!=fVisibleHeight
				|| frame.crop_top || frame.crop_bottom || frame.crop_left || frame.crop_right))
			return false;
		if (restricted() && (!poolSize(pool->initial_pool_size)
			|| frame.width!=fVisibleWidth || frame.height!=fVisibleHeight
			|| (frame.pict_type!=AV_PICTURE_TYPE_I && frame.pict_type!=AV_PICTURE_TYPE_P)
			|| (frame.pict_type==AV_PICTURE_TYPE_I)!=bool(frame.flags&AV_FRAME_FLAG_KEY)))
			return false;
		return pool->format==AV_PIX_FMT_VAAPI && pool->device_ref && pool->device_ref->buffer
			&& pool->device_ref->size>=sizeof(AVHWDeviceContext)
			&& pool->device_ctx==reinterpret_cast<const AVHWDeviceContext*>(fOwner->hw_device_ctx->data)
			&& pool->device_ref->buffer==fOwner->hw_device_ctx->buffer
			&& pool->device_ref->data==fOwner->hw_device_ctx->data
			&& pool->sw_format==fExpected && pool->width==fWidth && pool->height==fHeight
			&& decodedTime(frame,fOwner->pkt_timebase,us);
	}

private:
	bool restricted() const
	{
		return fCodecs==RENKU_N150_CODEC_AVC_IP_ONLY || fCodecs==RENKU_N150_CODEC_HCP_IP_ONLY;
	}
	bool poolSize(int count) const
	{
		return fCodecs==RENKU_N150_CODEC_HCP_IP_ONLY ? hcpPoolSize(count):ipPoolSize(count);
	}
	static VADisplay displayOf(const AVBufferRef* ref)
	{
		if (!ref || !ref->data || ref->size<sizeof(AVHWDeviceContext)) return nullptr;
		const auto* device=reinterpret_cast<const AVHWDeviceContext*>(ref->data);
		if (device->type!=AV_HWDEVICE_TYPE_VAAPI || !device->hwctx) return nullptr;
		return static_cast<const AVVAAPIDeviceContext*>(device->hwctx)->display;
	}

	static VAProfile profile(AVCodecID codec, int id)
	{
		switch (codec) {
			case AV_CODEC_ID_H264:
				if (id==AV_PROFILE_H264_CONSTRAINED_BASELINE) return VAProfileH264ConstrainedBaseline;
				if (id==AV_PROFILE_H264_MAIN) return VAProfileH264Main;
				if (id==AV_PROFILE_H264_HIGH) return VAProfileH264High;
				break;
			case AV_CODEC_ID_HEVC:
				if (id==AV_PROFILE_HEVC_MAIN) return VAProfileHEVCMain;
				if (id==AV_PROFILE_HEVC_MAIN_10) return VAProfileHEVCMain10;
				break;
			case AV_CODEC_ID_VP9:
				if (id==AV_PROFILE_VP9_0) return VAProfileVP9Profile0;
				if (id==AV_PROFILE_VP9_2) return VAProfileVP9Profile2;
				break;
			case AV_CODEC_ID_AV1:
				if (id==AV_PROFILE_AV1_MAIN) return VAProfileAV1Profile0;
				break;
			default: break;
		}
		return VAProfileNone;
	}

	static AVPixelFormat choose(AVCodecContext* codec, const AVPixelFormat* choices)
	{
		auto& gate=*static_cast<VaDecoder*>(codec->opaque);
		// A new pool, including an implicit format retry after a libva
		// failure, requires teardown and a fresh probe on another worker.
		if (gate.fTried) {
			gate.fExpected=AV_PIX_FMT_NONE;
			return AV_PIX_FMT_NONE;
		}
		gate.fTried=true;
		if (codec!=gate.fOwner || displayOf(codec->hw_device_ctx)!=gate.fDisplay
			|| codec->hw_frames_ctx || codec->coded_width<=0 || codec->coded_height<=0
			|| (codec->hwaccel_flags&AV_HWACCEL_FLAG_ALLOW_PROFILE_MISMATCH))
			return AV_PIX_FMT_NONE;
		while (*choices!=AV_PIX_FMT_NONE && *choices!=AV_PIX_FMT_VAAPI) ++choices;
		if (*choices!=AV_PIX_FMT_VAAPI) return AV_PIX_FMT_NONE;
		const bool ten=codec->sw_pix_fmt==AV_PIX_FMT_YUV420P10LE;
		if (!ten && codec->sw_pix_fmt!=AV_PIX_FMT_YUV420P) return AV_PIX_FMT_NONE;
		// A device may advertise both NV12 and P010 (even under the
		// same AV1 profile). Match the *stream* before allocating a
		// surface pool or binding a VLD context for the fixed corpus.
		if (gate.fRequiredDepth && gate.fRequiredDepth!=(ten ? 10u:8u)) return AV_PIX_FMT_NONE;
		if (gate.fRequiredDepth && codec->codec_id==AV_CODEC_ID_VP9
			&& (codec->profile!=(ten ? AV_PROFILE_VP9_2:AV_PROFILE_VP9_0)
				|| codec->coded_width!=gate.fVisibleWidth || codec->coded_height!=gate.fVisibleHeight
				|| (codec->field_order!=AV_FIELD_UNKNOWN && codec->field_order!=AV_FIELD_PROGRESSIVE)))
			return AV_PIX_FMT_NONE;
		const bool ip=gate.fCodecs==RENKU_N150_CODEC_AVC_IP_ONLY;
		if (ip && (codec->codec_id!=AV_CODEC_ID_H264 || codec->profile!=AV_PROFILE_H264_HIGH
			|| ten || codec->has_b_frames || codec->refs!=1 || codec->extra_hw_frames>0
			|| (codec->field_order!=AV_FIELD_UNKNOWN && codec->field_order!=AV_FIELD_PROGRESSIVE)
			|| codec->coded_width!=((gate.fVisibleWidth+15)&~15)
			|| codec->coded_height!=((gate.fVisibleHeight+15)&~15))) return AV_PIX_FMT_NONE;
		if (gate.fCodecs==RENKU_N150_CODEC_HCP_IP_ONLY && (codec->codec_id!=AV_CODEC_ID_HEVC
			|| codec->profile!=(ten ? AV_PROFILE_HEVC_MAIN_10:AV_PROFILE_HEVC_MAIN)
			|| codec->has_b_frames || codec->extra_hw_frames>0
			|| (codec->field_order!=AV_FIELD_UNKNOWN && codec->field_order!=AV_FIELD_PROGRESSIVE)
			|| codec->coded_width!=((gate.fVisibleWidth+7)&~7)
			|| codec->coded_height!=((gate.fVisibleHeight+7)&~7))) return AV_PIX_FMT_NONE;
		auto report=probeVaDecode(gate.fDisplay,gate.fCodecs,
			profile(codec->codec_id,codec->profile),ten ? 10 : 8,
			codec->coded_width,codec->coded_height);
		gate.fProbe.take(report);
		if (!gate.fProbe.advertised()) return AV_PIX_FMT_NONE;
		gate.fWidth=codec->coded_width;
		gate.fHeight=codec->coded_height;
		gate.fExpected=ten ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12;
		// The restricted mode also preflights FFmpeg 6 before a bind.
		// With VA-API 1.x FFmpeg 7 can select a dynamic pool with no
		// enumerable target IDs. This worker admits only fixed pools.
		// Reserve the same reference and working sets as FFmpeg 6.1.
		if ((gate.restricted() || LIBAVCODEC_VERSION_MAJOR>=61)
			&& (!avcodec_is_open(codec) || !gate.preparePool(codec))) {
			gate.fExpected=AV_PIX_FMT_NONE;
			return AV_PIX_FMT_NONE;
		}
		return AV_PIX_FMT_VAAPI;
	}

	bool preparePool(AVCodecContext* codec) const
	{
		const int reference=codec->codec_id==AV_CODEC_ID_VP9 ? 8 : 16;
		const int extra=codec->extra_hw_frames>0 ? codec->extra_hw_frames : 0;
		if (extra>INT_MAX-4-reference) return false;
		AVBufferRef* pool=nullptr;
		if (avcodec_get_hw_frames_parameters(codec,codec->hw_device_ctx,
			AV_PIX_FMT_VAAPI,&pool)<0 || !pool || !pool->data
			|| pool->size<sizeof(AVHWFramesContext)) {
			av_buffer_unref(&pool);
			return false;
		}
		auto* frames=reinterpret_cast<AVHWFramesContext*>(pool->data);
		bool ok=frames->format==AV_PIX_FMT_VAAPI && frames->sw_format==fExpected
			&& frames->width==fWidth && frames->height==fHeight
			&& frames->initial_pool_size>=0 && frames->initial_pool_size<=INT_MAX-3;
		if (ok) {
			frames->initial_pool_size=frames->initial_pool_size
				? frames->initial_pool_size+3 : reference+4+extra;
			ok=(!restricted() || poolSize(frames->initial_pool_size))
				&& av_hwframe_ctx_init(pool)>=0;
			if (ok && restricted()) {
				const auto* va=static_cast<const AVVAAPIFramesContext*>(frames->hwctx);
				ok=va && va->surface_ids && poolSize(va->nb_surfaces)
					&& va->nb_surfaces==frames->initial_pool_size;
			}
		}
		if (!ok) av_buffer_unref(&pool);
		else codec->hw_frames_ctx=pool;
		return ok;
	}

	AVCodecContext* fOwner=nullptr;
	uint32_t fCodecs=0;
	unsigned fRequiredDepth=0;
	int fWidth=0,fHeight=0,fVisibleWidth=0,fVisibleHeight=0;
	AVPixelFormat fExpected=AV_PIX_FMT_NONE;
	VADisplay fDisplay=nullptr;
	VaProbe fProbe{VA_STATUS_ERROR_INVALID_CONFIG};
	bool fTried=false;
};

}
#endif
