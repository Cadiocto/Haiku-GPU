// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_MESA_IMAGE_QUEUE_H
#define RENKU_RUN002_MESA_IMAGE_QUEUE_H
#include "RcsGlExchange.h"
#include "../app_server/N150TiledRenderer.h"

namespace n150_gl {
class DesktopVideo;
struct VideoView;

// Caller serializes access and dedicates both GL contexts to this queue.
// The contexts may have entirely independent GL object namespaces. An
// EGLImage is portable between these contexts, not between processes.
class MesaImageQueue {
public:
	static constexpr unsigned capacity=3;
	enum class Target { Surface, Desktop, Compositor };
	enum class Result { Stale, Pending, Busy, Submitted, Lost };
	struct Frame {
		const MesaImageQueue* owner;
		uint64_t serial,generation,lease;
	};
	MesaImageQueue()=default;
	MesaImageQueue(const MesaImageQueue&)=delete;
	MesaImageQueue& operator=(const MesaImageQueue&)=delete;

	// Each method runs in the named context. Require the exact requested
	// Mesa adapter on both sides. A renderer name never retires an RCS job.
	bool createWriter(EGLContext reader,Adapter,uint32_t width,uint32_t height);
	// For Compositor, supply a third GL context sharing the reader's
	// namespace. It consumes the top-down texture with DesktopVideo.
	bool attachReader(Target,EGLContext compositor=EGL_NO_CONTEXT);
	bool begin(uint64_t generation,Frame&); // binds the writer FBO
	bool cancel(Frame); // discard before publication only
	bool publish(Frame,n150_render::Rect); // damage in logical top-down coordinates
	bool transfer(Frame); // reader queues an EGL wait and blit or bounded PBO read
	// Only the third context draws or skips. Reader reclaims the
	// intermediate texture separately from the input EGLImage.
	bool present(Frame,DesktopVideo&,unsigned angle,const VideoView*);
	bool skip(Frame);
	bool reclaim(Frame);
	// Releases the input image only. No display or scanout guarantee.
	Result retireSurface(Frame);
	Result deliver(Frame,n150_render::DesktopQueue&,n150_render::Surface,
		n150_render::DesktopQueue::Ticket&);
	bool closeReader();
	bool closeWriter();
	bool failed() const { return fLost; }
	uint64_t downloadBytes() const { return fBytes; }

private:
	struct Slot {
		GLuint source=0,writer=0,sibling=0,reader=0,pack=0;
		EGLImage image=EGL_NO_IMAGE;
		EGLSync produced=EGL_NO_SYNC,consumed=EGL_NO_SYNC;
		uint8_t* pixels=nullptr;
		uint64_t generation=0,lease=0;
		n150_render::Rect damage{};
		bool ready=false;
	};
	Slot fSlots[capacity]{};
	Exchange fExchange;
	Frame fOutput{};
	Ticket fOutputTicket{};
	EGLContext fCompositor=EGL_NO_CONTEXT;
	n150_render::DesktopQueue* fDesktop=nullptr;
	n150_render::Surface fLogical{};
	uint64_t fDelivered=0,fLease=0;
	Slot& slot(uint64_t serial) { return fSlots[(serial-1)%capacity]; }
	EGLDisplay fDisplay=EGL_NO_DISPLAY;
	EGLContext fWriter=EGL_NO_CONTEXT,fReader=EGL_NO_CONTEXT;
	EGLSurface fSurface=EGL_NO_SURFACE;
	Adapter fAdapter=Adapter::Unknown;
	Target fTarget=Target::Surface;
	uint32_t fWidth=0,fHeight=0;
	uint64_t fSent=0,fRead=0,fDone=0,fGeneration=0,fBytes=0;
	bool fAttached=false,fDrawing=false,fLost=false;
	bool current(EGLContext) const;
	bool matches(Frame,uint64_t serial);
	bool outputMatches(Frame) const;
	Result poll(Frame);
	bool lost() { fLost=true; return false; }
};
}
#endif
