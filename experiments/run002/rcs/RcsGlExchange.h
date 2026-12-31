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

// One shader for DesktopVideo and the native full-panel readback test.
inline constexpr auto desktopVideoFragment=R"GL(#version 330 core
uniform sampler2D desk;
uniform usampler2D luma,chroma,third;
uniform ivec4 target,visible[16],picture;
uniform int count,angle,shift,hd,separateUV,scale10,fullRange,opacity;
out vec4 color;
void main() {
    ivec2 d=ivec2(gl_FragCoord.xy);
    // Convert physical coordinates to top-origin logical coordinates.
    // Readback mode maps GL row 0 directly to BBitmap row 0.
    ivec2 p=angle==0?2*d+ivec2(1):(angle==90?ivec2(1919-d.y,1199-d.x):ivec2(d.y,d.x));
    for(int i=0;i<count;++i) {
        ivec2 q=p-visible[i].xy;
        if(any(lessThan(q,ivec2(0))) || any(greaterThanEqual(q,visible[i].zw))) continue;
        // Exact 1:1 logical mapping (e.g. the 1080p window) needs
        // neither per-pixel division nor a second rounding operation.
        ivec2 offset=p-target.xy;
        ivec2 at=picture.xy+(picture.zw==target.zw?offset:
            (offset*2+1)*picture.zw/(2*target.zw));
        int k=scale10;
        int y=int(texelFetch(luma,at,0).r>>uint(shift));
        ivec2 uv=ivec2(texelFetch(chroma,at/2,0).rg>>uint(shift))-128*k;
        if (separateUV!=0) uv.y=int(texelFetch(third,at/2,0).r)-128*k;
        // BT.601/709, rounded fixed-point coefficients. Preserve the extra
        // P010 precision through the clamp, including full scale 0..1023.
        ivec4 c;
        int l;
        if(fullRange==0) {
            l=76309*(y-16*k);
            c=hd!=0?ivec4(117489,13975,34925,138438):ivec4(104597,25675,53279,132201);
        } else if(k==4) {
            l=65344*y;
            c=hd!=0?ivec4(102903,12240,30589,121252):ivec4(91612,22487,46664,115789);
        } else {
            l=65536*y;
            c=hd!=0?ivec4(103206,12276,30679,121609):ivec4(91881,22553,46802,116130);
        }
        ivec3 rgb=ivec3(c.x*uv.y,-c.y*uv.x-c.z*uv.y,c.w*uv.x);
        // k is exactly 1 (8-bit) or 4 (10-bit). The clamped numerator
        // is nonnegative, so a shift gives the same rounded integer.
        rgb=min((max(rgb+l,ivec3(0))+32768*k)>>(k==4?18:16),ivec3(255));
        if(opacity!=255) {
            ivec3 bg=ivec3(texelFetch(desk,p,0).rgb*255.+.5);
            rgb=(rgb*opacity+bg*(255-opacity)+127)/255;
        }
        color=vec4(vec3(rgb)/255.,1.);
        return;
    }
    color=vec4(texelFetch(desk,p,0).rgb,1.);
})GL";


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
		fWidth=width;
		fHeight=height;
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
		if (!drawTarget()) return lost();
		fState=State::Drawing;
		return true;
	}

	bool publish(Ticket& out)
	{
		if (fState!=State::Drawing || eglGetCurrentContext()!=fWriter) return false;
		if (!drawTarget()) return lost();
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
		if (glGetError()!=GL_NO_ERROR || !boundStorage()) return lost();
		fState=State::Reading;
		return true;
	}

	bool finish(Ticket t)
	{
		if (fState!=State::Reading || !matches(t) || eglGetCurrentContext()!=fReader)
			return false;
		// read() selected unit zero. The consumer may have selected an
		// unrelated unit since then; never clear that unit's binding or
		// retire a ticket whose source binding or storage was replaced.
		GLint active=0,source=0;
		glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
		if (glGetError()!=GL_NO_ERROR) return lost();
		const bool change=active!=GL_TEXTURE0;
		if (change) glActiveTexture(GL_TEXTURE0);
		glGetIntegerv(GL_TEXTURE_BINDING_2D,&source);
		const bool valid=glGetError()==GL_NO_ERROR && GLuint(source)==fTexture
			&& boundStorage();
		if (valid) glBindTexture(GL_TEXTURE_2D,0);
		if (change) glActiveTexture(GLenum(active));
		if (glGetError()!=GL_NO_ERROR || !valid) return lost();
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
	// The mutable level can change without altering either GL name.
	// Keep GL 3.3 support; do not require direct-state-access queries.
	bool boundStorage() const {
		GLint width=0,height=0,format=0;
		glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&width);
		glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&height);
		glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&format);
		return glGetError()==GL_NO_ERROR && width==fWidth && height==fHeight && format==GL_RGBA8;
	}
	// Verify the intended target at acquisition and publication. A fence
	// for a rebound or replaced framebuffer is not a receipt for fTexture.
	bool drawTarget() const {
		GLint bound=0,type=0,name=0,level=-1;
		glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&bound);
		if (GLuint(bound)!=fDraw || glGetError()!=GL_NO_ERROR
			|| !glIsTexture(fTexture)) return false;
		glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,
			GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE,&type);
		if (type!=GL_TEXTURE || glGetError()!=GL_NO_ERROR) return false;
		glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,
			GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME,&name);
		glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,
			GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL,&level);
		GLint route=0,prior=0;
		glGetIntegerv(GL_DRAW_BUFFER0,&route);
		glGetIntegerv(GL_TEXTURE_BINDING_2D,&prior);
		if (GLuint(name)!=fTexture || level!=0 || route!=GL_COLOR_ATTACHMENT0
			|| glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE
			|| glGetError()!=GL_NO_ERROR) return false;
		const bool change=GLuint(prior)!=fTexture;
		if (change) glBindTexture(GL_TEXTURE_2D,fTexture);
		const bool valid=boundStorage();
		if (change) glBindTexture(GL_TEXTURE_2D,GLuint(prior));
		return glGetError()==GL_NO_ERROR && valid;
	}
	bool matches(Ticket t) const { return t.texture==fTexture && t.serial==fSerial; }
	bool lost() { fState=State::Lost; return false; }
	EGLContext fWriter=EGL_NO_CONTEXT,fReader=EGL_NO_CONTEXT;
	GLuint fTexture=0,fDraw=0;
	uint64_t fSerial=0;
	GLsync fProduced=nullptr,fConsumed=nullptr;
	State fState=State::Empty;
	// create() caps both extents at 4096. Use the existing x86_64 tail padding.
	uint16_t fWidth=0,fHeight=0;
};
}
#endif
