// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_VIDEO_IMAGES_H
#define RENKU_N150_VIDEO_IMAGES_H
#include "N150VideoImport.h"

namespace n150_gl {

// The pool owner supplies already-backed VLD textures, not GL names from
// Media Kit. Both handles must belong to this EGL context's share group.
// Neither FFmpeg nor a CPU readback is used to create storage here.
class VideoImages {
public:
	enum class Sharing { Textures, Images };
	explicit VideoImages(Sharing path=Sharing::Textures):sharing(path) {}
	VideoImages(const VideoImages&)=delete;
	VideoImages& operator=(const VideoImages&)=delete;

	// Register one member of a fixed pool. Owner serializes registration,
	// decode, acquisition and teardown. Names cannot change while registered.
	bool bind(VADisplay decoder,AVBufferRef* pool,VASurfaceID surface,GLuint y,GLuint uv)
	{
		auto context=eglGetCurrentContext();
		auto display=eglGetCurrentDisplay();
		if (lost || active.lease || !context || !display || !decoder || !pool
			|| !pool->buffer || !pool->data || pool->size<sizeof(AVHWFramesContext)
			|| surface==VA_INVALID_SURFACE || !y || !uv || y==uv
			|| !glIsTexture(y) || !glIsTexture(uv) || glGetError()!=GL_NO_ERROR
			|| (held && (held->buffer!=pool->buffer || held->data!=pool->data
				|| decoder!=va || context!=writer || display!=egl))) return false;
		const auto& frames=*reinterpret_cast<const AVHWFramesContext*>(pool->data);
		if (frames.format!=AV_PIX_FMT_VAAPI || !frames.hwctx || !frames.device_ctx
			|| frames.device_ctx->type!=AV_HWDEVICE_TYPE_VAAPI || !frames.device_ctx->hwctx
			|| static_cast<const AVVAAPIDeviceContext*>(frames.device_ctx->hwctx)->display!=decoder)
			return false;
		const auto& cfg=*static_cast<const AVVAAPIFramesContext*>(frames.hwctx);
		if (!cfg.surface_ids || cfg.nb_surfaces!=frames.initial_pool_size
			|| cfg.nb_surfaces<1 || cfg.nb_surfaces>64) return false;
		int at=-1;
		for (int i=0;i<cfg.nb_surfaces;++i) {
			if (cfg.surface_ids[i]==surface) {
				if (at>=0 || slots[i].surface!=VA_INVALID_SURFACE) return false;
				at=i;
			}
			const auto& s=slots[i];
			if (s.surface==surface || s.y==y || s.y==uv || s.uv==y || s.uv==uv) return false;
		}
		if (at<0) return false;
		if (!held) {
			if (sharing==Sharing::Images) {
				const auto* extensions=eglQueryString(display,EGL_EXTENSIONS);
				if (!hasExtension(extensions,"EGL_KHR_image_base")
					|| !hasExtension(extensions,"EGL_KHR_gl_texture_2D_image")) return false;
				create=reinterpret_cast<PFNEGLCREATEIMAGEKHRPROC>(eglGetProcAddress("eglCreateImageKHR"));
				destroy=reinterpret_cast<PFNEGLDESTROYIMAGEKHRPROC>(eglGetProcAddress("eglDestroyImageKHR"));
				if (!create || !destroy) return false;
			}
			if (!(held=av_buffer_ref(pool))) return false;
			va=decoder;
			egl=display;
			writer=context;
		}
		slots[at]={surface,y,uv};
		return true;
	}

	bool acquire(VADisplay decoder,const AVFrame& frame,n150_ipc::Tag tag,ImageLease& out)
	{
		if (!current() || active.lease || sequence==UINT64_MAX || decoder!=va
			|| !tag.serial || !tag.generation || tag.ptsUs>INT64_MAX
			|| !frame.hw_frames_ctx || frame.hw_frames_ctx->buffer!=held->buffer
			|| frame.hw_frames_ctx->data!=held->data
			|| !frame.buf[0] || frame.buf[0]->data!=frame.data[3]
			|| frame.format!=AV_PIX_FMT_VAAPI || uintptr_t(frame.data[3])>=VA_INVALID_SURFACE)
			return false;
		const auto id=VASurfaceID(uintptr_t(frame.data[3]));
		const auto& frames=*reinterpret_cast<const AVHWFramesContext*>(held->data);
		const auto* cfg=static_cast<const AVVAAPIFramesContext*>(frames.hwctx);
		if (!cfg || !cfg->surface_ids || cfg->nb_surfaces!=frames.initial_pool_size
			|| cfg->nb_surfaces<1 || cfg->nb_surfaces>64) return false;
		for (int i=0;i<cfg->nb_surfaces;++i) {
			const auto& s=slots[i];
			if (s.surface!=id) continue;
			if (cfg->surface_ids[i]!=id || !glIsTexture(s.y) || !glIsTexture(s.uv)) return false;
			if (sharing==Sharing::Textures) {
				out=active={va,egl,held->buffer,id,tag,++sequence,nullptr,nullptr,s.y,s.uv};
				return true;
			}
			const EGLint attrs[]={EGL_IMAGE_PRESERVED_KHR,EGL_TRUE,EGL_NONE};
			auto image=[&](GLuint name) {
				return create(egl,writer,EGL_GL_TEXTURE_2D_KHR,
					reinterpret_cast<EGLClientBuffer>(uintptr_t(name)),attrs);
			};
			const auto y=image(s.y);
			if (!y) return false;
			const auto uv=image(s.uv);
			if (!uv) {
				if (!destroy(egl,y)) lost=true;
				return false;
			}
			out=active={va,egl,held->buffer,id,tag,++sequence,y,uv};
			return true;
		}
		return false;
	}

	bool release(const ImageLease& r)
	{
		if (!current() || !active.lease || r.lease!=active.lease || !r.tag.equals(active.tag)
			|| r.decoder!=va || r.display!=egl || r.pool!=held->buffer
			|| r.surface!=active.surface || r.y!=active.y || r.uv!=active.uv
			|| r.textureY!=active.textureY || r.textureUV!=active.textureUV) return false;
		if (sharing==Sharing::Images) {
			const auto y=destroy(egl,r.y),uv=destroy(egl,r.uv);
			if (!y || !uv) {
				lost=true;
				return false;
			}
		}
		active={};
		return true;
	}
	bool close()
	{
		if (lost || active.lease || (held && !current())) return false;
		av_buffer_unref(&held);
		for (auto& s:slots) s={};
		return true;
	}
private:
	bool current() const {
		return held && !lost && writer==eglGetCurrentContext() && egl==eglGetCurrentDisplay();
	}
	struct Slot { VASurfaceID surface=VA_INVALID_SURFACE; GLuint y=0,uv=0; };
	const Sharing sharing;
	Slot slots[64]{};
	AVBufferRef* held=nullptr;
	ImageLease active{};
	uint64_t sequence=0;
	bool lost=false;
	EGLDisplay egl=EGL_NO_DISPLAY;
	EGLContext writer=EGL_NO_CONTEXT;
	VADisplay va=nullptr;
	PFNEGLCREATEIMAGEKHRPROC create=nullptr;
	PFNEGLDESTROYIMAGEKHRPROC destroy=nullptr;
};
}
#endif
