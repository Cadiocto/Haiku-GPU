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
	// CachedImages retains one pair of EGL images and their immutable
	// texture siblings per slot, only for the lifetime of a fixed pool.
	enum class Sharing { Textures, Images, CachedImages };
	struct Traffic {
		uint64_t creates=0,destroys=0,cacheHits=0,cachedPairs=0;
	};
	const Traffic& traffic() const { return stats; }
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
			|| cfg.nb_surfaces<1 || cfg.nb_surfaces>64 || (held && !samePool(frames))
			|| (frames.sw_format!=AV_PIX_FMT_NV12 && frames.sw_format!=AV_PIX_FMT_P010LE)
			|| frames.width<2 || frames.height<2 || frames.width>4096 || frames.height>4096
			|| ((frames.width|frames.height)&1)) return false;
		int at=-1;
		for (int i=0;i<cfg.nb_surfaces;++i) {
			if (cfg.surface_ids[i]==VA_INVALID_SURFACE) return false;
			for (int j=0;j<i;++j) if (cfg.surface_ids[i]==cfg.surface_ids[j]) return false;
			if (cfg.surface_ids[i]==surface) {
				if (at>=0 || slots[i].surface!=VA_INVALID_SURFACE) return false;
				at=i;
			}
			const auto& s=slots[i];
			if (s.surface==surface || s.y==y || s.y==uv || s.uv==y || s.uv==uv
				|| s.views[0]==y || s.views[0]==uv || s.views[1]==y || s.views[1]==uv) return false;
		}
		if (at<0 || !validTexture(y,frames,0) || !validTexture(uv,frames,1)) return false;
		if (!held) {
			if (sharing!=Sharing::Textures) {
				if (sharing==Sharing::CachedImages && !(storage=videoImageStorage())) return false;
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
			width=frames.width;
			height=frames.height;
			format=frames.sw_format;
			fixed=&cfg;
			count=cfg.nb_surfaces;
			for (int i=0;i<count;++i) snapshot[i]=cfg.surface_ids[i];
		}
		slots[at]={surface,y,uv};
		return true;
	}

	bool acquire(VADisplay decoder,const AVFrame& frame,n150_ipc::Tag tag,ImageLease& out)
	{
		if (!current() || active.lease || sequence==UINT64_MAX || decoder!=va
			|| !tag.serial || !tag.generation || tag.ptsUs>INT64_MAX
			|| (previous.generation && (tag.generation==previous.generation
				? (tag.serial<=previous.serial || tag.ptsUs<=previous.ptsUs)
				: (tag.generation!=previous.generation+1 || tag.serial!=1)))
			|| !frame.hw_frames_ctx || frame.hw_frames_ctx->buffer!=held->buffer
			|| frame.hw_frames_ctx->data!=held->data
			|| !frame.buf[0] || !frame.buf[0]->buffer || frame.buf[0]->data!=frame.data[3]
			|| frame.format!=AV_PIX_FMT_VAAPI || uintptr_t(frame.data[3])>=VA_INVALID_SURFACE)
			return false;
		const auto id=VASurfaceID(uintptr_t(frame.data[3]));
		const auto& frames=*reinterpret_cast<const AVHWFramesContext*>(held->data);
		if (!samePool(frames)) return false;
		for (int i=0;i<count;++i) {
			auto& s=slots[i];
			if (s.surface!=id) continue;
			if (snapshot[i]!=id || !glIsTexture(s.y) || !glIsTexture(s.uv)) return false;
			ImageLease result{va,egl,held->buffer,id,tag};
			if (sharing==Sharing::Textures) {
				result.textureY=s.y;
				result.textureUV=s.uv;
			} else if (sharing==Sharing::CachedImages) {
				if (s.images[0]) {
					if (!glIsTexture(s.views[0]) || !glIsTexture(s.views[1])) return false;
					++stats.cacheHits;
				} else {
					if (!makeImages(s,s.images[0],s.images[1])) return false;
					glGenTextures(2,s.views);
					for (unsigned j=0;j<2;++j) {
						if (!s.views[j]) break;
						glBindTexture(GL_TEXTURE_2D,s.views[j]);
						storage(GL_TEXTURE_2D,s.images[j],nullptr);
					}
					glBindTexture(GL_TEXTURE_2D,0);
					if (glGetError()!=GL_NO_ERROR || !s.views[0] || !s.views[1]
						|| !validTexture(s.views[0],frames,0) || !validTexture(s.views[1],frames,1)) {
						if (!clear(s)) lost=true;
						return false;
					}
					++stats.cachedPairs;
				}
				result.textureY=s.views[0];
				result.textureUV=s.views[1];
			} else if (!makeImages(s,result.y,result.uv)) return false;
			result.lease=++sequence;
			out=active=result;
			return true;
		}
		return false;
	}

	bool release(const ImageLease& r)
	{
		if (!current() || !active.lease || r.lease!=active.lease || !r.tag.equals(active.tag)
			|| r.decoder!=va || r.display!=egl || r.pool!=held->buffer
			|| r.surface!=active.surface || r.y!=active.y || r.uv!=active.uv
			|| r.textureY!=active.textureY || r.textureUV!=active.textureUV
			|| !samePool(*reinterpret_cast<const AVHWFramesContext*>(held->data))) return false;
		if (sharing==Sharing::Images) {
			const auto y=drop(r.y),uv=drop(r.uv);
			if (!y || !uv) {
				lost=true;
				return false;
			}
		}
		previous=active.tag;
		active={};
		return true;
	}
	bool close()
	{
		if (lost || active.lease || (held && !current())) return false;
		for (auto& s:slots) {
			if (s.images[0] && !clear(s)) {
				lost=true;
				return false;
			}
			s={};
		}
		av_buffer_unref(&held);
		fixed=nullptr;
		previous={};
		count=0;
		return true;
	}
