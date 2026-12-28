// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RCS_GL_EXCHANGE_H
#define RENKU_RUN002_RCS_GL_EXCHANGE_H
#define GL_GLEXT_PROTOTYPES 1
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/glcorearb.h>
#include <stdint.h>
#include <string_view>

namespace n150_gl {
enum class Adapter { Unknown, Software, Iris };

inline bool hasExtension(const char* list,std::string_view wanted)
{
	if (!list || wanted.empty()) return false;
	std::string_view values(list);
	for (;;) {
		const auto end=values.find(' ');
		if (values.substr(0,end)==wanted) return true;
		if (end==values.npos) return false;
		values.remove_prefix(end+1);
	}
}

// A driver selection check only. Physical 46D4 identity, a matching kernel
// RCS receipt and ownership still have to be established independently.
inline Adapter currentAdapter(const char*& driver,const char*& renderer)
{
	driver=renderer=nullptr;
	const auto display=eglGetCurrentDisplay();
	if (display==EGL_NO_DISPLAY || eglGetCurrentContext()==EGL_NO_CONTEXT)
		return Adapter::Unknown;
#ifdef __HAIKU__
	// The pinned haiku EGL frontend has no MESA_query_driver. Its private
	// query uses the current Iris pipe_screen's own retained render fd.
	using DeviceCode=uint32_t (*)();
	const auto deviceCode=reinterpret_cast<DeviceCode>(
		eglGetProcAddress("eglRenkuIrisCurrentDeviceV1"));
	if (deviceCode && deviceCode()==UINT32_C(0x808646d4)) {
		renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
		const auto* vendor=reinterpret_cast<const char*>(glGetString(GL_VENDOR));
		if (!renderer || !vendor || std::string_view(vendor)!="Intel"
			|| std::string_view(renderer).find("Mesa Intel")!=0) return Adapter::Unknown;
		driver="iris";
		return Adapter::Iris;
	}
#endif
	if (!hasExtension(eglQueryString(EGL_NO_DISPLAY,EGL_EXTENSIONS),"EGL_EXT_device_query")
		|| !hasExtension(eglQueryString(display,EGL_EXTENSIONS),"EGL_MESA_query_driver"))
		return Adapter::Unknown;
	const auto getDriver=reinterpret_cast<PFNEGLGETDISPLAYDRIVERNAMEPROC>(
		eglGetProcAddress("eglGetDisplayDriverName"));
	const auto queryDisplay=reinterpret_cast<PFNEGLQUERYDISPLAYATTRIBEXTPROC>(
		eglGetProcAddress("eglQueryDisplayAttribEXT"));
	const auto queryDevice=reinterpret_cast<PFNEGLQUERYDEVICESTRINGEXTPROC>(
		eglGetProcAddress("eglQueryDeviceStringEXT"));
	EGLAttrib device=0;
	if (!getDriver || !queryDisplay || !queryDevice
		|| !queryDisplay(display,EGL_DEVICE_EXT,&device) || !device) return Adapter::Unknown;
	const auto* ext=queryDevice(reinterpret_cast<EGLDeviceEXT>(device),EGL_EXTENSIONS);
	driver=getDriver(display);
	renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
	const auto* vendor=reinterpret_cast<const char*>(glGetString(GL_VENDOR));
	if (!ext || !renderer || !driver || !vendor) return Adapter::Unknown;
	const bool software=hasExtension(ext,"EGL_MESA_device_software");
	if (software && std::string_view(renderer).find("llvmpipe (")==0
		&& std::string_view(driver)=="swrast") return Adapter::Software;
#ifndef __HAIKU__
	if (!software && std::string_view(driver)=="iris" && std::string_view(vendor)=="Intel"
		&& std::string_view(renderer).find("Mesa Intel")==0) return Adapter::Iris;
#endif
	return Adapter::Unknown;
}

// One single-threaded handoff between two contexts in the same share
// group. The caller serializes access and keeps both contexts alive.
// A ticket names the exact production of one texture. The receiving
// context queues a server wait, without a synchronous CPU pixel transfer.
// A second fence protects the next producer from overwriting a live read.
struct Ticket { GLuint texture; uint64_t serial; };
enum class State { Empty, Idle, Drawing, Ready, Reading, Draining, Lost };

class Exchange {
public:
	Exchange()=default;
	Exchange(const Exchange&)=delete;
	Exchange& operator=(const Exchange&)=delete;

