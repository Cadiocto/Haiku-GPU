// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_VIDEO_UPLOAD_H
#define RENKU_N150_VIDEO_UPLOAD_H

#include "N150VideoSession.h"
#include "../research/tl17-window/present/AvPlaneUpload.h"

namespace n150_gl {

// Adapter for refcounted, CPU-visible NV12/P010. The stream worker has
// already done vaSyncSurface and transferred to RAM on DownloadUpload.
// Preserve the decoder's AVBufferRef until the compositor retires this tag.
class VideoUpload {
public:
	VideoUpload()=default;
	VideoUpload(const VideoUpload&)=delete;
	VideoUpload& operator=(const VideoUpload&)=delete;
	bool offer(VideoSession& session,n150_ipc::Tag tag,AVFrame* input,VideoPath source)
	{
		if (held || session.state()!=VideoState::Idle || !input || !input->buf[0]
			|| (source!=VideoPath::SoftwareUpload && source!=VideoPath::DownloadUpload)
			|| (input->format!=AV_PIX_FMT_NV12 && input->format!=AV_PIX_FMT_P010LE)
			|| input->pts<0 || tag.ptsUs!=uint64_t(input->pts)) return false;
		AVFrame* ref=av_frame_clone(input);
		if (!ref) return false;
		VideoView frame{};
		if (!upload.stage(ref,frame,true)) {
			av_frame_free(&ref);
			return false;
		}
		active=true;
		const bool ok=session.offer(tag,frame.planes,frame.picture,source);
		if (!ok && session.state()!=VideoState::Lost) {
			av_frame_free(&ref);
			return false;
		}
		held=ref;
		token=tag;
		owner=&session;
		return ok;
	}
	bool release(const VideoSwap& swap)
	{
		if (!held || !token.equals(swap.frame) || !owner->release(swap)) return false;
		av_frame_free(&held);
		owner=nullptr;
		return true;
	}
	bool cancel(n150_ipc::Tag tag)
	{
		if (!held || !token.equals(tag) || !owner->cancel(tag)) return false;
		av_frame_free(&held);
		owner=nullptr;
		return true;
	}
	bool close()
	{
		if (held || (active && !upload.close())) return false;
		active=false;
		return true;
	}
private:
	AvPlaneUpload upload;
	VideoSession* owner=nullptr;
	AVFrame* held=nullptr;
	n150_ipc::Tag token{};
	bool active=false;
};

} // namespace n150_gl
#endif
