// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_VIDEO_IMPORT_H
#define RENKU_N150_VIDEO_IMPORT_H

#include "N150VideoSession.h"
#include "../research/tl17-window/present/AvPlaneUpload.h"
extern "C" {
#include <libavutil/hwcontext_vaapi.h>
}

namespace n150_gl {

// Only the owner of the VA pool and the EGL display may export this pair.
// EGLImage handles are local to the private worker, never IPC data. The
// native producer keeps storage and image handles alive until release.
// A texture name alone cannot identify a decoder surface.
struct ImageLease {
	VADisplay decoder=nullptr;
	EGLDisplay display=EGL_NO_DISPLAY;
	const AVBuffer* pool=nullptr;
	VASurfaceID surface=VA_INVALID_SURFACE;
	n150_ipc::Tag tag{};
	uint64_t lease=0;
	EGLImageKHR y=EGL_NO_IMAGE_KHR,uv=EGL_NO_IMAGE_KHR;
	GLuint textureY=0,textureUV=0; // Mutually exclusive with EGLImage siblings.
};

inline PFNGLEGLIMAGETARGETTEXSTORAGEEXTPROC videoImageStorage()
{
	GLint n=0;
	glGetIntegerv(GL_NUM_EXTENSIONS,&n);
	for (GLint i=0;i<n;++i) {
		const auto* s=reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS,i));
		if (s && std::string_view(s)=="GL_EXT_EGL_image_storage")
			return reinterpret_cast<PFNGLEGLIMAGETARGETTEXSTORAGEEXTPROC>(
				eglGetProcAddress("glEGLImageTargetTexStorageEXT"));
	}
	return nullptr;
}

// Source::acquire(display,frame,tag,lease) borrows both *already completed*
// planes together. Source::release(lease) relinquishes only that pair.
// The decoder calls offer() after its own pool check and vaSyncSurface2.
// GL_EXT_EGL_image_storage creates immutable siblings without a CPU copy.
// Uncertain retirement is terminal. Do not recycle that decoder or pool.
template<class Source>
class VideoImport {
public:
	VideoImport(VideoSession& session,Source& provider):owner(session),source(provider){}
	VideoImport(const VideoImport&)=delete;
	VideoImport& operator=(const VideoImport&)=delete;
	bool begin(uint64_t generation)
	{
		if (held || awaiting || failed || !owner.begin(generation)) return false;
		tag={generation,0,0};
		return true;
	}
	n150_ipc::Tag token() const { return tag; }
	bool lost() const { return failed || owner.state()==VideoState::Lost; }