	bool create(EGLContext reader,GLsizei width,GLsizei height)
	{
		const auto context=eglGetCurrentContext();
		if (fState!=State::Empty || context==EGL_NO_CONTEXT || reader==EGL_NO_CONTEXT
			|| reader==context || width<1 || height<1 || width>4096 || height>4096)
			return false;
		fWriter=context;
		fReader=reader;
		glGenTextures(1,&fTexture);
		glBindTexture(GL_TEXTURE_2D,fTexture);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
		glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
		glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
		glGenFramebuffers(1,&fDraw);
		glBindFramebuffer(GL_FRAMEBUFFER,fDraw);
		glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,fTexture,0);
		if (!fTexture || !fDraw || glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE
			|| glGetError()!=GL_NO_ERROR) {
			glDeleteFramebuffers(1,&fDraw);
			glDeleteTextures(1,&fTexture);
			fDraw=fTexture=0;
			return false;
		}
		fState=State::Idle;
		return true;
	}

	bool begin()
	{
		if (fState!=State::Idle || fSerial==UINT64_MAX || eglGetCurrentContext()!=fWriter)
			return false;
		glBindFramebuffer(GL_FRAMEBUFFER,fDraw);
		if (glGetError()!=GL_NO_ERROR) return lost();
		fState=State::Drawing;
		return true;
	}

	bool publish(Ticket& out)
	{
		if (fState!=State::Drawing || eglGetCurrentContext()!=fWriter) return false;
		fProduced=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
		glFlush();
		if (!fProduced || glGetError()!=GL_NO_ERROR) return lost();
		out={fTexture,++fSerial};
		fState=State::Ready;
		return true;
	}

	bool read(Ticket t)
	{
		if (fState!=State::Ready || !matches(t) || eglGetCurrentContext()!=fReader)
			return false;
		if (!glIsSync(fProduced) || !glIsTexture(fTexture)) return lost();
		glWaitSync(fProduced,0,GL_TIMEOUT_IGNORED);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D,fTexture);
		if (glGetError()!=GL_NO_ERROR) return lost();
		fState=State::Reading;
		return true;
	}

	bool finish(Ticket t)
	{
		if (fState!=State::Reading || !matches(t) || eglGetCurrentContext()!=fReader)
			return false;
		glBindTexture(GL_TEXTURE_2D,0);
		fConsumed=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
		glFlush();
		if (!fConsumed || glGetError()!=GL_NO_ERROR) return lost();
		fState=State::Draining;
		return true;
	}

	bool reclaim(Ticket t)
	{
		if (fState!=State::Draining || !matches(t) || eglGetCurrentContext()!=fWriter)
			return false;
		if (!glIsSync(fConsumed)) return lost();
		const auto result=glClientWaitSync(fConsumed,0,0);
		if (glGetError()!=GL_NO_ERROR) return lost();
		if (result==GL_TIMEOUT_EXPIRED) return false;
		if (result!=GL_ALREADY_SIGNALED && result!=GL_CONDITION_SATISFIED) return lost();
		glDeleteSync(fProduced);
		glDeleteSync(fConsumed);
		fProduced=fConsumed=nullptr;
		if (glGetError()!=GL_NO_ERROR) return lost();
		fState=State::Idle;
		return true;
	}

	bool destroy()
	{
		if (fState!=State::Idle || eglGetCurrentContext()!=fWriter) return false;
		glDeleteFramebuffers(1,&fDraw);
		glDeleteTextures(1,&fTexture);
		if (glGetError()!=GL_NO_ERROR) return lost();
		fDraw=fTexture=0;
		fState=State::Empty; // The serial survives texture-name reuse.
		return true;
	}

	State state() const { return fState; }
private:
	bool matches(Ticket t) const { return t.texture==fTexture && t.serial==fSerial; }
	bool lost() { fState=State::Lost; return false; }
	EGLContext fWriter=EGL_NO_CONTEXT,fReader=EGL_NO_CONTEXT;
	GLuint fTexture=0,fDraw=0;
	uint64_t fSerial=0;
	GLsync fProduced=nullptr,fConsumed=nullptr;
	State fState=State::Empty;
};
}
#endif
