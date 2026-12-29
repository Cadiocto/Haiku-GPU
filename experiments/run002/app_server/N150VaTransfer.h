// SPDX-License-Identifier: MIT
#pragma once
#include "N150VideoImport.h"
#include <limits.h>

namespace n150_gl {
// Explicit transfer for the private VA driver without EGLImage export.
// Called only by Decoder after it validates the fixed pool and completes
// vaSyncSurface2. Never retry a failed shared import through this path.
class VaTransfer {
public:
	explicit VaTransfer(VideoSession& session):owner(session) {}
	// A disconnected client may never send Close. The pool reference
	// keeps its device alive while we dispose of an idle image.
	~VaTransfer() { if (pool && !failed && !held) close(); }
	VaTransfer(const VaTransfer&)=delete;
	VaTransfer& operator=(const VaTransfer&)=delete;
	bool begin(uint64_t generation)
	{
		if (closed || failed || tag.generation || !owner.onProducer() || !owner.begin(generation)) return false;
		tag={generation,0,0};
		return true;
	}
	n150_ipc::Tag token() const { return tag; }
	bool lost() const { return failed || owner.state()==VideoState::Lost; }

	// The GL row length is in texels. Validate before forming addresses.
	static bool layout(const VAImage& v,unsigned w,unsigned h,bool ten)
	{
		const unsigned b=ten?2:1;
		if (!w || !h || w>4096 || h>4096 || ((w|h)&1) || v.width!=w || v.height!=h
			|| v.format.fourcc!=(ten?VA_FOURCC_P010:VA_FOURCC_NV12)
			|| v.format.byte_order!=VA_LSB_FIRST || v.format.bits_per_pixel!=12*b
			|| v.image_id==VA_INVALID_ID || v.buf==VA_INVALID_ID || v.num_planes!=2)
			return false;
		uint64_t end[2]{};
		for (unsigned i=0;i<2;++i) {
			const auto pitch=v.pitches[i];
			if (pitch<w*b || pitch>INT_MAX || pitch%(b<<i) || v.offsets[i]%b) return false;
			end[i]=v.offsets[i]+uint64_t(pitch)*((h>>i)-1)+w*b;
			if (end[i]>v.data_size) return false;
		}
		return end[0]<=v.offsets[1] || end[1]<=v.offsets[0];
	}