	bool offer(VADisplay display,AVFrame& input,int64_t stamp)
	{
		if (held || awaiting || lost() || !display || !tag.generation || stamp<0
			|| (tag.serial && uint64_t(stamp)<=tag.ptsUs) || tag.serial==UINT64_MAX
			|| owner.state()!=VideoState::Idle || !owner.onProducer()
			|| input.format!=AV_PIX_FMT_VAAPI || !input.hw_frames_ctx
			|| !input.hw_frames_ctx->buffer || !input.hw_frames_ctx->data
			|| input.hw_frames_ctx->size<sizeof(AVHWFramesContext)
			|| !input.buf[0] || !input.buf[0]->buffer || input.buf[0]->data!=input.data[3]
			|| uintptr_t(input.data[3])>=VA_INVALID_SURFACE || input.decode_error_flags
			|| input.flags&(AV_FRAME_FLAG_DISCARD|AV_FRAME_FLAG_CORRUPT|AV_FRAME_FLAG_INTERLACED)
			|| input.width<=0 || input.height<=0 || input.crop_left>=size_t(input.width)
			|| input.crop_top>=size_t(input.height) || input.crop_right>=input.width-input.crop_left
			|| input.crop_bottom>=input.height-input.crop_top) return false;
		const auto& pool=*reinterpret_cast<const AVHWFramesContext*>(input.hw_frames_ctx->data);
		const bool ten=pool.sw_format==AV_PIX_FMT_P010LE;
		if (pool.format!=AV_PIX_FMT_VAAPI || (!ten && pool.sw_format!=AV_PIX_FMT_NV12)
			|| pool.width<input.width || pool.height<input.height
			|| pool.width>4096 || pool.height>4096 || (pool.width|pool.height)&1
			|| !pool.device_ctx || pool.device_ctx->type!=AV_HWDEVICE_TYPE_VAAPI
			|| !pool.device_ctx->hwctx
			|| static_cast<const AVVAAPIDeviceContext*>(pool.device_ctx->hwctx)->display!=display)
			return false;
		n150_media::SdrMatrix matrix;
		if (!AvPlaneUpload::describe(input,matrix,true)) return false;
		if (glGetError()!=GL_NO_ERROR) return false;
		const Box crop{int(input.crop_left),int(input.crop_top),
			int(input.width-input.crop_left-input.crop_right),
			int(input.height-input.crop_top-input.crop_bottom)};
		const n150_ipc::Tag next{tag.generation,tag.serial+1,uint64_t(stamp)};
		// Hold a separate reference through the presentation acknowledgement,
		// even if the decoder itself encounters an asynchronous failure.
		held=av_frame_clone(&input);
		if (!held) return false;
		if (!source.acquire(display,*held,next,images)) {
			av_frame_free(&held);
			return false;
		}
		if (images.decoder!=display || images.display!=eglGetCurrentDisplay()
			|| images.pool!=input.hw_frames_ctx->buffer || !images.tag.equals(next)
			|| images.surface!=uintptr_t(input.data[3]) || !images.lease) return reject();
		// The pinned Haiku EGL driver has no CreateImage hook. When the
		// owner exports both names in the same GL share group, keep them
		// borrowed and never delete them. No fallback after an import error.
		const bool direct=images.textureY || images.textureUV;
		if (direct) {
			if (images.y || images.uv || images.textureY==images.textureUV
				|| !glIsTexture(images.textureY) || !glIsTexture(images.textureUV))
				return reject();
			ids[0]=images.textureY;
			ids[1]=images.textureUV;
		} else {
			if (!images.y || !images.uv || images.y==images.uv) return reject();
			glGenTextures(2,ids);
		}
		const auto bind=direct ? nullptr:videoImageStorage();
		if (!direct && !bind) return reject();
		for (unsigned i=0;i<2;++i) {
			if (!ids[i]) return reject();
			glActiveTexture(GL_TEXTURE1+i);
			glBindTexture(GL_TEXTURE_2D,ids[i]);
			if (bind) bind(GL_TEXTURE_2D,i?images.uv:images.y,nullptr);
			GLint width=0,height=0,format=0,immutable=0;
			glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&width);
			glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&height);
			glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&format);
			glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_FORMAT,&immutable);
			glBindTexture(GL_TEXTURE_2D,0);
			const int want=i ? (ten?GL_RG16UI:GL_RG8UI) : (ten?GL_R16UI:GL_R8UI);
			if (glGetError()!=GL_NO_ERROR || !immutable || width!=(pool.width>>i)
				|| height!=(pool.height>>i) || format!=want) return reject();
		}
		glActiveTexture(GL_TEXTURE0);
		const Planes planes{ids[0],ids[1],pool.width,pool.height,ten,matrix,0,
			input.color_range==AVCOL_RANGE_JPEG};
		if (!owner.offer(next,planes,crop,VideoPath::Shared)) {
			if (owner.state()==VideoState::Lost) return false;
			return reject();
		}
		tag=next;
		return true;
	}

	bool release(const VideoSwap& swap)
	{
		return held && !awaiting && !lost() && tag.equals(swap.frame) && owner.release(swap) && (awaiting=true);
	}
	bool cancel(n150_ipc::Tag token)
	{
		return held && !awaiting && !lost() && tag.equals(token) && owner.cancel(token) && (awaiting=true);
	}
	// Acknowledge only the AVBuffer from this exact decode, once.
	bool retired(const AVFrame& input)
	{
		// Keep the allocation and pool referenced through decoder retirement.
		// A bare AVBuffer address can be recycled immediately after unref.
		if (!held || !awaiting || lost() || !owner.onProducer() || !input.buf[0]
			|| held->buf[0]->buffer!=input.buf[0]->buffer || held->data[3]!=input.data[3]
			|| held->buf[0]->data!=input.buf[0]->data || held->format!=input.format
			|| held->width!=input.width || held->height!=input.height
			|| !input.hw_frames_ctx || held->hw_frames_ctx->buffer!=input.hw_frames_ctx->buffer
			|| held->hw_frames_ctx->data!=input.hw_frames_ctx->data) return false;
		return drop();
	}
private:
	bool reject() { drop(); return false; }
	bool drop()
	{
		glActiveTexture(GL_TEXTURE0);
		if (!images.textureY && !images.textureUV) glDeleteTextures(2,ids);
		if (glGetError()!=GL_NO_ERROR || !source.release(images)) {
			failed=true;
			return false;
		}
		ids[0]=ids[1]=0;
		images={};
		awaiting=false;
		av_frame_free(&held);
		return true;
	}
	VideoSession& owner;
	Source& source;
	ImageLease images;
	n150_ipc::Tag tag{};
	GLuint ids[2]{};
	AVFrame* held=nullptr;
	bool awaiting=false;
	bool failed=false;
};

} // namespace n150_gl
#endif
