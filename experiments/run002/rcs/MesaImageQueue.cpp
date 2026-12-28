// SPDX-License-Identifier: MIT
#include "MesaImageQueue.h"
#include "../research/tl17-window/present/DesktopVideo.h"

namespace n150_gl {
namespace {
constexpr GLenum kPackInvertMesa=0x8758; // GL_MESA_pack_invert
bool extension(const char* name)
{
	GLint count=0;
	glGetIntegerv(GL_NUM_EXTENSIONS,&count);
	for (GLint i=0;i<count;++i) {
		const auto* s=reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS,i));
		if (s && std::string_view(s)==name) return true;
	}
	return false;
}
bool selected(Adapter requested)
{
	const char *driver,*renderer;
	return requested!=Adapter::Unknown && currentAdapter(driver,renderer)==requested;
}
bool completeFbo(GLuint& fbo,GLuint texture)
{
	glGenFramebuffers(1,&fbo);
	glBindFramebuffer(GL_FRAMEBUFFER,fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
	return fbo && glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE
		&& glGetError()==GL_NO_ERROR;
}
}

bool MesaImageQueue::current(EGLContext context) const
{
	return context!=EGL_NO_CONTEXT && eglGetCurrentContext()==context
		&& eglGetCurrentDisplay()==fDisplay;
}

bool MesaImageQueue::createWriter(EGLContext reader,Adapter adapter,uint32_t width,uint32_t height)
{
	const auto writer=eglGetCurrentContext();
	const auto display=eglGetCurrentDisplay();
	if (fLost || fWriter || !writer || !reader || writer==reader || !display || !width || width>1920
		|| !height || height>1200 || !selected(adapter) || glGetError()!=GL_NO_ERROR) return false;
	const auto* version=eglQueryString(display,EGL_VERSION);
	if (!version || std::string_view(version).substr(0,3)!="1.5") return false;
	const auto* extensions=eglQueryString(display,EGL_EXTENSIONS);
	if (!hasExtension(extensions,"EGL_KHR_gl_texture_2D_image")
		|| !hasExtension(extensions,"EGL_KHR_fence_sync")
		|| !hasExtension(extensions,"EGL_KHR_wait_sync")) return false;
	fWriter=writer;
	fReader=reader;
	fDisplay=display;
	fAdapter=adapter;
	fWidth=width; fHeight=height;
	glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
	const EGLAttrib attributes[]={EGL_IMAGE_PRESERVED,EGL_TRUE,EGL_NONE};
	for (auto& s:fSlots) {
		glGenTextures(1,&s.source);
		glBindTexture(GL_TEXTURE_2D,s.source);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
		glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
		if (!s.source || !completeFbo(s.writer,s.source)) { closeWriter(); return false; }
		s.image=eglCreateImage(display,writer,EGL_GL_TEXTURE_2D,
			reinterpret_cast<EGLClientBuffer>(uintptr_t(s.source)),attributes);
		if (!s.image) { closeWriter(); return false; }
	}
	glBindTexture(GL_TEXTURE_2D,0);
	glBindFramebuffer(GL_FRAMEBUFFER,0);
	glFlush();
	if (glGetError()==GL_NO_ERROR) return true;
	closeWriter();
	return false;
}

