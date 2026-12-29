// SPDX-License-Identifier: MIT
// A native offscreen Mesa application. No X11, BufferLab or fake GPU.
// GL completion is not an independent hardware RCS receipt or scanout.
#include "IrisClientApi.h"
#include "IrisReceipts.h"
#include "RcsGlExchange.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#ifdef __HAIKU__
#include <sys/stat.h>
#ifndef N150_IRIS_LIBDIR
#define N150_IRIS_LIBDIR "/boot/system/data/n150-va/"
#endif
#endif

namespace n150_gl {
namespace {
#ifdef __HAIKU__
// Disposable guest probe. Resolve the real client dispatch and the libdrm
// dependency of this exact EGL handle, then check both file identities.
// No display, context, render node, driver call or command submission.
bool sameFile(void* address,const char* expected)
{
	Dl_info info{};
	struct stat wanted,actual;
	return address && dladdr(address,&info) && info.dli_fname
		&& stat(expected,&wanted)==0 && stat(info.dli_fname,&actual)==0
		&& wanted.st_dev==actual.st_dev && wanted.st_ino==actual.st_ino;
}

bool privateLibraries()
{
	// loadEgl() holds a reference throughout both cycles. Inspect its actual
	// handle without allowing the loader to bring in a second library.
	void* image=dlopen("libEGL_n150.so.1",RTLD_NOW|RTLD_LOCAL|RTLD_NOLOAD);
	if (!image) return false;
	void* dispatch=reinterpret_cast<void*>(eglGetProcAddress);
	const bool ok=dlsym(image,"eglGetProcAddress")==dispatch
		&& sameFile(dispatch,N150_IRIS_LIBDIR "libEGL_n150.so.1")
		&& sameFile(dlsym(image,"drmIoctl"),N150_IRIS_LIBDIR "libdrm.so.2");
	return dlclose(image)==0 && ok;
}

template<typename Proc>
bool privateEntry(Proc proc)
{
	// The two private functions are hidden in the Haiku EGL image. dladdr
	// reports the owning image even when it cannot name a local function.
	Dl_info api{},entry{};
	return proc && dladdr(reinterpret_cast<void*>(eglGetProcAddress),&api)
		&& dladdr(reinterpret_cast<void*>(proc),&entry)
		&& api.dli_fbase && api.dli_fbase==entry.dli_fbase;
}

int verifyLoader()
{
	bool ok=loadEgl() && privateLibraries() && eglGetCurrentContext()==EGL_NO_CONTEXT;
	if (ok) {
		using DeviceCode=uint32_t (*)();
		using Query=uint32_t (*)(void*,uint32_t);
		const auto code=reinterpret_cast<DeviceCode>(
			eglGetProcAddress("eglRenkuIrisCurrentDeviceV1"));
		const auto query=reinterpret_cast<Query>(
			eglGetProcAddress("eglRenkuIrisRcsReceiptV1"));
		RcsReceipt receipt{};
		ok=privateEntry(code) && privateEntry(query)
			&& code()==0 && query(&receipt,sizeof(receipt))==0;
	}
	std::printf("N150_MESA_LINK=%s EGL=private DRM=private CONTEXT=none GPU=NOT_RUN\n",
		ok?"PASS":"FAIL");
	return ok?0:1;
}
#endif

bool loadClient()
{
	if (!loadEgl()) return false;
#ifdef __HAIKU__
	// The guest's loader check ran in a different process. Repeat the file
	// checks before eglInitialize, even when the executable has been moved
	// or its path cannot be resolved. Standalone builds set their own prefix.
	if (!privateLibraries()) {
		failureStage="egl-private-libraries";
		return false;
	}
#endif
	return true;
}

void check(bool ok,const char* stage)
{
	if (!ok) {
		std::fprintf(stderr,"FAIL %s EGL=%#x GL=%#x\n",stage,eglGetError(),
			glGetError && eglGetCurrentContext()!=EGL_NO_CONTEXT ? glGetError() : 0u);
		std::exit(1);
	}
}

const char* softwareRenderer()
{
#ifdef __HAIKU__
	return "softpipe";
#else
	const auto* driver=std::getenv("GALLIUM_DRIVER");
	return driver && !std::strcmp(driver,"softpipe")?"softpipe":"llvmpipe";
#endif
}

// Confirm the actual desktop GL context before compiling its shaders.
// The two draw contexts and the compute context have different minima.
bool coreContext(bool dispatch)
{
	const auto get=reinterpret_cast<decltype(&::glGetIntegerv)>(eglGetProcAddress("glGetIntegerv"));
	failureStage=dispatch?"gl-context-43":"gl-context-33";
	if (!get) return false;
	GLint major=0,minor=0,profile=0;
	get(GL_MAJOR_VERSION,&major);
	get(GL_MINOR_VERSION,&minor);
	get(GL_CONTEXT_PROFILE_MASK,&profile);
	const int required=dispatch?4:3;
	return glGetError()==GL_NO_ERROR && profile==GL_CONTEXT_CORE_PROFILE_BIT
		&& (major>required || (major==required && minor>=3));
}

bool adapter(bool software)
{
#ifdef __HAIKU__
	if (software) {
		// The Haiku frontend has no MESA_query_driver. Check both private
		// entry points again with a current context in this process.
		using Query=uint32_t (*)();
		using ReadReceipt=uint32_t (*)(void*,uint32_t);
		const auto device=reinterpret_cast<Query>(eglGetProcAddress("eglRenkuIrisCurrentDeviceV1"));
		const auto query=reinterpret_cast<ReadReceipt>(eglGetProcAddress("eglRenkuIrisRcsReceiptV1"));
		const auto* name=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
		const auto* vendor=reinterpret_cast<const char*>(glGetString(GL_VENDOR));
		RcsReceipt receipt{};
		failureStage="softpipe-unavailable";
		return privateEntry(device) && privateEntry(query)
			&& !device() && !query(&receipt,sizeof(receipt))
			&& name && !std::strcmp(name,softwareRenderer()) && vendor && !std::strcmp(vendor,"Mesa");
	}
	using DeviceCode=uint32_t (*)();
	const auto deviceCode=reinterpret_cast<DeviceCode>(
		eglGetProcAddress("eglRenkuIrisCurrentDeviceV1"));
	if (!privateEntry(deviceCode)) { failureStage="device-query-missing"; return false; }
#endif
	const char *driver,*renderer;
	const auto id=currentAdapter(driver,renderer);
#ifndef __HAIKU__
	if (software) {
		if (!std::strcmp(softwareRenderer(),"softpipe")) {
			failureStage="softpipe-unavailable";
			return driver && !std::strcmp(driver,"swrast") && renderer && !std::strcmp(renderer,"softpipe");
		}
		failureStage="llvmpipe-unavailable";
		return id==Adapter::Software;
	}
#endif
	const char* name=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
	if (id==Adapter::Software || (name && (std::strstr(name,"llvmpipe")
		|| std::strstr(name,"softpipe") || std::strstr(name,"swrast")))) {
		failureStage="software-renderer";
		return false;
	}
	failureStage="non-haiku";
#ifdef __HAIKU__
	if (deviceCode()!=UINT32_C(0x808646d4)) { failureStage="device-identity"; return false; }
	failureStage="renderer-identity";
	return id==Adapter::Iris;
#else
	// Only the qualified Haiku backend can attest this laptop.
	return false;
#endif
}

// The private build disables GLES. Use the desktop GLSL version of the
// TL18-CROSS SSBO test and resolve compute symbols only for a GL 4.3 context.
void compute(GLuint seed)
{
	const auto bind=reinterpret_cast<decltype(&::glBindBufferRange)>(eglGetProcAddress("glBindBufferRange"));
	const auto dispatch=reinterpret_cast<decltype(&::glDispatchCompute)>(eglGetProcAddress("glDispatchCompute"));
	const auto barrier=reinterpret_cast<decltype(&::glMemoryBarrier)>(eglGetProcAddress("glMemoryBarrier"));
	check(bind && dispatch && barrier,"compute dispatch");
	const char* src="#version 430 core\n"
		"layout(local_size_x=1) in;"
		"layout(std430,binding=0) buffer Sample { uint data[1024]; };"
		"void main(){data[511] ^= 0x9e3779b9u;}";
	const auto shader=glCreateShader(GL_COMPUTE_SHADER);
	const auto pipeline=glCreateProgram();
	glShaderSource(shader,1,&src,nullptr);
	glCompileShader(shader);
	GLint ok=0;
	glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
	check(ok,"compute compile");
	glAttachShader(pipeline,shader);
	glDeleteShader(shader);
	glLinkProgram(pipeline);
	glGetProgramiv(pipeline,GL_LINK_STATUS,&ok);
	check(ok,"compute link");
	glUseProgram(pipeline);
	GLuint words[3072],buffer=0;
	static_assert(sizeof(words)==3*4096);
	for (unsigned i=0;i<3072;++i) words[i]=seed+i;
	glGenBuffers(1,&buffer);
	glBindBuffer(GL_SHADER_STORAGE_BUFFER,buffer);
	glBufferData(GL_SHADER_STORAGE_BUFFER,sizeof(words),words,GL_DYNAMIC_READ);
	bind(GL_SHADER_STORAGE_BUFFER,0,buffer,4096,4096);
	check(glGetError()==GL_NO_ERROR,"compute SSBO");
	dispatch(1,1,1);
	barrier(GL_BUFFER_UPDATE_BARRIER_BIT);
	const auto fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
	check(fence && glGetError()==GL_NO_ERROR,"compute fence");
	const auto arrived=glClientWaitSync(fence,GL_SYNC_FLUSH_COMMANDS_BIT,5000000000ULL);
	check(arrived==GL_ALREADY_SIGNALED || arrived==GL_CONDITION_SATISFIED,"compute timeout");
	glDeleteSync(fence);
	const auto* data=static_cast<const GLuint*>(glMapBufferRange(GL_SHADER_STORAGE_BUFFER,
		0,sizeof(words),GL_MAP_READ_BIT));
	check(data,"compute map");
	words[1535]^=0x9e3779b9u;
	for (unsigned i=0;i<3072;++i) {
		if (data[i]!=words[i]) {
			std::fprintf(stderr,"word=%u expected=%#x actual=%#x\n",i,words[i],data[i]);
			check(false,"compute or guard mismatch");
		}
	}
	check(glUnmapBuffer(GL_SHADER_STORAGE_BUFFER)==GL_TRUE,"compute unmap");
	glDeleteBuffers(1,&buffer);
	glUseProgram(0);
	glDeleteProgram(pipeline);
	check(glGetError()==GL_NO_ERROR,"compute cleanup");
	std::printf("SSBO_XOR word=1535 value=%#x unchanged=3071 guards=2048\n",words[1535]);
}

GLuint program()
{
	const GLuint p=glCreateProgram();
	auto attach=[&](GLenum type,const char* source) {
		const auto shader=glCreateShader(type);
		glShaderSource(shader,1,&source,nullptr);
		glCompileShader(shader);
		GLint ok=0;
		glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
		check(ok,"shader compile");
		glAttachShader(p,shader);
		glDeleteShader(shader);
	};
	attach(GL_VERTEX_SHADER,"#version 330 core\nlayout(location=0) in vec2 p;"
		"void main(){gl_Position=vec4(p,0.,1.);}");
	attach(GL_FRAGMENT_SHADER,"#version 330 core\nuniform int frame; out vec4 color;"
		"void main(){color=vec4(1.,frame/255.,0.,1.);}");
	glLinkProgram(p);
	GLint ok=0;
	glGetProgramiv(p,GL_LINK_STATUS,&ok);
	check(ok,"program link");
	return p;
}

// Offset sample edges by 1/4 pixel so every center lies on a definite
// side. Compare every color channel including the frame serial.
constexpr int corners[4][2]={{17,16},{113,16},{113,112},{17,112}};
bool match(const uint8_t* pixels,unsigned seq,int width,int height)
{
	for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
		bool inside=true;
		for (unsigned j=0;j<3;++j) {
			const auto& a=corners[(seq+j)%4];
			const auto& b=corners[(seq+(j+1)%3)%4];
			const int side=(b[0]-a[0])*(4*y+2-a[1])-(b[1]-a[1])*(4*x+2-a[0]);
			inside &= side>0;
		}
		const auto* p=pixels+4*(width*y+x);
		if (p[0]!=(inside ? 255 : 0) || p[1]!=(inside ? seq : 0)
			|| p[2]!=(inside ? 0 : 255) || p[3]!=255) return false;
	}
	return true;
}

bool cycle(bool software,bool dispatch,unsigned first,RcsFrames& hardware,unsigned& pixels)
{
	const auto display=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
	EGLint major=0,minor=0;
	if (!display) { failureStage="egl-display"; return false; }
	if (!eglInitialize(display,&major,&minor)) { failureStage="egl-initialize"; return false; }
	check(eglBindAPI(EGL_OPENGL_API),"OpenGL API");
	// The shared draw and read contexts bind their own FBOs. Avoid
	// allocating a default color/depth target and its unrelated Iris AUX
	// mappings. Keep the old pbuffer path for pre-1.5 EGL without KHR.
	const bool surfaceless=major>1 || (major==1 && minor>=5)
		|| hasExtension(eglQueryString(display,EGL_EXTENSIONS),"EGL_KHR_surfaceless_context");
	const bool pbuffer=!dispatch && !surfaceless;
	const EGLint spec[]={EGL_SURFACE_TYPE,pbuffer?EGL_PBUFFER_BIT:0,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
		EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
	EGLConfig config{};
	EGLint count=0;
	check(eglChooseConfig(display,spec,&config,1,&count) && count==1,"config");
	const EGLint size[]={EGL_WIDTH,32,EGL_HEIGHT,32,EGL_NONE};
	const EGLint gl[]={EGL_CONTEXT_MAJOR_VERSION,dispatch?4:3,EGL_CONTEXT_MINOR_VERSION,3,
		EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
	const EGLSurface surface=pbuffer?eglCreatePbufferSurface(display,config,size):EGL_NO_SURFACE;
	const auto writer=eglCreateContext(display,config,EGL_NO_CONTEXT,gl);
	const auto reader=writer && !dispatch ? eglCreateContext(display,config,writer,gl) : EGL_NO_CONTEXT;
	const auto use=[&](EGLContext context) {
		check(eglMakeCurrent(display,surface,surface,context)
			&& eglGetCurrentDisplay()==display && eglGetCurrentContext()==context,"make current");
	};
	const auto close=[&] {
		check(eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)
			&& eglGetCurrentDisplay()==EGL_NO_DISPLAY && eglGetCurrentContext()==EGL_NO_CONTEXT
			&& (!reader || eglDestroyContext(display,reader))
			&& (!writer || eglDestroyContext(display,writer))
			&& (!surface || eglDestroySurface(display,surface)) && eglTerminate(display)
			&& eglReleaseThread(),"release EGL");
	};
	if (!writer || (pbuffer && !surface) || (!dispatch && !reader)) {
		failureStage=(pbuffer && !surface)?"egl-pbuffer":!writer?(dispatch?"egl-context-43":"egl-context-33"):"egl-share";
		close();
		return false;
	}
	use(dispatch?writer:reader);
	if (!loadGl() || !coreContext(dispatch) || !adapter(software)) { close(); return false; }
	using ReadReceipt=uint32_t (*)(void*,uint32_t);
	ReadReceipt query=nullptr;
	RcsReceipt receipt{};
	if (!software) {
		query=reinterpret_cast<ReadReceipt>(eglGetProcAddress("eglRenkuIrisRcsReceiptV1"));
#ifdef __HAIKU__
		if (!privateEntry(query)) query=nullptr;
#endif
		if (!query || query(&receipt,sizeof(receipt))!=1) {
			failureStage=query?"rcs-counter-unavailable":"rcs-query-missing";
			close();
			return false;
		}
		check(hardware.begin(receipt),"invalid or reused RCS owner");
	}
	if (dispatch) {
		const auto initial=receipt.submitted;
		compute(first==1?0u:0x10000u);
		if (!software) {
			check(adapter(false) && query(&receipt,sizeof(receipt))==1
				&& receipt.submitted==receipt.completed && hardware.accept(receipt)
				&& hardware.end(),"no fresh RCS completion for compute");
			std::printf("IRIS_RCS_COMPUTE new_requests=%llu completed=%llu\n",
				(unsigned long long)(receipt.submitted-initial),(unsigned long long)receipt.completed);
		}
		close();
		return true;
	}
	GLuint sink=0,pbo=0;
	glGenFramebuffers(1,&sink);
	glBindFramebuffer(GL_READ_FRAMEBUFFER,sink);
	glGenBuffers(1,&pbo);
	glBindBuffer(GL_PIXEL_PACK_BUFFER,pbo);
	glBufferData(GL_PIXEL_PACK_BUFFER,40*36*4,nullptr,GL_STREAM_READ);
	use(writer);
	check(coreContext(false) && adapter(software),"writer GPU");
	Exchange exchange;
	int width=32,height=32;
	check(exchange.create(reader,width,height),"shared texture");
	const auto pipeline=program();
	glUseProgram(pipeline);
	const auto frame=glGetUniformLocation(pipeline,"frame");
	check(frame>=0,"frame uniform");
	GLuint vao=0,vbo=0;
	glGenVertexArrays(1,&vao);
	glBindVertexArray(vao);
	glGenBuffers(1,&vbo);
	glBindBuffer(GL_ARRAY_BUFFER,vbo);
	glBufferData(GL_ARRAY_BUFFER,8192,nullptr,GL_STREAM_DRAW);
	constexpr unsigned offset=4096-8;
	glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,reinterpret_cast<void*>(offset));
	glEnableVertexAttribArray(0);
	glViewport(0,0,32,32);
	glDisable(GL_DITHER);
	glClearColor(0,0,1,1);
	for (unsigned seq=first;seq<first+16;++seq) {
		// Keep the triangle and viewport fixed. The extra rows and columns
		// must contain only the clear color after each grow or shrink.
		if (seq!=first && (seq-first)%4==0) {
			check(exchange.destroy(),"release old size");
			width=seq-first==4?40:32;
			height=seq-first==8?36:32;
			check(exchange.create(reader,width,height),"resize shared texture");
		}
		check(exchange.begin(),"writer owns texture");
		auto* vertices=static_cast<float*>(glMapBufferRange(GL_ARRAY_BUFFER,offset,24,
			GL_MAP_WRITE_BIT|GL_MAP_INVALIDATE_RANGE_BIT));
		check(vertices,"VBO map");
		for (unsigned j=0;j<3;++j) for (unsigned k=0;k<2;++k)
			vertices[j*2+k]=corners[(seq+j)%4][k]/64.f-1.f;
		check(glUnmapBuffer(GL_ARRAY_BUFFER)==GL_TRUE,"VBO unmap");
		glUniform1i(frame,seq);
		glClear(GL_COLOR_BUFFER_BIT);
		glDrawArrays(GL_TRIANGLES,0,3);
		Ticket t{};
		check(exchange.publish(t),"producer fence");
		use(reader);
		check(!exchange.read({t.texture,t.serial-1}) && exchange.read(t),"consumer wait");
		glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t.texture,0);
		check(glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"reader FBO");
		glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
		check(exchange.finish(t),"consumer fence");
		const auto ready=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
		check(ready,"PBO fence");
		const auto result=glClientWaitSync(ready,GL_SYNC_FLUSH_COMMANDS_BIT,1000000000ULL);
		check(result==GL_ALREADY_SIGNALED || result==GL_CONDITION_SATISFIED,"PBO completion");
		glDeleteSync(ready);
		const auto* data=static_cast<const uint8_t*>(glMapBufferRange(GL_PIXEL_PACK_BUFFER,0,4*width*height,GL_MAP_READ_BIT));
		check(data && match(data,seq,width,height) && !match(data,seq+4,width,height),"pixels and stale frame");
		pixels+=width*height;
		check(glUnmapBuffer(GL_PIXEL_PACK_BUFFER)==GL_TRUE && glGetError()==GL_NO_ERROR,"PBO unmap");
		use(writer);
		check(exchange.reclaim(t),"texture return");
		if (!software) {
			check(adapter(false) && query(&receipt,sizeof(receipt))==1
				&& receipt.submitted==receipt.completed && hardware.accept(receipt),
				"no fresh completion for frame");
			std::printf("IRIS_RCS_FRAME=%u completed=%llu submitted=%llu pixels=%d\n",
				seq,(unsigned long long)receipt.completed,(unsigned long long)receipt.submitted,width*height);
		}
	}
	if (!software) check(hardware.end(),"RCS completion accounting");
	check(adapter(software),"lost writer device");
	glDeleteVertexArrays(1,&vao);
	glDeleteBuffers(1,&vbo);
	glUseProgram(0);
	glDeleteProgram(pipeline);
	use(reader);
	check(adapter(software),"lost reader device");
	glDeleteFramebuffers(1,&sink);
	glDeleteBuffers(1,&pbo);
	check(glGetError()==GL_NO_ERROR,"reader cleanup");
	use(writer);
	check(exchange.destroy(),"writer cleanup");
	close();
	return true;
}
}
}

