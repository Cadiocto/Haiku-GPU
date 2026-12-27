// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VA_PLAYBACK_H
#define RENKU_RUN002_VA_PLAYBACK_H

#include "Run002CopySurface.h"
extern "C" {
#include <libavutil/hwcontext_vaapi.h>
}

namespace n150_media {

// One serialized decoder, its fixed VA pool, and one pending reference.
// The caller supplies an empty av_frame_alloc() slot for exclusive use until
// close succeeds. Keeping the slot outside the adapter lets the decoder owner
// retain unresolved work through teardown. Never re-use it on a timeout.
template<size_t Count>
class VaPlayback {
	using Player=CpuPlayback<Count>;
public:
	using Bitmap=typename Player::Bitmap;
	using Event=typename Player::Event;
	enum class Result {
		Empty, Pending, SyncError, Discarded, CopyError, Full, Invalid, Queued
	};

	explicit VaPlayback(AVFrame& slot) : fSlot(slot) {}
	~VaPlayback() { av_buffer_unref(&fPool); }
	VaPlayback(const VaPlayback&)=delete;
	VaPlayback& operator=(const VaPlayback&)=delete;

	// The driver may allocate a larger aligned coded surface. Conversion
	// uses the visible dimensions only. A changed pool requires close/open.
	bool configure(const LinearStorage (&storage)[Count], SdrMatrix matrix,
		const AVBufferRef* pool)
	{
		if (fPool || fSlot.buf[0] || fSlot.hw_frames_ctx || fSlot.width || fSlot.height
			|| !validStorage(storage[0]) || !pool || !pool->data
			|| pool->size<sizeof(AVHWFramesContext)) return false;
		const auto& x=storage[0].layout;
		const auto* frames=reinterpret_cast<const AVHWFramesContext*>(pool->data);
		if (frames->format!=AV_PIX_FMT_VAAPI || !frames->hwctx
			|| frames->sw_format!=(x.p010 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12)
			|| frames->width<int(x.width) || frames->height<int(x.height)
			|| frames->initial_pool_size<=0 || !frames->device_ctx
			|| frames->device_ctx->type!=AV_HWDEVICE_TYPE_VAAPI
			|| !frames->device_ctx->hwctx) return false;
		const auto* va=static_cast<const AVVAAPIFramesContext*>(frames->hwctx);
		const auto* device=static_cast<const AVVAAPIDeviceContext*>(frames->device_ctx->hwctx);
		if (!device->display || !va->surface_ids || va->nb_surfaces!=frames->initial_pool_size)
			return false;
		fPool=av_buffer_ref(pool);
		if (!fPool || !fPlayer.configure(storage,matrix)) {
			av_buffer_unref(&fPool);
			return false;
		}
		fDisplay=device->display;
		fStatus=VA_STATUS_ERROR_INVALID_SURFACE;
		fLayout=x;
		fMatrix=matrix;
		return true;
	}

