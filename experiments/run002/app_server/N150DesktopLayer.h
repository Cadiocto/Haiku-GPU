// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_DESKTOP_LAYER_H
#define RENKU_N150_DESKTOP_LAYER_H

#include "N150TiledRenderer.h"
#include "N150VideoSession.h"

namespace n150_gl {

// Transfer completed app_server damage to one persistent logical desktop
// texture. No front-buffer writes or CPU rotation. A separate display owner
// composites the resulting ticket, including any visible video, exactly once.
// Call on the writer thread while holding read access to the damaged spans.
// Do not wait, swap or acknowledge under app_server's overlay lock.
class DesktopLayer {
	using Queue=n150_render::DesktopQueue;
	using Rect=n150_render::Rect;
	using Surface=n150_render::Surface;
public:
	DesktopLayer()=default;
	DesktopLayer(const DesktopLayer&)=delete;
	DesktopLayer& operator=(const DesktopLayer&)=delete;
	bool open(EGLContext reader)
	{
		if (lost || writer || !desk.create(reader,1920,1200)) return false;
		writer=eglGetCurrentContext();
		return true;
	}
	bool publish(const Queue& queue,Surface logical,Surface front,unsigned rotation,
		uint64_t output,Queue::Completion completion,const Rect* damage,
		unsigned count,Ticket& ticket)
	{
		if (lost || !writer || writer!=eglGetCurrentContext() || !output
			|| output<generation || output==UINT64_MAX || (rotation!=90 && rotation!=270)
			|| logical.width!=1920 || logical.height!=1200 || logical.pitch!=7680
			|| front.width!=1200 || front.height!=1920 || front.pitch!=4800
			|| (count && !damage) || count>256 || desk.state()!=State::Idle
			|| !queue.canReadCompleted(logical,front,rotation,output,completion)) return false;
		// A new binding must supply every pixel. Existing bindings allow
		// an empty set for video-only updates and exact disjoint clips.
		if (output!=generation) {
			if (count!=1 || damage[0].x || damage[0].y
				|| damage[0].width!=1920 || damage[0].height!=1200) return false;
		} else if (ptr!=uintptr_t(logical.pixels) || panel!=uintptr_t(front.pixels)
			|| rotation!=angle) return false;
		uint64_t bytes=0;
		for (unsigned i=0;i<count;++i) {
			const auto r=damage[i];
			if (r.x<0 || r.y<0 || !r.width || !r.height || r.width>1920 || r.height>1200
				|| unsigned(r.x)>1920-r.width || unsigned(r.y)>1200-r.height) return false;
			bytes+=4*r.width*r.height;
		}
		if (bytes>UINT64_MAX-uploaded || glGetError()!=GL_NO_ERROR || !desk.begin()) return false;
		if (count) {
			// Exchange owns the attached RGBA8 target. Never depend on
			// texture bindings left behind by a decoder or caller.
			GLint name=0;
			glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,
				GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&name);
			if (!name || glGetError()!=GL_NO_ERROR) return fail();
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D,GLuint(name));
			glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
			glPixelStorei(GL_UNPACK_ALIGNMENT,4);
			glPixelStorei(GL_UNPACK_SKIP_ROWS,0);
			glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
			glPixelStorei(GL_UNPACK_ROW_LENGTH,1920);
			for (unsigned i=0;i<count;++i) {
				const auto& r=damage[i];
				glTexSubImage2D(GL_TEXTURE_2D,0,r.x,r.y,r.width,r.height,GL_BGRA,
					GL_UNSIGNED_BYTE,logical.pixels+size_t(r.y)*logical.pitch+4*r.x);
			}
			glPixelStorei(GL_UNPACK_ROW_LENGTH,0);
			glBindTexture(GL_TEXTURE_2D,0);
			if (glGetError()!=GL_NO_ERROR) return fail();
		}
		if (!desk.publish(ticket)) return fail();
		generation=output;
		angle=rotation;
		ptr=uintptr_t(logical.pixels);
		panel=uintptr_t(front.pixels);
		uploaded+=bytes;
		return true;
	}

	bool draw(VideoSession& session,Ticket scene,uint64_t output,n150_ipc::Tag frame,
		int64_t mediaUs,Box target,const Box* visible,unsigned count,unsigned opacity=255)
	{
		return !lost && output==generation && session.draw(desk,scene,output,
			angle,frame,mediaUs,target,visible,count,opacity);
	}
	bool restore(VideoSession& session,Ticket scene,uint64_t output)
	{
		return !lost && output==generation && session.restore(desk,scene,output,angle);
	}
	bool reclaim(Ticket scene) { return !lost && desk.reclaim(scene); }
	bool close()
	{
		if (lost || !desk.destroy()) return false;
		writer=EGL_NO_CONTEXT;
		ptr=panel=generation=0;
		return true;
	}
	State state() const { return lost?State::Lost:desk.state(); }
	uint64_t uploadBytes() const { return uploaded; }
private:
	bool fail() { lost=true; return false; }
	EGLContext writer=EGL_NO_CONTEXT;
	Exchange desk;
	uint64_t generation=0,uploaded=0;
	uintptr_t ptr=0,panel=0;
	unsigned angle=0;
	bool lost=false;
};

} // namespace n150_gl
#endif
