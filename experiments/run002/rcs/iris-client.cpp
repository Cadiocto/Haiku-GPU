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

int verifyLoader()
{
	void* image=dlopen("libEGL_n150.so.1",RTLD_NOW|RTLD_LOCAL);
	bool ok=image && sameFile(dlsym(image,"eglGetProcAddress"),
		"/boot/system/data/n150-va/libEGL_n150.so.1")
		&& sameFile(dlsym(image,"drmIoctl"),"/boot/system/data/n150-va/libdrm.so.2")
		&& loadEgl() && eglGetCurrentContext()==EGL_NO_CONTEXT;
	if (ok) {
		using DeviceCode=uint32_t (*)();
		using Query=uint32_t (*)(void*,uint32_t);
		const auto code=reinterpret_cast<DeviceCode>(
			eglGetProcAddress("eglRenkuIrisCurrentDeviceV1"));
		const auto query=reinterpret_cast<Query>(
			eglGetProcAddress("eglRenkuIrisRcsReceiptV1"));
		RcsReceipt receipt{};
		ok=code && query && code()==0 && query(&receipt,sizeof(receipt))==0;
	}
	if (image && dlclose(image)!=0) ok=false;
	std::printf("N150_MESA_LINK=%s EGL=private DRM=private CONTEXT=none GPU=NOT_RUN\n",
		ok?"PASS":"FAIL");
	return ok?0:1;
}
#endif

void check(bool ok,const char* stage)
{
	if (!ok) {
		std::fprintf(stderr,"FAIL %s EGL=%#x GL=%#x\n",stage,eglGetError(),
			glGetError && eglGetCurrentContext()!=EGL_NO_CONTEXT ? glGetError() : 0u);
		std::exit(1);
	}
}