private:
	bool current() const {
		return held && !lost && writer==eglGetCurrentContext() && egl==eglGetCurrentDisplay();
	}
	struct Slot {
		VASurfaceID surface=VA_INVALID_SURFACE;
		GLuint y=0,uv=0;
		GLuint views[2]{};
		EGLImageKHR images[2]{};
	};
	// Reject shape, bit depth or ID changes before touching either image.
	// A mode change requires retirement, close and a new pool binding.
	bool samePool(const AVHWFramesContext& f) const
	{
		if (!fixed || f.hwctx!=fixed || f.format!=AV_PIX_FMT_VAAPI || f.sw_format!=format
			|| f.width!=width || f.height!=height || f.initial_pool_size!=count
			|| !fixed->surface_ids || fixed->nb_surfaces!=count || !f.device_ctx
			|| f.device_ctx->type!=AV_HWDEVICE_TYPE_VAAPI || !f.device_ctx->hwctx
			|| static_cast<const AVVAAPIDeviceContext*>(f.device_ctx->hwctx)->display!=va) return false;
		for (int i=0;i<count;++i) if (fixed->surface_ids[i]!=snapshot[i]) return false;
		return true;
	}
	static bool validTexture(GLuint id,const AVHWFramesContext& f,unsigned plane)
	{
		const bool ten=f.sw_format==AV_PIX_FMT_P010LE;
		const GLint type=plane ? (ten?GL_RG16UI:GL_RG8UI):(ten?GL_R16UI:GL_R8UI);
		GLint w=0,h=0,fmt=0,immutable=0,level=0,bound=0;
		glGetIntegerv(GL_TEXTURE_BINDING_2D,&bound);
		glBindTexture(GL_TEXTURE_2D,id);
		glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&w);
		glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&h);
		glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&fmt);
		glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_FORMAT,&immutable);
		glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_BASE_LEVEL,&level);
		glBindTexture(GL_TEXTURE_2D,GLuint(bound));
		return glGetError()==GL_NO_ERROR && immutable && !level && fmt==type
			&& w==(f.width>>plane) && h==(f.height>>plane);
	}
	bool makeImages(const Slot& s,EGLImageKHR& y,EGLImageKHR& uv)
	{
		const EGLint attrs[]={EGL_IMAGE_PRESERVED_KHR,EGL_TRUE,EGL_NONE};
		const auto image=[&](GLuint name) {
			auto result=create(egl,writer,EGL_GL_TEXTURE_2D_KHR,
				reinterpret_cast<EGLClientBuffer>(uintptr_t(name)),attrs);
			if (result) ++stats.creates;
			return result;
		};
		y=image(s.y);
		if (!y) return false;
		uv=image(s.uv);
		if (uv) return true;
		if (!drop(y)) lost=true;
		else y=nullptr;
		return false;
	}
	bool drop(EGLImageKHR image)
	{
		if (!destroy(egl,image)) return false;
		++stats.destroys;
		return true;
	}
	bool clear(Slot& s)
	{
		glDeleteTextures(2,s.views);
		if (glGetError()!=GL_NO_ERROR || !drop(s.images[0]) || !drop(s.images[1])) return false;
		s.views[0]=s.views[1]=0;
		s.images[0]=s.images[1]=nullptr;
		return true;
	}
	Traffic stats{};
	const AVVAAPIFramesContext* fixed=nullptr;
	VASurfaceID snapshot[64]{};
	int count=0,width=0,height=0;
	AVPixelFormat format=AV_PIX_FMT_NONE;
	PFNGLEGLIMAGETARGETTEXSTORAGEEXTPROC storage=nullptr;
	const Sharing sharing;
	Slot slots[64]{};
	AVBufferRef* held=nullptr;
	ImageLease active{};
	n150_ipc::Tag previous{};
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