int main(int argc,char** argv)
{
	using namespace n150_gl;
#ifdef __HAIKU__
	if (argc==2 && !std::strcmp(argv[1],"--verify-loader")) return verifyLoader();
#endif
	if (argc!=2) return 2;
	const bool sw=!std::strcmp(argv[1],"--software") || !std::strcmp(argv[1],"--compute-software");
	const bool dispatch=!std::strcmp(argv[1],"--compute-software") || !std::strcmp(argv[1],"--compute-iris");
	if (!sw && !dispatch && std::strcmp(argv[1],"--require-iris")) return 2;
#ifdef __HAIKU__
	if (sw && setenv("GALLIUM_DRIVER","softpipe",1)) return 1;
#endif
	if (sw && setenv("LIBGL_ALWAYS_SOFTWARE","1",1)) return 1;
	RcsFrames hardware;
	unsigned pixels=0;
	if (!loadClient() || !cycle(sw,dispatch,1,hardware,pixels)) {
		std::printf("UNSUPPORTED stage=%s\n",failureStage);
		return 77;
	}
	check(cycle(sw,dispatch,17,hardware,pixels),"reopen");
	check(hardware.frames()==(sw?0u:dispatch?2u:32u),"wrong RCS receipt count");
	const char* renderer=sw?softwareRenderer():"iris-46d4";
	if (dispatch) {
		std::printf("PASS adapter=%s cycles=2 compute=2 checked_words=6144 rcs_receipts=%s scanout=NOT_RUN\n",
			renderer,sw?"NOT_RUN":"2");
	} else {
		check(pixels==35840,"resize pixel count");
		std::printf("PASS adapter=%s cycles=2 contexts=4 frames=32 exact_pixels=%u resizes=6 "
			"stale_refused=32 rcs_receipts=%s scanout=NOT_RUN\n",renderer,pixels,sw?"NOT_RUN":"32");
	}
}
