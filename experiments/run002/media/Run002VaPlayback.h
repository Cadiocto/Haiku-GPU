// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VA_PLAYBACK_H
#define RENKU_RUN002_VA_PLAYBACK_H

#include "Run002CopySurface.h"
#include <limits.h>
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
	enum class Transfer { None, Direct, Staged };

	explicit VaPlayback(AVFrame& slot) : fSlot(slot) {}
	~VaPlayback() { releasePool(); }
	VaPlayback(const VaPlayback&)=delete;
	VaPlayback& operator=(const VaPlayback&)=delete;

	// The driver may allocate a larger aligned coded surface. Conversion
	// uses the visible dimensions only. A changed pool requires close/open.
	bool configure(const LinearStorage (&storage)[Count], SdrMatrix matrix,
		const AVBufferRef* pool)
	{
		if (fPool || fSlot.buf[0] || fSlot.hw_frames_ctx || fSlot.width || fSlot.height
			|| !validStorage(storage[0]) || !pool || !pool->buffer || !pool->data
			|| pool->size<sizeof(AVHWFramesContext)) return false;
		const auto& x=storage[0].layout;
		const auto* frames=reinterpret_cast<const AVHWFramesContext*>(pool->data);
		if (frames->format!=AV_PIX_FMT_VAAPI || !frames->hwctx
			|| frames->sw_format!=(x.p010 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12)
			|| frames->width<int(x.width) || frames->height<int(x.height)
			|| frames->initial_pool_size<=0 || !frames->device_ctx
			|| !frames->device_ref || !frames->device_ref->buffer
			|| frames->device_ref->size<sizeof(AVHWDeviceContext)
			|| frames->device_ref->data!=reinterpret_cast<const uint8_t*>(frames->device_ctx)
			|| frames->device_ctx->type!=AV_HWDEVICE_TYPE_VAAPI
			|| !frames->device_ctx->hwctx) return false;
		const auto* va=static_cast<const AVVAAPIFramesContext*>(frames->hwctx);
		const auto* device=static_cast<const AVVAAPIDeviceContext*>(frames->device_ctx->hwctx);
		if (!device->display || !va->surface_ids || va->nb_surfaces!=frames->initial_pool_size
			|| size_t(va->nb_surfaces)>PTRDIFF_MAX/sizeof(VASurfaceID))
			return false;
		// In a fixed FFmpeg VA pool every allocation must have a distinct
		// target. ID zero is valid. Validate once, snapshot before admission.
		for (int i=0;i<va->nb_surfaces;++i) {
			if (va->surface_ids[i]==VA_INVALID_SURFACE) return false;
			for (int j=0;j<i;++j)
				if (va->surface_ids[j]==va->surface_ids[i]) return false;
		}
		fIds=av_buffer_alloc(size_t(va->nb_surfaces)*sizeof(VASurfaceID));
		if (!fIds) return false;
		memcpy(fIds->data,va->surface_ids,fIds->size);
		fPool=av_buffer_ref(pool);
		if (!fPool || !fPlayer.configure(storage,matrix)) {
			releasePool();
			return false;
		}
		fTargets=va;
		fSourceIds=va->surface_ids;
		fDevice=frames->device_ctx;
		fDeviceBuffer=frames->device_ref->buffer;
		fEndpoint=device;
		fWidth=frames->width;
		fHeight=frames->height;
		fDisplay=device->display;
		fStatus=VA_STATUS_ERROR_INVALID_SURFACE;
		fTransfer=Transfer::None;
		fDirect=frames->width==int(x.width) && frames->height==int(x.height);
		for (const auto& dst:storage)
			fDirect=fDirect && fitsTransfer(dst);
		fLayout=x;
		fMatrix=matrix;
		return true;
	}

	// Supply reordered PTS in Media Kit microseconds. The source may be
	// unref'd as soon as this succeeds. A full input slot never consumes it.
	bool submit(int64_t pts, const AVFrame* frame)
	{
		if (!fPool || fPending || fSlot.buf[0] || !frame || pts<0 || pts<fLastPts
			|| !validFrame(frame)) return false;
		// In FFmpeg 6.1 VAAPI, data[3] holds an ID, not a dereferenceable
		// address. Zero is legal. Never truncate a foreign pointer to 32 bits.
		const auto id=reinterpret_cast<uintptr_t>(frame->data[3]);
		if (id>=VA_INVALID_SURFACE) return false;
		for (int i=0;i<fTargets->nb_surfaces;++i) {
			if (fTargets->surface_ids[i]!=id) continue;
			if (av_frame_ref(&fSlot,frame)<0) return false;
			fPending=fSlot.buf[0]->buffer;
			fSurface=VASurfaceID(id);
			fStatus=VA_STATUS_ERROR_INVALID_SURFACE;
			fTransfer=Transfer::None;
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
		if (!fPool || (!fPending && !fSlot.buf[0])) return Result::Empty;
		if (fPending) {
			// A timeout may span a stream reconfiguration. Never sync the
			// old ID via a new display or download from a substituted pool.
			// Retain the frame until its original owner proves retirement.
			if (!sameSurface()) return changedSurface();
			fStatus=vaSyncSurface2(fDisplay,fSurface,0);
			if (!sameSurface()) return changedSurface();
			if (fStatus==VA_STATUS_ERROR_TIMEDOUT) return Result::Pending;
			if (fStatus!=VA_STATUS_SUCCESS) {
				fDiscard=true;
				return Result::SyncError;
			}
			if (fDiscard) return finish(Result::Discarded);
			// A synchronous VA download can fill a free playback slot
			// directly. Do not retry an uncertain transfer via staging.
			if (fDirect) {
				const auto result=fPlayer.writeSlot(fPts,[&](const LinearStorage& dst) {
					return download(dst);
				});
				if (result==Player::Push::Accepted) {
					fLastPts=fPts;
					fTransfer=Transfer::Direct;
					return finish(Result::Queued);
				}
				if (result!=Player::Push::Full) {
					fDiscard=true;
					return Result::CopyError;
				}
			}
			const auto format=fLayout.p010 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12;
			if (Run002EnsureCpuFrame(&fSlot,format)<0) {
				// FFmpeg may have failed its own VA sync. Reconfirm
				// retirement before dropping this reference.
				fDiscard=true;
				return Result::CopyError;
			}
			fPending=nullptr;
			fTransfer=Transfer::Staged;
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
	Transfer lastTransfer() const { return fTransfer; }
	void pause(bool paused) { fPlayer.pause(paused); }
	void seek()
	{
		if (!fPool) return;
		fPlayer.seek();
		fLastPts=-1;
		if (fPending) fDiscard=true;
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
		if (fPending || fSlot.buf[0] || !fPlayer.close(detach)) return false;
		releasePool();
		fLastPts=-1;
		return true;
	}

private:
	bool validFrame(const AVFrame* frame) const
	{
		if (frame->format!=AV_PIX_FMT_VAAPI || !samePool(frame->hw_frames_ctx)
			|| frame->width!=int(fLayout.width) || frame->height!=int(fLayout.height)
			|| !frame->buf[0] || !frame->buf[0]->buffer || frame->buf[0]->data!=frame->data[3]
			|| frame->crop_top || frame->crop_bottom || frame->crop_left || frame->crop_right
			|| frame->decode_error_flags || (frame->flags&(AV_FRAME_FLAG_CORRUPT
				| AV_FRAME_FLAG_DISCARD | AV_FRAME_FLAG_INTERLACED))
			|| frame->color_range!=AVCOL_RANGE_MPEG
			|| (frame->color_trc!=AVCOL_TRC_BT709 && frame->color_trc!=AVCOL_TRC_SMPTE170M)
			|| (fMatrix==SdrMatrix::Limited709 ? frame->colorspace!=AVCOL_SPC_BT709
				: (frame->colorspace!=AVCOL_SPC_BT470BG && frame->colorspace!=AVCOL_SPC_SMPTE170M)))
			return false;
		return true;
	}

	bool sameSurface() const
	{
		return validFrame(&fSlot) && fSlot.buf[0]->buffer==fPending
			&& reinterpret_cast<uintptr_t>(fSlot.data[3])==fSurface;
	}

	Result changedSurface()
	{
		fStatus=VA_STATUS_ERROR_INVALID_SURFACE;
		fDiscard=true;
		return Result::SyncError;
	}

	bool samePool(const AVBufferRef* pool) const
	{
		if (!pool || pool->buffer!=fPool->buffer || pool->data!=fPool->data
			|| pool->size<sizeof(AVHWFramesContext)) return false;
		const auto* frames=reinterpret_cast<const AVHWFramesContext*>(pool->data);
		return frames->device_ctx==fDevice && frames->device_ref
			&& frames->device_ref->buffer==fDeviceBuffer
			&& frames->device_ref->data==reinterpret_cast<const uint8_t*>(fDevice)
			&& frames->device_ref->size>=sizeof(AVHWDeviceContext)
			&& fDevice->type==AV_HWDEVICE_TYPE_VAAPI && fDevice->hwctx==fEndpoint
			&& fEndpoint->display==fDisplay && frames->hwctx==fTargets
			&& frames->format==AV_PIX_FMT_VAAPI
			&& frames->sw_format==(fLayout.p010 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12)
			&& frames->width==fWidth && frames->height==fHeight
			&& frames->initial_pool_size==fTargets->nb_surfaces
			&& size_t(fTargets->nb_surfaces)==fIds->size/sizeof(VASurfaceID)
			&& fTargets->surface_ids==fSourceIds && !memcmp(fIds->data,fSourceIds,fIds->size);
	}

	void releasePool()
	{
		av_buffer_unref(&fPool);
		av_buffer_unref(&fIds);
		fTargets=nullptr;
		fSourceIds=nullptr;
		fDevice=nullptr;
		fDeviceBuffer=nullptr;
		fEndpoint=nullptr;
		fDisplay=nullptr;
	}

	static bool fitsTransfer(const LinearStorage& dst)
	{
		// configure already checked both visible spans. FFmpeg uses signed
		// linesizes and advances by the full pitch even on the final row.
		const auto& x=dst.layout;
		return x.yPitch<=INT_MAX && x.uvPitch<=INT_MAX
			&& (!x.p010 || !(reinterpret_cast<uintptr_t>(dst.base)&1))
			&& uint64_t(x.height)*x.yPitch<=x.uvOffset-x.yOffset
			&& uint64_t((x.height+1)/2)*x.uvPitch<=x.bytes-x.uvOffset;
	}

	bool download(const LinearStorage& dst)
	{
		// FFmpeg 6.1.5 uses dst->buf[0] to distinguish caller-provided
		// storage from an allocation request. The queue retains ownership
		// during this call, including failure and destruction of the view.
		const auto& x=dst.layout;
		auto* view=av_frame_alloc();
		if (!view) return false;
		view->buf[0]=av_buffer_create(dst.base,x.bytes,[](void*,uint8_t*) {},nullptr,0);
		view->format=x.p010 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12;
		view->width=x.width;
		view->height=x.height;
		view->data[0]=dst.base+x.yOffset;
		view->data[1]=dst.base+x.uvOffset;
		view->linesize[0]=int(x.yPitch);
		view->linesize[1]=int(x.uvPitch);
		const bool ok=view->buf[0] && Run002CpuPlanes(view)
			&& av_hwframe_transfer_data(view,&fSlot,0)>=0
			&& view->data[0]==dst.base+x.yOffset && view->data[1]==dst.base+x.uvOffset
			&& view->linesize[0]==int(x.yPitch) && view->linesize[1]==int(x.uvPitch)
			&& view->width==int(x.width) && view->height==int(x.height)
			&& view->format==(x.p010 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12)
			&& !view->hw_frames_ctx && Run002CpuPlanes(view);
		av_frame_free(&view);
		return ok;
	}

	Result finish(Result result)
	{
		av_frame_unref(&fSlot);
		fPending=nullptr;
		return result;
	}
	Player fPlayer{};
	AVFrame& fSlot;
	// Identity of the retained VA allocation. Missing hw_frames_ctx does
	// not prove that a transfer occurred or that a fence retired.
	const AVBuffer* fPending=nullptr;
	AVBufferRef* fPool=nullptr;
	AVBufferRef* fIds=nullptr;
	const AVVAAPIFramesContext* fTargets=nullptr;
	const VASurfaceID* fSourceIds=nullptr;
	const AVHWDeviceContext* fDevice=nullptr;
	const AVBuffer* fDeviceBuffer=nullptr;
	const AVVAAPIDeviceContext* fEndpoint=nullptr;
	int fWidth=0,fHeight=0;
	VADisplay fDisplay=nullptr;
	VASurfaceID fSurface=VA_INVALID_SURFACE;
	VAStatus fStatus=VA_STATUS_ERROR_INVALID_SURFACE;
	Transfer fTransfer=Transfer::None;
	LinearSurface fLayout{};
	SdrMatrix fMatrix=SdrMatrix::Limited709;
	int64_t fLastPts=-1, fPts=0;
	bool fDiscard=false, fDirect=false;
};

}
#endif