bool MesaImageQueue::attachReader(Target target,EGLContext compositor)
{
	if (!current(fReader) || fAttached || fLost || !selected(fAdapter)
		|| !extension("GL_EXT_EGL_image_storage") || glGetError()!=GL_NO_ERROR) return false;
	const auto import=reinterpret_cast<PFNGLEGLIMAGETARGETTEXSTORAGEEXTPROC>(
		eglGetProcAddress("glEGLImageTargetTexStorageEXT"));
	if (!import) return false;
	const auto surface=eglGetCurrentSurface(EGL_DRAW);
	if (target==Target::Compositor) {
		if (fWidth!=1920 || fHeight!=1200 || compositor==fWriter
			|| !fExchange.create(compositor,1920,1200)) return false;
	} else if (compositor) return false;
	else if (target==Target::Surface) {
		EGLint width=0,height=0;
		if (!surface || !eglQuerySurface(fDisplay,surface,EGL_WIDTH,&width)
			|| !eglQuerySurface(fDisplay,surface,EGL_HEIGHT,&height)
			|| uint32_t(width)!=fWidth || uint32_t(height)!=fHeight) return false;
	} else if (target!=Target::Desktop || !extension("GL_ARB_buffer_storage")
		|| !extension("GL_MESA_pack_invert")) return false;
	fCompositor=compositor;
	fTarget=target;
	fSurface=surface;
	fAttached=true;
	for (auto& s:fSlots) {
		glGenTextures(1,&s.sibling);
		glBindTexture(GL_TEXTURE_2D,s.sibling);
		import(GL_TEXTURE_2D,s.image,nullptr);
		if (!s.sibling || !completeFbo(s.reader,s.sibling)) { closeReader(); return false; }
		if (target==Target::Desktop) {
			const auto size=GLsizeiptr(fWidth)*fHeight*4;
			constexpr GLbitfield flags=GL_MAP_READ_BIT|GL_MAP_PERSISTENT_BIT|GL_MAP_COHERENT_BIT;
			glGenBuffers(1,&s.pack);
			glBindBuffer(GL_PIXEL_PACK_BUFFER,s.pack);
			glBufferStorage(GL_PIXEL_PACK_BUFFER,size,nullptr,flags);
			s.pixels=static_cast<uint8_t*>(glMapBufferRange(GL_PIXEL_PACK_BUFFER,0,size,flags));
			if (!s.pixels || glGetError()!=GL_NO_ERROR) { closeReader(); return false; }
		}
	}
	glBindTexture(GL_TEXTURE_2D,0);
	glBindFramebuffer(GL_FRAMEBUFFER,0);
	glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
	if (glGetError()==GL_NO_ERROR) return true;
	closeReader();
	return false;
}

bool MesaImageQueue::matches(Frame t,uint64_t serial)
{
	return fAttached && !fLost && t.owner==this && serial && t.serial==serial
		&& t.generation==slot(serial).generation && t.lease==slot(serial).lease;
}

bool MesaImageQueue::begin(uint64_t generation,Frame& out)
{
	if (!fAttached || !current(fWriter) || !generation || generation<fGeneration
		|| fDrawing || fLost || fLease==UINT64_MAX || fSent-fDone>=capacity) return false;
	auto& s=slot(fSent+1);
	glBindFramebuffer(GL_FRAMEBUFFER,s.writer);
	if (glGetError()!=GL_NO_ERROR) return lost();
	s.generation=generation;
	fDrawing=true;
	s.lease=++fLease;
	out={this,fSent+1,generation,s.lease};
	return true;
}

bool MesaImageQueue::cancel(Frame t)
{
	if (!fDrawing || !current(fWriter) || !matches(t,fSent+1)) return false;
	// Only the writer could have touched this slot. A new lease on that
	// context is ordered after any already issued drawing commands.
	fDrawing=false;
	return true;
}

bool MesaImageQueue::publish(Frame t,n150_render::Rect r)
{
	if (!fDrawing || !current(fWriter) || !matches(t,fSent+1)
		|| r.x<0 || r.y<0 || !r.width || !r.height
		|| uint64_t(r.x)+r.width>fWidth || uint64_t(r.y)+r.height>fHeight
		|| ((t.generation!=fGeneration || fTarget!=Target::Desktop)
			&& (r.width!=fWidth || r.height!=fHeight))) return false;
	auto& s=slot(t.serial);
	GLint bound=0;
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&bound);
	if (GLuint(bound)!=s.writer || glGetError()!=GL_NO_ERROR) return lost();
	s.produced=eglCreateSync(fDisplay,EGL_SYNC_FENCE,nullptr);
	glFlush();
	if (!s.produced || glGetError()!=GL_NO_ERROR) return lost();
	s.damage=r;
	fDrawing=false;
	fGeneration=t.generation;
	++fSent;
	return true;
}