	bool offer(VADisplay d,AVFrame& input,int64_t stamp)
	{
		if (closed || lost() || held || awaiting || !tag.generation || tag.serial==UINT64_MAX
			|| stamp<0 || (tag.serial && uint64_t(stamp)<=tag.ptsUs)
			|| !owner.onProducer() || owner.state()!=VideoState::Idle
			|| !d || input.format!=AV_PIX_FMT_VAAPI || !input.hw_frames_ctx
			|| !input.hw_frames_ctx->buffer || !input.hw_frames_ctx->data
			|| input.hw_frames_ctx->size<sizeof(AVHWFramesContext)
			|| !input.buf[0] || !input.buf[0]->buffer || input.buf[0]->data!=input.data[3]
			|| uintptr_t(input.data[3])>=VA_INVALID_SURFACE || input.decode_error_flags
			|| input.flags&(AV_FRAME_FLAG_DISCARD|AV_FRAME_FLAG_CORRUPT|AV_FRAME_FLAG_INTERLACED))
			return false;
		const auto& p=*reinterpret_cast<const AVHWFramesContext*>(input.hw_frames_ctx->data);
		const bool ten=p.sw_format==AV_PIX_FMT_P010LE;
		if (p.format!=AV_PIX_FMT_VAAPI || (!ten && p.sw_format!=AV_PIX_FMT_NV12)
			|| !p.device_ctx || p.device_ctx->type!=AV_HWDEVICE_TYPE_VAAPI
			|| !p.device_ctx->hwctx
			|| static_cast<const AVVAAPIDeviceContext*>(p.device_ctx->hwctx)->display!=d
			|| p.width<4 || p.height<4 || p.width>4096 || p.height>4096
			|| ((p.width|p.height)&1) || input.width<=0 || input.width>p.width
			|| input.height<=0 || input.height>p.height || input.crop_left>=size_t(input.width)
			|| input.crop_right>=input.width-input.crop_left || input.crop_top>=size_t(input.height)
			|| input.crop_bottom>=input.height-input.crop_top) return false;
		n150_media::SdrMatrix matrix;
		if (!AvPlaneUpload::describe(input,matrix,true)) return false;
		if (!pool) {
			VAImageFormat fmt{};
			fmt.fourcc=ten?VA_FOURCC_P010:VA_FOURCC_NV12;
			fmt.byte_order=VA_LSB_FIRST;
			fmt.bits_per_pixel=ten?24:12;
			pool=av_buffer_ref(input.hw_frames_ctx);
			if (!pool || vaCreateImage(d,&fmt,p.width,p.height,&image)) return fail();
			display=d;
		}
		if (d!=display || pool->buffer!=input.hw_frames_ctx->buffer
			|| pool->data!=input.hw_frames_ctx->data || !layout(image,p.width,p.height,ten))
			return fail();
		// Record both directions independently of offer and presentation.
		// A successful VA read followed by a failed map still moved data.
		auto& stats=owner.stats;
		const uint64_t payload=uint64_t(p.width)*p.height*3/(ten ? 1:2);
		if (stats.vaReads==UINT64_MAX || stats.vaReadBytes>UINT64_MAX-payload
			|| stats.vaUploadBytes>UINT64_MAX-payload
			|| (allocated ? stats.vaUpdatedPairs:stats.vaNewPairs)==UINT64_MAX) return fail();
		held=av_frame_clone(&input);
		if (!held) return fail();
		const auto id=VASurfaceID(uintptr_t(input.data[3]));
		if (vaGetImage(d,id,0,0,p.width,p.height,image.image_id)) return fail();
		++stats.vaReads;
		stats.vaReadBytes+=payload;
		void* bytes=nullptr;
		if (vaMapBuffer(d,image.buf,&bytes)) return fail();
		VideoView frame{};
		const bool staged=bytes && stage(input,static_cast<uint8_t*>(bytes),ten,frame);
		if (staged) {
			stats.vaUploadBytes+=frame.planes.uploadBytes(payload);
			if (allocated) ++stats.vaUpdatedPairs;
			else ++stats.vaNewPairs;
			allocated=true;
		}
		if (vaUnmapBuffer(d,image.buf)) return fail(true);
		if (!staged) return fail();
		const n150_ipc::Tag next{tag.generation,tag.serial+1,uint64_t(stamp)};
		if (!owner.offer(next,frame.planes,frame.picture,VideoPath::DownloadUpload)) return fail();
		tag=next;
		return true;
	}
	bool release(const VideoSwap& swap)
	{
		return held && !lost() && !awaiting && tag.equals(swap.frame)
			&& owner.release(swap) && (awaiting=true);
	}
	bool cancel(n150_ipc::Tag t)
	{
		return held && !lost() && !awaiting && tag.equals(t) && owner.cancel(t) && (awaiting=true);
	}
	bool retired(const AVFrame& input)
	{
		if (!awaiting || lost() || !owner.onProducer() || !held || !input.buf[0]
			|| held->buf[0]->buffer!=input.buf[0]->buffer || held->data[3]!=input.data[3]
			|| held->buf[0]->data!=input.buf[0]->data || held->format!=input.format
			|| held->width!=input.width || held->height!=input.height
			|| !input.hw_frames_ctx || input.hw_frames_ctx->buffer!=pool->buffer
			|| input.hw_frames_ctx->data!=pool->data) return false;
		av_frame_free(&held);
		awaiting=false;
		return true;
	}
	bool close()
	{
		if (lost() || held || awaiting || !owner.onProducer() || owner.state()!=VideoState::Idle)
			return false;
		closed=true;
		if (dispose(false)) return true;
		failed=true;
		return false;
	}
private:
	bool dispose(bool mapped)
	{
		// GL uses client memory with PBO 0. No VA surface or AVFrame
		// storage is referenced by these textures after stage returns.
		av_frame_free(&held);
		const bool ok=!allocated || upload.close();
		allocated=false;
		// An uncertain mapping cannot be destroyed or reused. Pin its
		// device until the private worker exits. Never retry destruction.
		if (mapped || (display && vaDestroyImage(display,image.image_id))) return false;
		display=nullptr;
		av_buffer_unref(&pool);
		return ok;
	}
	bool fail(bool mapped=false)
	{
		failed=true;
		// Preserve all resources on uncertain submission or fence loss.
		if (owner.state()==VideoState::Idle && owner.onProducer()) dispose(mapped);
		return false;
	}
	bool stage(const AVFrame& input,uint8_t* bytes,bool ten,VideoView& result)
	{
		AVFrame view{};
		view.format=ten?AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12;
		view.width=image.width;
		view.height=image.height;
		view.crop_left=input.crop_left;
		view.crop_right=input.crop_right+image.width-input.width;
		view.crop_top=input.crop_top;
		view.crop_bottom=input.crop_bottom+image.height-input.height;
		view.color_range=input.color_range;
		view.colorspace=input.colorspace;
		view.color_trc=input.color_trc;
		view.color_primaries=input.color_primaries;
		view.chroma_location=input.chroma_location;
		view.extended_data=view.data;
		for (unsigned i=0;i<2;++i) {
			view.linesize[i]=image.pitches[i];
			view.data[i]=bytes+image.offsets[i];
		}
		// With PBO 0 GL consumes CPU pointers synchronously. The mapped
		// buffer and its read-only view never escape this call.
		view.buf[0]=av_buffer_create(bytes,image.data_size,[](void*,uint8_t*){},nullptr,
			AV_BUFFER_FLAG_READONLY);
		if (!view.buf[0]) return false;
		const bool ok=upload.stage(&view,result,true,owner.compositor.supportsPairs());
		av_buffer_unref(&view.buf[0]);
		return ok;
	}
	VideoSession& owner;
	AvPlaneUpload upload;
	n150_ipc::Tag tag{};
	AVFrame* held=nullptr;
	AVBufferRef* pool=nullptr;
	VAImage image{};
	VADisplay display=nullptr;
	bool failed=false,awaiting=false,allocated=false,closed=false;
};
}