bool adapter(bool software)
{
	const char *driver,*renderer;
	const auto id=currentAdapter(driver,renderer);
	if (software) {
		failureStage="llvmpipe-unavailable";
		return id==Adapter::Software;
	}
	const char* name=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
	if (id==Adapter::Software || (name && (std::strstr(name,"llvmpipe")
		|| std::strstr(name,"softpipe") || std::strstr(name,"swrast")))) {
		failureStage="software-renderer";
		return false;
	}
	failureStage="non-haiku";
#ifdef __HAIKU__
	using DeviceCode=uint32_t (*)();
	const auto deviceCode=reinterpret_cast<DeviceCode>(
		eglGetProcAddress("eglRenkuIrisCurrentDeviceV1"));
	if (!deviceCode) { failureStage="device-query-missing"; return false; }
	if (deviceCode()!=UINT32_C(0x808646d4)) { failureStage="device-identity"; return false; }
	failureStage="renderer-identity";
	return id==Adapter::Iris;
#else
	// Only the qualified Haiku backend can attest this laptop.
	return false;
#endif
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
bool match(const uint8_t* pixels,unsigned seq)
{
	for (int y=0;y<32;++y) for (int x=0;x<32;++x) {
		bool inside=true;
		for (unsigned j=0;j<3;++j) {
			const auto& a=corners[(seq+j)%4];
			const auto& b=corners[(seq+(j+1)%3)%4];
			const int side=(b[0]-a[0])*(4*y+2-a[1])-(b[1]-a[1])*(4*x+2-a[0]);
			inside &= side>0;
		}
		const auto* p=pixels+4*(32*y+x);
		if (p[0]!=(inside ? 255 : 0) || p[1]!=(inside ? seq : 0)
			|| p[2]!=(inside ? 0 : 255) || p[3]!=255) return false;
	}
	return true;
}

bool cycle(bool software,unsigned first,RcsFrames& hardware)
{
	const auto display=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
	EGLint major=0,minor=0;
	if (!display) { failureStage="egl-display"; return false; }
	if (!eglInitialize(display,&major,&minor)) { failureStage="egl-initialize"; return false; }
	check(eglBindAPI(EGL_OPENGL_API),"OpenGL API");
	const EGLint spec[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
		EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
	EGLConfig config{};
	EGLint count=0;
	check(eglChooseConfig(display,spec,&config,1,&count) && count==1,"config");
	const EGLint size[]={EGL_WIDTH,32,EGL_HEIGHT,32,EGL_NONE};
	const EGLint gl[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
		EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
	const auto surface=eglCreatePbufferSurface(display,config,size);
	const auto writer=eglCreateContext(display,config,EGL_NO_CONTEXT,gl);
	const auto reader=eglCreateContext(display,config,writer,gl);
	const auto use=[&](EGLContext context) {
		check(eglMakeCurrent(display,surface,surface,context),"make current");
	};
	const auto close=[&] {
		check(eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)
			&& eglDestroyContext(display,reader) && eglDestroyContext(display,writer)
			&& eglDestroySurface(display,surface) && eglTerminate(display)
			&& eglReleaseThread(),"release EGL");
	};
	check(surface && writer && reader,"create EGL");
	use(reader);
	if (!loadGl() || !adapter(software)) { close(); return false; }
	GLuint sink=0,pbo=0;
	glGenFramebuffers(1,&sink);
	glBindFramebuffer(GL_READ_FRAMEBUFFER,sink);
	glGenBuffers(1,&pbo);
	glBindBuffer(GL_PIXEL_PACK_BUFFER,pbo);
	glBufferData(GL_PIXEL_PACK_BUFFER,4096,nullptr,GL_STREAM_READ);
	use(writer);
	check(adapter(software),"writer GPU");
	Exchange exchange;
	check(exchange.create(reader,32,32),"shared texture");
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
	using ReadReceipt=uint32_t (*)(void*,uint32_t);
	ReadReceipt query=nullptr;
	RcsReceipt receipt{};
	if (!software) {
		query=reinterpret_cast<ReadReceipt>(eglGetProcAddress("eglRenkuIrisRcsReceiptV1"));
		if (!query || !query(&receipt,sizeof(receipt))) {
			failureStage=query?"rcs-counter-unavailable":"rcs-query-missing";
			close();
			return false;
		}
		check(hardware.begin(receipt),"invalid or reused RCS owner");
	}
	for (unsigned seq=first;seq<first+16;++seq) {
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
		glReadPixels(0,0,32,32,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
		check(exchange.finish(t),"consumer fence");
		const auto ready=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
		check(ready,"PBO fence");
		const auto result=glClientWaitSync(ready,GL_SYNC_FLUSH_COMMANDS_BIT,1000000000ULL);
		check(result==GL_ALREADY_SIGNALED || result==GL_CONDITION_SATISFIED,"PBO completion");
		glDeleteSync(ready);
		const auto* data=static_cast<const uint8_t*>(glMapBufferRange(GL_PIXEL_PACK_BUFFER,0,4096,GL_MAP_READ_BIT));
		check(data && match(data,seq) && !match(data,seq+4),"pixels and stale frame");
		check(glUnmapBuffer(GL_PIXEL_PACK_BUFFER)==GL_TRUE && glGetError()==GL_NO_ERROR,"PBO unmap");
		use(writer);
		check(exchange.reclaim(t),"texture return");
		if (!software) {
			check(adapter(false) && query(&receipt,sizeof(receipt))==1
				&& hardware.accept(receipt),"no fresh completion for frame");
			std::printf("IRIS_RCS_FRAME=%u completed=%llu submitted=%llu pixels=1024\n",
				seq,(unsigned long long)receipt.completed,(unsigned long long)receipt.submitted);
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
	const bool sw=argc==2 && !std::strcmp(argv[1],"--software");
	if (argc!=2 || (!sw && std::strcmp(argv[1],"--require-iris"))) return 2;
	RcsFrames hardware;
	if (!loadEgl() || !cycle(sw,1,hardware)) {
		std::printf("UNSUPPORTED stage=%s\n",failureStage);
		return 77;
	}
	check(cycle(sw,17,hardware),"reopen");
	check(hardware.frames()==(sw?0u:32u),"wrong RCS receipt count");
	std::printf("PASS adapter=%s cycles=2 contexts=4 frames=32 exact_pixels=32768 "
		"stale_refused=32 rcs_receipts=%s scanout=NOT_RUN\n",sw?"llvmpipe":"iris-46d4",sw?"NOT_RUN":"32");
}