	// Supply reordered PTS in Media Kit microseconds. The source may be
	// unref'd as soon as this succeeds. A full input slot never consumes it.
	bool submit(int64_t pts, const AVFrame* frame)
	{
		if (!fPool || fSlot.buf[0] || !frame || pts<0 || pts<fLastPts
			|| frame->format!=AV_PIX_FMT_VAAPI || !frame->hw_frames_ctx
			|| frame->hw_frames_ctx->buffer!=fPool->buffer
			|| frame->hw_frames_ctx->data!=fPool->data
			|| frame->width!=int(fLayout.width) || frame->height!=int(fLayout.height)
			|| !frame->buf[0] || frame->buf[0]->data!=frame->data[3]
			|| frame->crop_top || frame->crop_bottom || frame->crop_left || frame->crop_right
			|| frame->decode_error_flags || (frame->flags&(AV_FRAME_FLAG_CORRUPT
				| AV_FRAME_FLAG_DISCARD | AV_FRAME_FLAG_INTERLACED))
			|| frame->color_range!=AVCOL_RANGE_MPEG
			|| (frame->color_trc!=AVCOL_TRC_BT709 && frame->color_trc!=AVCOL_TRC_SMPTE170M)
			|| (fMatrix==SdrMatrix::Limited709 ? frame->colorspace!=AVCOL_SPC_BT709
				: (frame->colorspace!=AVCOL_SPC_BT470BG && frame->colorspace!=AVCOL_SPC_SMPTE170M)))
			return false;
		// In FFmpeg 6.1 VAAPI, data[3] holds an ID, not a dereferenceable
		// address. Zero is legal. Never truncate a foreign pointer to 32 bits.
		const auto id=reinterpret_cast<uintptr_t>(frame->data[3]);
		if (id>=VA_INVALID_SURFACE) return false;
		const auto* frames=reinterpret_cast<const AVHWFramesContext*>(fPool->data);
		const auto* va=static_cast<const AVVAAPIFramesContext*>(frames->hwctx);
		for (int i=0;i<va->nb_surfaces;++i) {
			if (va->surface_ids[i]!=id) continue;
			if (av_frame_ref(&fSlot,frame)<0) return false;
			fSurface=VASurfaceID(id);
			fStatus=VA_STATUS_ERROR_INVALID_SURFACE;
			fPts=pts;
			fDiscard=false;
			return true;
		}
		return false;
	}

	// Even a zero-timeout iHD BO wait can first wait on the current-frame
	// semaphore. FFmpeg performs another sync and a synchronous transfer.
	// Call only on the decoder worker, never on a Media Kit control thread.
	Result advance()
	{
		if (!fPool || !fSlot.buf[0]) return Result::Empty;
		if (fSlot.hw_frames_ctx) {
			fStatus=vaSyncSurface2(fDisplay,fSurface,0);
			if (fStatus==VA_STATUS_ERROR_TIMEDOUT) return Result::Pending;
			if (fStatus!=VA_STATUS_SUCCESS) {
				fDiscard=true;
				return Result::SyncError;
			}
			if (fDiscard) return finish(Result::Discarded);
			const auto format=fLayout.p010 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12;
			if (Run002EnsureCpuFrame(&fSlot,format)<0) {
				// FFmpeg may have failed its own VA sync. Reconfirm
				// retirement before dropping this reference.
				fDiscard=true;
				return Result::CopyError;
			}
		}
		// On backpressure retain the transferred CPU frame, avoiding both
		// another download and an unnecessary pin on the VA decoder pool.
		const auto result=fPlayer.push(fPts,&fSlot);
		if (result==Player::Push::Full) return Result::Full;
		if (result!=Player::Push::Accepted) return finish(Result::Invalid);
		fLastPts=fPts;
		return finish(Result::Queued);
	}

	VAStatus lastSync() const { return fStatus; }
	void pause(bool paused) { fPlayer.pause(paused); }
	void seek()
	{
		if (!fPool) return;
		fPlayer.seek();
		fLastPts=-1;
		if (fSlot.hw_frames_ctx) fDiscard=true;
		else if (fSlot.buf[0]) av_frame_unref(&fSlot);
	}

	template<class Clock,class Swap>
	Event present(Bitmap back,Clock now,int64_t maxLate,bool offline,int64_t& wait,Swap swap)
	{
		return fPlayer.present(back,now,maxLate,offline,wait,swap);
	}

	template<class Detach>
	bool close(Detach detach)
	{
		if (fSlot.buf[0] || !fPlayer.close(detach)) return false;
		av_buffer_unref(&fPool);
		fDisplay=nullptr;
		fLastPts=-1;
		return true;
	}

private:
	Result finish(Result result) { av_frame_unref(&fSlot); return result; }
	Player fPlayer{};
	AVFrame& fSlot;
	AVBufferRef* fPool=nullptr;
	VADisplay fDisplay=nullptr;
	VASurfaceID fSurface=VA_INVALID_SURFACE;
	VAStatus fStatus=VA_STATUS_ERROR_INVALID_SURFACE;
	LinearSurface fLayout{};
	SdrMatrix fMatrix=SdrMatrix::Limited709;
	int64_t fLastPts=-1, fPts=0;
	bool fDiscard=false;
};

}
#endif
