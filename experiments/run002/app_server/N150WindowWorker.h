// SPDX-License-Identifier: MIT
#pragma once
#include "N150DirectWorker.h"

namespace n150_gl {
// One private stream and one UI sink. The pbuffer is logical, so the system
// desktop retains sole ownership of the panel rotation. Copying a completed
// image to the sink is independent of scanout and never generates a receipt.
// Both BBitmaps remain allocated throughout the worker lifetime. Only the
// worker writes them. Read the full bitmap at least once per target and
// buffer, then transfer just the changing picture, keeping opaque black bars.
class WindowReadback {
public:
	void geometry(Box target)
	{
		// DesktopVideo samples logical 2*d+1, even on odd crop edges.
		Box next{target.x/2,target.y/2,(target.x+target.w)/2-target.x/2,
			(target.y+target.h)/2-target.y/2};
		if (next.x!=area.x || next.y!=area.y || next.w!=area.w || next.h!=area.h) {
			area=next;
			known[0]=known[1]=nullptr;
		}
	}
	Box region(void* pixels) const
	{
		if (pixels && area.w>0 && area.h>0 && (known[0]==pixels || known[1]==pixels))
			return area;
		return {0,0,windowWidth,windowHeight};
	}
	void copied(void* pixels)
	{
		if (known[0]!=pixels && known[1]!=pixels) {
			known[1]=known[0];
			known[0]=pixels;
		}
	}
private:
	void* known[2]{};
	Box area{};
};

template<class Sink>
class WindowWorker {
public:
	explicit WindowWorker(Sink& target):sink(target){}
	WindowWorker(const WindowWorker&)=delete;
	WindowWorker& operator=(const WindowWorker&)=delete;
	const VideoTraffic& traffic() const { return session.traffic(); }
	int run(int argc,char** argv,Adapter required=Adapter::Iris)
	{
		if (argc!=2 || !argv || !argv[1] || strcmp(argv[1],"--direct") || display
			|| !open(required)) return 1;
		return n150_direct::runTransfer<true>(argc,argv,session,desk,*this);
	}
	bool read() { return eglMakeCurrent(display,output,output,reader); }
	bool write() { return eglMakeCurrent(display,scratch,scratch,writer); }
	bool snapshot(n150_direct::Scene& scene,n150_ipc::Tag)
	{
		const auto picture=session.picture();
		if (picture.w<1 || picture.h<1 || !desk.begin()) return false;
		// Exchange owns one persistent texture. Only the video changes.
		if (!backgroundReady) {
			glDisable(GL_SCISSOR_TEST);
			glClearColor(0,0,0,1);
			glClear(GL_COLOR_BUFFER_BIT);
			backgroundReady=true;
		}
		if (!desk.publish(scene.desktop)) return false;
		// Fit the visible picture, excluding codec padding. Black bars
		// are local to the application, never a desktop snapshot.
		int w=1920,h=1200;
		if (picture.w*1200>picture.h*1920) h=1920*picture.h/picture.w;
		else w=1200*picture.w/picture.h;
		scene.output=1;
		scene.angle=0;
		scene.target={(1920-w)/2,(1200-h)/2,w,h};
		scene.count=1;
		scene.visible[0]=scene.target;
		if (w<=0 || h<=0) return false;
		bitmap.geometry(scene.target);
		return true;
	}
	bool copy(n150_ipc::Tag tag,VideoSwap& ticket)
	{
		void* dst=sink.bits();
		const Box region=bitmap.region(dst);
		if (copied.serial || !session.copyWindow(tag,dst,sink.size(),ticket,region)) return false;
		bitmap.copied(dst);
		damage=region;
		copied=tag;
		return true;
	}
	bool publish(n150_ipc::Tag tag)
	{
		if (!copied.serial || !copied.equals(tag)) return false;
		copied={};
		return sink.publish(tag,damage);
	}
	bool close()
	{
		return sink.close() && desk.destroy() && read() && session.close()
			&& eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)
			&& eglDestroyContext(display,reader) && eglDestroyContext(display,writer)
			&& eglDestroySurface(display,output) && eglDestroySurface(display,scratch)
			&& eglTerminate(display) && eglReleaseThread();
	}
private:
	bool open(Adapter required)
	{
		if (!loadEgl() || !sink.checkLibraries()) return false;
		display=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
		if (!display || !eglInitialize(display,nullptr,nullptr) || !eglBindAPI(EGL_OPENGL_API))
			return false;
		const EGLint spec[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
			EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
		EGLConfig config{};
		EGLint count=0;
		if (!eglChooseConfig(display,spec,&config,1,&count) || count!=1) return false;
		const EGLint attrs[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
			EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
		const EGLint screen[]={EGL_WIDTH,windowWidth,EGL_HEIGHT,windowHeight,EGL_NONE};
		const EGLint tiny[]={EGL_WIDTH,4,EGL_HEIGHT,4,EGL_NONE};
		writer=eglCreateContext(display,config,EGL_NO_CONTEXT,attrs);
		if (!writer) return false;
		reader=eglCreateContext(display,config,writer,attrs);
		output=eglCreatePbufferSurface(display,config,screen);
		scratch=eglCreatePbufferSurface(display,config,tiny);
		return reader && output && scratch && read() && loadGl()
			&& session.start(writer,1,required,true,true) && write()
			&& desk.create(reader,1920,1200) && sink.open();
	}
	Sink& sink;
	WindowReadback bitmap;
	Box damage{};
	n150_ipc::Tag copied{};
	bool backgroundReady=false;
	VideoSession session;
	Exchange desk;
	EGLDisplay display=EGL_NO_DISPLAY;
	EGLSurface output=EGL_NO_SURFACE,scratch=EGL_NO_SURFACE;
	EGLContext writer=EGL_NO_CONTEXT,reader=EGL_NO_CONTEXT;
};
}