bool MesaImageQueue::transfer(Frame t)
{
	const bool handoff=fTarget==Target::Compositor;
	if ((handoff && fExchange.state()!=State::Idle)
		|| !current(fReader) || fRead==fSent || !matches(t,fRead+1)
		|| eglGetCurrentSurface(EGL_DRAW)!=fSurface) return false;
	auto& s=slot(t.serial);
	if (!eglWaitSync(fDisplay,s.produced,0)) return lost();
	if (handoff && !fExchange.begin()) return lost();
	glBindFramebuffer(GL_READ_FRAMEBUFFER,s.reader);
	glReadBuffer(GL_COLOR_ATTACHMENT0);
	if (fTarget!=Target::Desktop) {
		// DesktopVideo samples logical row 0 at texture coordinate y=0.
		// Flip inside the GL blit, without downloading an intermediate RGB.
		if (!handoff) glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);
		glDisable(GL_SCISSOR_TEST);
		glDisable(GL_FRAMEBUFFER_SRGB);
		glBlitFramebuffer(0,0,fWidth,fHeight,0,handoff?fHeight:0,fWidth,handoff?0:fHeight,
			GL_COLOR_BUFFER_BIT,GL_NEAREST);
		if (glGetError()!=GL_NO_ERROR) return lost();
		if (handoff) {
			if (!fExchange.publish(fOutputTicket)) return lost();
			fOutput=t;
		} else if (!eglSwapBuffers(fDisplay,fSurface)) return lost();
	} else {
		// Read just this frame's rectangle, densely packed in top-down
		// order. Never let a consumer access it before the EGL fence.
		const auto& r=s.damage;
		glBindBuffer(GL_PIXEL_PACK_BUFFER,s.pack);
		glPixelStorei(GL_PACK_ALIGNMENT,4);
		glPixelStorei(GL_PACK_ROW_LENGTH,0);
		glPixelStorei(GL_PACK_SKIP_ROWS,0);
		glPixelStorei(GL_PACK_SKIP_PIXELS,0);
		glPixelStorei(kPackInvertMesa,GL_TRUE);
		glReadPixels(r.x,fHeight-r.y-r.height,r.width,r.height,GL_BGRA,GL_UNSIGNED_BYTE,nullptr);
		glPixelStorei(kPackInvertMesa,GL_FALSE);
		glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
		if (glGetError()!=GL_NO_ERROR) return lost();
		fBytes+=uint64_t(r.width)*r.height*4;
	}
	s.consumed=eglCreateSync(fDisplay,EGL_SYNC_FENCE,nullptr);
	glFlush();
	if (!s.consumed || glGetError()!=GL_NO_ERROR) return lost();
	++fRead;
	return true;
}

bool MesaImageQueue::outputMatches(Frame t) const
{
	return fAttached && !fLost && fTarget==Target::Compositor && t.owner==this
		&& t.serial==fOutput.serial && t.generation==fOutput.generation
		&& t.lease && t.lease==fOutput.lease;
}

bool MesaImageQueue::present(Frame t,DesktopVideo& desktop,unsigned angle,const VideoView* video)
{
	if (!outputMatches(t) || !current(fCompositor) || (angle!=90 && angle!=270)
		|| fExchange.state()!=State::Ready || !selected(fAdapter)) return false;
	// DesktopVideo checks the surface, generation and visibility before
	// accepting the source. Never swap a partially drawn or stale frame.
	if (!desktop.draw(fExchange,fOutputTicket,t.generation,int(angle),video)) {
		if (fExchange.state()==State::Lost) return lost();
		return false;
	}
	return eglSwapBuffers(fDisplay,eglGetCurrentSurface(EGL_DRAW)) || lost();
}

bool MesaImageQueue::skip(Frame t)
{
	if (!outputMatches(t) || !current(fCompositor) || fExchange.state()!=State::Ready)
		return false;
	return (fExchange.read(fOutputTicket) && fExchange.finish(fOutputTicket)) || lost();
}

bool MesaImageQueue::reclaim(Frame t)
{
	if (!outputMatches(t) || !current(fReader)) return false;
	if (!fExchange.reclaim(fOutputTicket)) {
		if (fExchange.state()==State::Lost) return lost();
		return false;
	}
	fOutput={};
	fOutputTicket={};
	return true;
}

MesaImageQueue::Result MesaImageQueue::poll(Frame t)
{
	if (fLost) return Result::Lost;
	if (!current(fReader) || fDone==fRead || !matches(t,fDone+1)) return Result::Stale;
	auto& s=slot(t.serial);
	if (!s.ready) {
		const auto result=eglClientWaitSync(fDisplay,s.consumed,0,0);
		if (result==EGL_TIMEOUT_EXPIRED) return Result::Pending;
		if (result!=EGL_CONDITION_SATISFIED || !eglDestroySync(fDisplay,s.consumed)
			|| !eglDestroySync(fDisplay,s.produced)) { lost(); return Result::Lost; }
		s.produced=s.consumed=EGL_NO_SYNC;
		s.ready=true;
	}
	return Result::Submitted;
}

MesaImageQueue::Result MesaImageQueue::retireSurface(Frame t)
{
	if (fTarget==Target::Desktop) return Result::Stale;
	const auto state=poll(t);
	if (state!=Result::Submitted) return state;
	slot(t.serial).ready=false;
	++fDone;
	return Result::Submitted;
}

MesaImageQueue::Result MesaImageQueue::deliver(Frame t,n150_render::DesktopQueue& queue,
	n150_render::Surface logical,n150_render::DesktopQueue::Ticket& out)
{
	if (fTarget!=Target::Desktop || !logical.valid() || logical.width!=1920 || logical.height!=1200)
		return Result::Stale;
	// A partial update relies on the preceding contents of this exact
	// logical mapping and queue. Require a full new generation to rebind.
	if (t.generation==fDelivered && (fDesktop!=&queue || logical.pixels!=fLogical.pixels
		|| logical.pitch!=fLogical.pitch || logical.bytes!=fLogical.bytes)) return Result::Stale;
	const auto state=poll(t);
	if (state!=Result::Submitted) return state;
	n150_render::DesktopQueue::Ticket ticket{};
	if (!queue.begin(logical,t.generation,ticket)) return Result::Busy;
	auto& s=slot(t.serial);
	const auto& r=s.damage;
	n150_render::Surface source{s.pixels,size_t(r.width)*r.height*4,r.width,r.height,r.width*4};
	// copy() is synchronous. The desktop continues to own the logical
	// surface and its receipt after this PBO is returned to the producer.
	if (!queue.copy(ticket,r.x,r.y,source,{0,0,r.width,r.height}) || !queue.submit(ticket)) {
		queue.cancel(ticket);
		lost();
		return Result::Lost;
	}
	fDelivered=t.generation;
	fDesktop=&queue;
	fLogical=logical;
	out=ticket;
	s.ready=false;
	++fDone;
	return Result::Submitted;
}

bool MesaImageQueue::closeReader()
{
	if (!current(fReader) || !fAttached || fDrawing || fSent!=fDone || fLost) return false;
	if (fTarget==Target::Compositor) {
		if (fExchange.state()!=State::Idle) return false;
		if (!fExchange.destroy()) return lost();
	}
	bool ok=true;
	for (auto& s:fSlots) {
		if (s.pixels) {
			glBindBuffer(GL_PIXEL_PACK_BUFFER,s.pack);
			ok=(glUnmapBuffer(GL_PIXEL_PACK_BUFFER)==GL_TRUE) && ok;
		}
		glDeleteBuffers(1,&s.pack);
		glDeleteFramebuffers(1,&s.reader);
		glDeleteTextures(1,&s.sibling);
		s.reader=s.sibling=s.pack=0;
		s.pixels=nullptr;
	}
	fAttached=false;
	fCompositor=EGL_NO_CONTEXT;
	fDesktop=nullptr;
	fLogical={};
	fDelivered=fGeneration=0;
	return (glGetError()==GL_NO_ERROR && ok) || lost();
}

bool MesaImageQueue::closeWriter()
{
	if (!current(fWriter) || fAttached || fDrawing || fSent!=fDone || fLost) return false;
	bool ok=true;
	for (auto& s:fSlots) {
		if (s.image) ok=eglDestroyImage(fDisplay,s.image) && ok;
		glDeleteFramebuffers(1,&s.writer);
		glDeleteTextures(1,&s.source);
		s={};
	}
	fWriter=fReader=EGL_NO_CONTEXT;
	fDisplay=EGL_NO_DISPLAY;
	fGeneration=0;
	return (glGetError()==GL_NO_ERROR && ok) || lost();
}
}
