// SPDX-License-Identifier: MIT
// A native offscreen Mesa application. No X11, BufferLab or fake GPU.
// GL completion is not an independent hardware RCS receipt or scanout.
#include "IrisClientApi.h"
#include "IrisReceipts.h"
#include "RcsGlExchange.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <time.h>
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

// Keep the render target and the pixel pack operation in a single fresh
// context. No reader inherits state from a context that was parked. This
// is a separate workload, never a substitute for the shared FBO tests.
void triangle(unsigned seq)
{
	GLuint image=0,target=0,vao=0,vbo=0,pack=0;
	glGenTextures(1,&image);
	glBindTexture(GL_TEXTURE_2D,image);
	glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,32,32,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
	glGenFramebuffers(1,&target);
	glBindFramebuffer(GL_FRAMEBUFFER,target);
	glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,image,0);
	check(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"triangle FBO");
	const auto pipeline=program();
	glUseProgram(pipeline);
	const auto frame=glGetUniformLocation(pipeline,"frame");
	check(frame>=0,"triangle frame");
	glUniform1i(frame,seq);
	glGenVertexArrays(1,&vao);
	glBindVertexArray(vao);
	glGenBuffers(1,&vbo);
	glBindBuffer(GL_ARRAY_BUFFER,vbo);
	float positions[6];
	for (unsigned j=0;j<3;++j) for (unsigned k=0;k<2;++k)
		positions[2*j+k]=corners[(seq+j)%4][k]/64.f-1.f;
	glBufferData(GL_ARRAY_BUFFER,sizeof(positions),positions,GL_STATIC_DRAW);
	glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,nullptr);
	glEnableVertexAttribArray(0);
	glGenBuffers(1,&pack);
	glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);
	glBufferData(GL_PIXEL_PACK_BUFFER,4096,nullptr,GL_STREAM_READ);
	glViewport(0,0,32,32);
	glDisable(GL_DITHER);
	glClearColor(0,0,1,1);
	glClear(GL_COLOR_BUFFER_BIT);
	glDrawArrays(GL_TRIANGLES,0,3);
	glReadPixels(0,0,32,32,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
	const auto ready=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
	check(ready && glGetError()==GL_NO_ERROR,"triangle fence");
	glFlush();
	const auto wait=glClientWaitSync(ready,0,1000000000ULL);
	check(wait==GL_ALREADY_SIGNALED || wait==GL_CONDITION_SATISFIED,"triangle completion");
	const auto* rgba=static_cast<const uint8_t*>(glMapBufferRange(GL_PIXEL_PACK_BUFFER,0,4096,GL_MAP_READ_BIT));
	check(rgba && match(rgba,seq,32,32) && !match(rgba,seq==1?17:1,32,32),"triangle pixels and serial");
	check(glUnmapBuffer(GL_PIXEL_PACK_BUFFER)==GL_TRUE,"triangle pack");
	glDeleteSync(ready);
	glDeleteBuffers(1,&pack);
	glDeleteBuffers(1,&vbo);
	glDeleteVertexArrays(1,&vao);
	glDeleteFramebuffers(1,&target);
	glDeleteTextures(1,&image);
	glUseProgram(0);
	glDeleteProgram(pipeline);
	check(glGetError()==GL_NO_ERROR,"triangle cleanup");
}

// Explicit software-only test of the same integer texture path as VideoImages.
// Separate GL namespaces rule out accidentally reading a shared texture name.
// CPU uploads and readbacks are intentional. This is not a copy counter.
template<class Use>
bool textureImages(EGLDisplay display,EGLContext writer,EGLContext reader,
	const Use& use,bool orphanFirst,unsigned& bytes)
{
	const auto* extensions=eglQueryString(display,EGL_EXTENSIONS);
	failureStage="egl-texture-images";
	if (!hasExtension(extensions,"EGL_KHR_image_base")
		|| !hasExtension(extensions,"EGL_KHR_gl_texture_2D_image")) return false;
	const auto create=reinterpret_cast<PFNEGLCREATEIMAGEKHRPROC>(eglGetProcAddress("eglCreateImageKHR"));
	const auto destroy=reinterpret_cast<PFNEGLDESTROYIMAGEKHRPROC>(eglGetProcAddress("eglDestroyImageKHR"));
	const auto bindImage=reinterpret_cast<PFNGLEGLIMAGETARGETTEXSTORAGEEXTPROC>(
		eglGetProcAddress("glEGLImageTargetTexStorageEXT"));
	const auto get=reinterpret_cast<decltype(&::glGetIntegerv)>(eglGetProcAddress("glGetIntegerv"));
	const auto name=reinterpret_cast<decltype(&::glGetStringi)>(eglGetProcAddress("glGetStringi"));
	const auto store=reinterpret_cast<decltype(&::glTexStorage2D)>(eglGetProcAddress("glTexStorage2D"));
	const auto upload=reinterpret_cast<decltype(&::glTexSubImage2D)>(eglGetProcAddress("glTexSubImage2D"));
	const auto align=reinterpret_cast<decltype(&::glPixelStorei)>(eglGetProcAddress("glPixelStorei"));
	const auto level=reinterpret_cast<decltype(&::glGetTexLevelParameteriv)>(
		eglGetProcAddress("glGetTexLevelParameteriv"));
	const auto param=reinterpret_cast<decltype(&::glGetTexParameteriv)>(eglGetProcAddress("glGetTexParameteriv"));
	failureStage="texture-image-dispatch";
	if (!create || !destroy || !bindImage || !get || !name || !store || !upload || !align || !level || !param)
		return false;
	const auto has=[&](const char* wanted) {
		GLint n=0;
		get(GL_NUM_EXTENSIONS,&n);
		for (GLint i=0;i<n;++i) {
			const auto* ext=reinterpret_cast<const char*>(name(GL_EXTENSIONS,i));
			if (ext && !std::strcmp(ext,wanted)) return true;
		}
		return false;
	};
	failureStage="gl-image-storage";
	if (!has("GL_EXT_EGL_image_storage")) return false;
	align(GL_PACK_ALIGNMENT,1);
	use(writer);
	if (!coreContext(false) || !adapter(true)) return false;
	failureStage="gl-texture-storage";
	GLint major=0,minor=0;
	get(GL_MAJOR_VERSION,&major);
	get(GL_MINOR_VERSION,&minor);
	if (major*10+minor<42 && !has("GL_ARB_texture_storage")) return false;
	align(GL_UNPACK_ALIGNMENT,1);
	check(writer!=reader && glGetError()==GL_NO_ERROR && eglGetError()==EGL_SUCCESS,"image contexts");

	const EGLint attrs[]={EGL_IMAGE_PRESERVED_KHR,EGL_TRUE,EGL_NONE};
	constexpr GLenum formats[]={GL_R8UI,GL_RG8UI,GL_R16UI,GL_RG16UI};
	for (unsigned i=0;i<4;++i) {
		const bool rg=i&1,wide=i>=2;
		const GLenum channels=rg?GL_RG_INTEGER:GL_RED_INTEGER;
		const GLenum type=wide?GL_UNSIGNED_SHORT:GL_UNSIGNED_BYTE;
		const int w=(orphanFirst?18:26)>>rg,h=(orphanFirst?10:14)>>rg;
		const unsigned size=w*h*(rg?2:1)*(wide?2:1);
		// Odd chroma row sizes exercise byte packing. Poison every byte
		// before a read, with a matching guard only beyond the last row.
		alignas(uint16_t) uint8_t expected[26*14*4],actual[sizeof(expected)];
		std::memset(expected,0xa5,sizeof(expected));
		GLuint source=0,view=0,fbo=0;
		glGenTextures(1,&source);
		glBindTexture(GL_TEXTURE_2D,source);
		const auto buffer=reinterpret_cast<EGLClientBuffer>(uintptr_t(source));
		check(source && !create(display,writer,EGL_GL_TEXTURE_2D_KHR,buffer,attrs)
			&& eglGetError()==EGL_BAD_PARAMETER,"image without storage");
		store(GL_TEXTURE_2D,1,formats[i],w,h);
		const EGLint bad[]={EGL_GL_TEXTURE_LEVEL_KHR,2,EGL_NONE};
		check(!create(display,writer,EGL_GL_TEXTURE_2D_KHR,buffer,bad)
			&& eglGetError()==EGL_BAD_MATCH,"missing mip level");
		const auto write=[&](unsigned seed) {
			for (unsigned j=0;j<size;++j) expected[j]=uint8_t(137*j+13*(j/7)+53*i+seed);
			upload(GL_TEXTURE_2D,0,0,0,w,h,channels,type,expected);
			// A GLsync cannot cross unrelated share groups. Complete each
			// upload on its producer before handing off the EGLImage.
			const auto ready=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
			check(ready && glGetError()==GL_NO_ERROR,"image upload");
			const auto wait=glClientWaitSync(ready,GL_SYNC_FLUSH_COMMANDS_BIT,5000000000ULL);
			glDeleteSync(ready);
			check((wait==GL_ALREADY_SIGNALED || wait==GL_CONDITION_SATISFIED)
				&& glGetError()==GL_NO_ERROR,"image upload timeout");
		};
		const auto dropSource=[&] {
			glDeleteTextures(1,&source);
			check(!glIsTexture(source) && glGetError()==GL_NO_ERROR,"release image source");
		};
		write(orphanFirst?97:11);
		const auto image=create(display,writer,EGL_GL_TEXTURE_2D_KHR,buffer,attrs);
		check(image && eglGetError()==EGL_SUCCESS,"create texture image");
		if (orphanFirst) dropSource();
		use(reader);
		check(!glIsTexture(source),"unexpected GL sharing");
		glGenTextures(1,&view);
		glBindTexture(GL_TEXTURE_2D,view);
		bindImage(GL_TEXTURE_2D,image,nullptr);
		GLint width=0,height=0,format=0,immutable=0;
		level(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&width);
		level(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&height);
		level(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&format);
		param(GL_TEXTURE_2D,GL_TEXTURE_IMMUTABLE_FORMAT,&immutable);
		check(view && immutable && width==w && height==h && GLenum(format)==formats[i]
			&& glGetError()==GL_NO_ERROR,"import texture image");
		glGenFramebuffers(1,&fbo);
		glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);
		const auto read=[&] {
			glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,view,0);
			check(fbo && glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"image FBO");
			std::memset(actual,0xa5,sizeof(actual));
			for (unsigned j=0;j<size;++j) actual[j]=expected[j]^0xff;
			glReadPixels(0,0,w,h,channels,type,actual);
			glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,0,0);
			check(glGetError()==GL_NO_ERROR && !std::memcmp(expected,actual,sizeof(actual)),"texture image bytes");
			bytes+=size;
		};
		read();
		if (!orphanFirst) {
			// A snapshot would pass the first read but miss this update.
			use(writer);
			write(201);
			dropSource();
			use(reader);
			read();
		}
		check(destroy(display,image) && eglGetError()==EGL_SUCCESS,"destroy image");
		check(!destroy(display,image) && eglGetError()==EGL_BAD_PARAMETER,"repeated image destroy");
		read(); // Only the imported sibling remains.
		glDeleteFramebuffers(1,&fbo);
		glDeleteTextures(1,&view);
		check(!glIsTexture(view) && glGetError()==GL_NO_ERROR,"release image sibling");
		use(writer);
	}
	return true;
}

// Reader owns a bound read FBO and a pixel pack buffer large enough for
// the target. Leave the ticket draining until the writer reclaims it.
template<class Compare>
void readFrame(Exchange& exchange,Ticket t,int width,int height,const Compare& compare)
{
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
	check(data,"PBO map");
	compare(data);
	check(glUnmapBuffer(GL_PIXEL_PACK_BUFFER)==GL_TRUE && glGetError()==GL_NO_ERROR,"PBO unmap");
}

// Offscreen probe. The timed interval includes CPU preparation, uploads,
// GL execution, the reader fence, CPU comparison and the receipt check.
// Only consecutive *completed* readbacks are compared for repeats.
struct TextureStats {
	uint64_t times[32]{},elapsed=0,cpu=0;
	unsigned count=0,late=0;
	bool wallOk=true,cpuOk=true;
	uint8_t prior[128*128*4]{};

	static uint64_t now(clockid_t id)
	{
		timespec t{};
		if (clock_gettime(id,&t)) return UINT64_MAX;
		return uint64_t(t.tv_sec)*1000000000+t.tv_nsec;
	}

	void record(uint64_t start,uint64_t cpuStart)
	{
		const auto end=now(CLOCK_MONOTONIC),cpuEnd=now(CLOCK_PROCESS_CPUTIME_ID);
		check(count<32,"texture timer overflow");
		cpuOk &= cpuEnd!=UINT64_MAX && cpuEnd>=cpuStart;
		if (cpuOk) cpu+=cpuEnd-cpuStart;
		wallOk &= end!=UINT64_MAX && end>start;
		const auto ns=wallOk?end-start:0;
		elapsed+=ns;
		late+=ns>16667000;
		unsigned at=count++;
		while (at && times[at-1]>ns) {
			times[at]=times[at-1];
			--at;
		}
		times[at]=ns;
	}

	void report() const
	{
		check(count==32,"texture sample count");
		if (!wallOk) {
			std::puts("IRIS_TEXTURE_METRICS frames=32 timer=UNAVAILABLE repeated=0");
			return;
		}
		std::printf("IRIS_TEXTURE_METRICS frames=32 fps=%.2f cpu_pct=",32e9/elapsed);
		if (cpuOk) std::printf("%.2f",100.*cpu/elapsed);
		else std::printf("UNAVAILABLE");
		// Nearest ranks for 32 observations are 31 and 32.
		std::printf(" p95_us=%llu p99_us=%llu over_16667us=%u repeated=0\n",
			(unsigned long long)(times[30]/1000),(unsigned long long)(times[31]/1000),late);
	}
};

GLuint textureProgram(bool video=false)
{
	const GLuint p=glCreateProgram();
	auto attach=[&](GLenum type,const char* source) {
		const auto shader=glCreateShader(type);
		glShaderSource(shader,1,&source,nullptr);
		glCompileShader(shader);
		GLint ok=0;
		glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
		check(ok,"texture shader compile");
		glAttachShader(p,shader);
		glDeleteShader(shader);
	};
	attach(GL_VERTEX_SHADER,R"(#version 330 core
		const vec2 v[3]=vec2[3](vec2(-1,-1),vec2(3,-1),vec2(-1,3));
		void main(){gl_Position=vec4(v[gl_VertexID],0.,1.);}
	)");
	attach(GL_FRAGMENT_SHADER,video?desktopVideoFragment:R"(#version 330 core
		uniform usampler2D base,overlay;
		uniform int turn;
		out vec4 color;
		void main(){
			ivec2 p=ivec2(gl_FragCoord.xy),q=p;
			if (turn==1) q=ivec2(p.y,127-p.x);
			if (turn==2) q=ivec2(127)-p;
			if (turn==3) q=ivec2(127-p.y,p.x);
			uvec3 bg=texelFetch(base,p/2,0).rgb;
			uvec4 fg=texelFetch(overlay,q/4,0);
			uvec3 c=(bg*(255u-fg.a)+fg.rgb*fg.a+127u)/255u;
			color=vec4(vec3(c)/255.,1.);
		}
	)");
	glLinkProgram(p);
	GLint ok=0;
	glGetProgramiv(p,GL_LINK_STATUS,&ok);
	check(ok,"texture program link");
	return p;
}
// Publish private readbacks only after both EGL contexts have closed.
// fd 3 is supplied by the launcher in its newly created results directory.
static uint8_t windowImages[2][128*128*4];
static void rememberView(const uint8_t* pixels,unsigned first)
{
	if (std::getenv("N150_WINDOW_OUTPUT"))
		std::memcpy(windowImages[first==1?0:1],pixels,sizeof(windowImages[0]));
}
static bool exportViews()
{
	const char* request=std::getenv("N150_WINDOW_OUTPUT");
	if (!request) return true;
	if (std::strcmp(request,"3")) return false;
	FILE* sink=fdopen(3,"wb");
	if (!sink) return false;
	const auto written=std::fwrite(windowImages,1,sizeof(windowImages),sink);
	const int closed=std::fclose(sink);
	return closed==0 && written==sizeof(windowImages);
}

// Offscreen RGBA8UI layers. The first file rotates the foreground by
// one quarter turn and the second by three. Validate all four channels
// independently of the shader and distinguish both orientations.
static bool blendMatches(const uint8_t* rgba,unsigned turn)
{
	for (unsigned y=0;y<128;++y) for (unsigned x=0;x<128;++x) {
		unsigned u=x/4,v=y/4;
		for (unsigned r=0;r<turn;++r) {
			const auto t=31-u;
			u=v;
			v=t;
		}
		const unsigned a=85*((u+v+1)%4);
		const unsigned bg[]={3*(x/2),2*(y/2),64};
		const unsigned fg[]={255-4*u,255-5*v,191};
		const auto* p=rgba+4*(y*128+x);
		for (unsigned c=0;c<3;++c)
			if (p[c]!=(bg[c]*(255-a)+fg[c]*a+127)/255) return false;
		if (p[3]!=255) return false;
	}
	return true;
}

void blend(unsigned seq)
{
	GLuint target=0,images[3]{},vao=0,pack=0;
	glGenTextures(3,images);
	glBindTexture(GL_TEXTURE_2D,images[2]);
	glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,128,128,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
	glGenFramebuffers(1,&target);
	glBindFramebuffer(GL_FRAMEBUFFER,target);
	glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,images[2],0);
	check(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"blend FBO");
	const auto pipeline=textureProgram();
	glUseProgram(pipeline);
	const auto base=glGetUniformLocation(pipeline,"base");
	const auto overlay=glGetUniformLocation(pipeline,"overlay");
	const auto turn=glGetUniformLocation(pipeline,"turn");
	check(base>=0 && overlay>=0 && turn>=0,"blend uniforms");
	const unsigned rotation=seq==1?1:3;
	glUniform1i(base,0);
	glUniform1i(overlay,1);
	glUniform1i(turn,rotation);
	glGenVertexArrays(1,&vao);
	glBindVertexArray(vao);
	for (unsigned layer=0;layer<2;++layer) {
		glActiveTexture(GL_TEXTURE0+layer);
		glBindTexture(GL_TEXTURE_2D,images[layer]);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
		const unsigned n=layer?32:64;
		uint8_t source[64*64*4];
		for (unsigned y=0;y<n;++y) for (unsigned x=0;x<n;++x) {
			auto* p=source+4*(n*y+x);
			p[0]=layer?255-4*x:3*x;
			p[1]=layer?255-5*y:2*y;
			p[2]=layer?191:64;
			p[3]=layer?85*((x+y+1)%4):255;
		}
		glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8UI,n,n,0,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,source);
	}
	constexpr unsigned bytes=128*128*4;
	glGenBuffers(1,&pack);
	glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);
	glBufferData(GL_PIXEL_PACK_BUFFER,bytes,nullptr,GL_STREAM_READ);
	glViewport(0,0,128,128);
	glDisable(GL_DITHER);
	glDrawArrays(GL_TRIANGLES,0,3);
	glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
	const auto ready=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
	check(ready && glGetError()==GL_NO_ERROR,"blend fence");
	glFlush();
	const auto wait=glClientWaitSync(ready,0,1000000000ULL);
	check(wait==GL_ALREADY_SIGNALED || wait==GL_CONDITION_SATISFIED,"blend completion");
	const auto* rgba=static_cast<const uint8_t*>(glMapBufferRange(GL_PIXEL_PACK_BUFFER,0,bytes,GL_MAP_READ_BIT));
	check(rgba && blendMatches(rgba,rotation) && !blendMatches(rgba,4-rotation),"layer pixels");
	rememberView(rgba,seq);
	check(glUnmapBuffer(GL_PIXEL_PACK_BUFFER)==GL_TRUE,"blend pack");
	glDeleteSync(ready);
	glDeleteBuffers(1,&pack);
	glDeleteVertexArrays(1,&vao);
	glDeleteFramebuffers(1,&target);
	glDeleteTextures(3,images);
	glUseProgram(0);
	glDeleteProgram(pipeline);
	check(glGetError()==GL_NO_ERROR,"blend cleanup");
}


// Two intersecting quads per view. A single draw has sixteen 32x32
// viewports in one PBO. This is one completion, not sixteen frame times.
static bool depthMatches(const uint8_t* rgba,unsigned first)
{
	for (unsigned y=0;y<128;++y) for (unsigned x=0;x<128;++x) {
		const unsigned i=(y/32)*4+x/32;
		const unsigned serial=first+i;
		const auto* p=rgba+4*(y*128+x);
		const bool near=x%32<2+(7*serial)%29;
		if (p[0]!=(near?255:0) || p[1]!=serial || p[2]!=(near?0:255) || p[3]!=255)
			return false;
	}
	return true;
}

void depthScene(unsigned first)
{
	const auto enable=reinterpret_cast<decltype(&::glEnable)>(eglGetProcAddress("glEnable"));
	check(enable,"glEnable");
	GLuint target=0,images[2]{},vao=0,pack=0;
	glGenFramebuffers(1,&target);
	glBindFramebuffer(GL_FRAMEBUFFER,target);
	glGenTextures(2,images);
	for (int i=0;i<2;++i) {
		glBindTexture(GL_TEXTURE_2D,images[i]);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
		glTexImage2D(GL_TEXTURE_2D,0,i?GL_DEPTH_COMPONENT24:GL_RGBA8,128,128,0,
			i?GL_DEPTH_COMPONENT:GL_RGBA,i?GL_UNSIGNED_INT:GL_UNSIGNED_BYTE,nullptr);
		glFramebufferTexture2D(GL_FRAMEBUFFER,i?GL_DEPTH_ATTACHMENT:GL_COLOR_ATTACHMENT0,
			GL_TEXTURE_2D,images[i],0);
	}
	check(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,"depth FBO");
	const auto pipeline=glCreateProgram();
	auto attach=[&](GLenum type,const char* source) {
		const auto shader=glCreateShader(type);
		glShaderSource(shader,1,&source,nullptr);
		glCompileShader(shader);
		GLint ok=0;
		glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
		check(ok,"depth shader");
		glAttachShader(pipeline,shader);
		glDeleteShader(shader);
	};
	attach(GL_VERTEX_SHADER,R"(#version 330 core
		uniform int firstView;
		flat out vec3 tint;
		const vec2 corners[6]=vec2[6](vec2(0,0),vec2(1,0),vec2(0,1),
			vec2(0,1),vec2(1,0),vec2(1,1));
		void main(){
			int n=gl_VertexID/12, serial=firstView+n;
			bool slope=gl_VertexID%12>=6;
			vec2 q=corners[gl_VertexID%6];
			vec2 xy=(vec2(n%4,n/4)+q)*0.5-1.0;
			float z=slope?(32.0*q.x-float(2+(7*serial)%29))/64.0:0.0;
			gl_Position=vec4(xy,z,1.0);
			tint=vec3(slope?1.0:0.0,float(serial)/255.0,slope?0.0:1.0);
		}
	)");
	attach(GL_FRAGMENT_SHADER,R"(#version 330 core
		flat in vec3 tint;
		out vec4 color;
		void main(){color=vec4(tint,1.0);}
	)");
	glLinkProgram(pipeline);
	GLint ok=0;
	glGetProgramiv(pipeline,GL_LINK_STATUS,&ok);
	check(ok,"depth link");
	glUseProgram(pipeline);
	const auto key=glGetUniformLocation(pipeline,"firstView");
	check(key>=0,"depth uniform");
	glUniform1i(key,first);
	glGenVertexArrays(1,&vao);
	glBindVertexArray(vao);
	glGenBuffers(1,&pack);
	glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);
	glBufferData(GL_PIXEL_PACK_BUFFER,65536,nullptr,GL_STREAM_READ);
	glViewport(0,0,128,128);
	glDisable(GL_DITHER);
	enable(GL_DEPTH_TEST);
	glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
	glDrawArrays(GL_TRIANGLES,0,192);
	glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
	const auto ready=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
	check(ready && glGetError()==GL_NO_ERROR,"depth fence");
	glFlush();
	const auto wait=glClientWaitSync(ready,0,1000000000ULL);
	check(wait==GL_ALREADY_SIGNALED || wait==GL_CONDITION_SATISFIED,"depth completion");
	const auto* rgba=static_cast<const uint8_t*>(glMapBufferRange(GL_PIXEL_PACK_BUFFER,0,65536,GL_MAP_READ_BIT));
	check(rgba && depthMatches(rgba,first) && !depthMatches(rgba,first==1?17:1),"depth pixels");
	rememberView(rgba,first);
	check(glUnmapBuffer(GL_PIXEL_PACK_BUFFER)==GL_TRUE,"depth pack");
	glDeleteSync(ready);
	glDeleteBuffers(1,&pack);
	glDeleteVertexArrays(1,&vao);
	glDeleteFramebuffers(1,&target);
	glDeleteTextures(2,images);
	glUseProgram(0);
	glDeleteProgram(pipeline);
	check(glGetError()==GL_NO_ERROR,"depth cleanup");
}


// Independent expectation for the readback. Do not compare against the
// uploaded mutable arrays: an incorrect host upload could otherwise agree
// with its own expected image. Work from the frame serial and pixel position.
bool matchTexture(const uint8_t* pixels,unsigned seq,bool report=false)
{
	if (!pixels || seq<1 || seq>32) return false;
	for (unsigned y=0;y<128;++y) for (unsigned x=0;x<128;++x) {
		const unsigned i=x/4,j=y/4;
		unsigned u=i,v=j;
		switch (seq%4) {
			case 1: u=j; v=31-i; break;
			case 2: u=31-i; v=31-j; break;
			case 3: u=31-j; v=i; break;
		}
		const unsigned bg[3]={(7*seq+3*(x/2))%256,
			(13*(y/2)+5*seq)%256,(11*(x/2)+17*(y/2)+19*seq)%256};
		const unsigned fg[3]={(7*seq+3*u+51)%256,
			(13*v+5*seq+73)%256,(11*u+17*v+19*seq+97)%256};
		const unsigned alpha=85*((u+v+seq)%4);
		const auto* actual=pixels+4*(128*y+x);
		for (unsigned c=0;c<4;++c) {
			const unsigned expected=c==3?255:(bg[c]*(255-alpha)+fg[c]*alpha+127)/255;
			if (actual[c]!=expected) {
				if (report) std::fprintf(stderr,
					"frame=%u x=%u y=%u channel=%u expected=%u actual=%u\n",
					seq,x,y,c,expected,unsigned(actual[c]));
				return false;
			}
		}
	}
	return true;
}

// Evaluate the physical output in readback order without using the
// mutable desktop/Y/UV uploads as the reference. The foreground strip
// keeps its desktop RGB; P010 retains its extra precision until clamp.
bool matchPanel(const uint8_t* pixels,unsigned first,bool ten,bool report=false)
{
	if (!pixels || (first!=1 && first!=17)) return false;
	const bool right=first==1;
	const int scale=ten?4:1,alpha=ten?149:255;
	const auto sample=[=](int offset) -> int {
		return (17*offset+offset/7+offset/239+13*int(first)+int(ten))%(256*scale);
	};
	for (int row=0;row<1920;++row) for (int col=0;col<1200;++col) {
		const int x=right?1919-row:row,y=right?1199-col:col;
		const int desktop[3]={(7*x+y)%256,(13*y)%256,(x+3*y)%256};
		const auto* actual=pixels+4*(1200*row+col);
		const auto mismatch=[&](const char* kind,unsigned c,int expected) {
			if (report) std::fprintf(stderr,
				"FAIL panel %s pixel first=%u ten=%u x=%d y=%d row=%d col=%d channel=%u expected=%d actual=%u\n",
				kind,first,unsigned(ten),x,y,row,col,c,expected,unsigned(actual[c]));
			return false;
		};
		if (actual[3]!=255) return mismatch("alpha",3,255);
		if (y<168 || y>=1032 || x<192 || x>=1728 || (x>=789 && x<1043)) {
			for (unsigned c=0;c<3;++c)
				if (actual[c]!=desktop[c]) return mismatch("desktop",c,desktop[c]);
			continue;
		}
		const int u=(x-192)/6,v=(y-168)/6;
		const int level=76309*(sample(v*256+u)-16*scale);
		const int offset=256*144+(v/2)*256+(u&~1);
		const int cb=sample(offset)-128*scale,cr=sample(offset+1)-128*scale;
		const int channel[3]={level+cr*(right?117489:104597),
			level-cb*(right?13975:25675)-cr*(right?34925:53279),
			level+cb*(right?138438:132201)};
		for (unsigned c=0;c<3;++c) {
			const int value=(channel[c]+32768*scale)/(65536*scale);
			const int clipped=value<0?0:value>255?255:value;
			const int expected=(clipped*alpha+desktop[c]*(255-alpha)+127)/255;
			if (actual[c]!=expected) return mismatch("SDR",c,expected);
		}
	}
	return true;
}

// A frame must contain completed requests beyond the immediate pre-draw
// sample. A setup/resize completion since the previous frame is not enough.
bool freshFrameReceipt(const RcsReceipt& before,const RcsReceipt& after)
{
	return before.valid() && after.valid() && before.openGeneration==after.openGeneration
		&& after.submitted==after.completed && after.completed>before.submitted;
}

using ReadReceipt=uint32_t (*)(void*,uint32_t);

template<class Use>
void drawTextures(EGLContext writer,EGLContext reader,const Use& use,unsigned first,
	TextureStats& stats,unsigned& checked,ReadReceipt query,RcsFrames& hardware)
{
	const bool software=!query;
	GLuint readFbo=0,pack=0;
	glGenFramebuffers(1,&readFbo);
	glBindFramebuffer(GL_READ_FRAMEBUFFER,readFbo);
	glGenBuffers(1,&pack);
	glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);
	glBufferData(GL_PIXEL_PACK_BUFFER,sizeof(stats.prior),nullptr,GL_STREAM_READ);
	use(writer);
	check(coreContext(false) && adapter(software),"texture writer GPU");
	Exchange exchange;
	check(exchange.create(reader,128,128),"texture target");
	const auto pipeline=textureProgram();
	glUseProgram(pipeline);
	const auto base=glGetUniformLocation(pipeline,"base");
	const auto overlay=glGetUniformLocation(pipeline,"overlay");
	const auto turn=glGetUniformLocation(pipeline,"turn");
	check(base>=0 && overlay>=0 && turn>=0,"texture uniforms");
	glUniform1i(base,0);
	glUniform1i(overlay,1);
	GLuint vao=0,layers[2]{};
	glGenVertexArrays(1,&vao);
	glBindVertexArray(vao);
	glGenTextures(2,layers);
	for (unsigned i=0;i<2;++i) {
		glActiveTexture(GL_TEXTURE0+i);
		glBindTexture(GL_TEXTURE_2D,layers[i]);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
	}
	glViewport(0,0,128,128);
	glDisable(GL_DITHER);
	uint8_t bg[64][64][4],fg[32][32][4];
	for (unsigned seq=first;seq<first+16;++seq) {
		const auto start=stats.now(CLOCK_MONOTONIC),cpuStart=stats.now(CLOCK_PROCESS_CPUTIME_ID);
		check(exchange.begin(),"texture ownership");
		const auto upload=[&](unsigned layer,auto& pixels) {
			constexpr unsigned n=sizeof(pixels)/sizeof(pixels[0]);
			for (unsigned y=0;y<n;++y) for (unsigned x=0;x<n;++x) {
				auto& p=pixels[y][x];
				p[0]=uint8_t(7*seq+3*x+layer*51);
				p[1]=uint8_t(13*y+5*seq+layer*73);
				p[2]=uint8_t(11*x+17*y+19*seq+layer*97);
				p[3]=layer?uint8_t(85*((x+y+seq)%4)):255;
			}
			glActiveTexture(GL_TEXTURE0+layer);
			// The preceding frame has passed actual readback and reclaim.
			// A new upload must not overwrite an earlier input resource.
			if (seq!=first) {
				GLuint replacement=0;
				glGenTextures(1,&replacement);
				check(replacement && replacement!=layers[0] && replacement!=layers[1]
					&& glGetError()==GL_NO_ERROR,"replacement texture");
				glBindTexture(GL_TEXTURE_2D,replacement);
				glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
				glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
				check(glGetError()==GL_NO_ERROR,"replacement texture setup");
				glDeleteTextures(1,&layers[layer]);
				layers[layer]=replacement;
				check(glGetError()==GL_NO_ERROR,"retired texture release");
			}
			glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8UI,n,n,0,GL_RGBA_INTEGER,GL_UNSIGNED_BYTE,pixels);
			check(glGetError()==GL_NO_ERROR,"texture upload");
		};
		upload(0,bg);
		upload(1,fg);
		glUniform1i(turn,seq%4);
		// Exclude submissions already attributed to setup or uploads.
		RcsReceipt before{};
		if (!software)
			check(adapter(false) && query(&before,sizeof(before))==1 && before.valid(),
				"texture RCS baseline");
		glDrawArrays(GL_TRIANGLES,0,3);
		Ticket t{};
		check(exchange.publish(t),"texture producer fence");
		use(reader);
		readFrame(exchange,t,128,128,[&](const uint8_t* data) {
			check(!stats.count || std::memcmp(data,stats.prior,sizeof(stats.prior)),
				"repeated texture frame");
			check(matchTexture(data,seq,true),"texture pixels");
			// Refuse a match for the preceding serial as well.
			if (seq>first) check(!matchTexture(data,seq-1),"stale texture frame");
			std::memcpy(stats.prior,data,sizeof(stats.prior));
			checked+=128*128;
		});
		use(writer);
		check(exchange.reclaim(t),"texture return");
		RcsReceipt receipt{};
		if (!software) {
			check(adapter(false) && query(&receipt,sizeof(receipt))==1
				&& freshFrameReceipt(before,receipt) && hardware.accept(receipt),
				"no fresh completion for texture frame");
		}
		stats.record(start,cpuStart);
		if (!software)
			check(std::printf("IRIS_RCS_TEXTURE=%u completed=%llu submitted=%llu pixels=16384 new_requests=%llu\n",
				seq+(first==1?0:2),(unsigned long long)receipt.completed,(unsigned long long)receipt.submitted,
				(unsigned long long)(receipt.submitted-before.submitted))>0
				&& std::fflush(stdout)==0,"Iris frame receipt");
	}

	check(adapter(software),"lost texture writer");
	glDeleteVertexArrays(1,&vao);
	glDeleteTextures(2,layers);
	glUseProgram(0);
	glDeleteProgram(pipeline);
	check(glGetError()==GL_NO_ERROR,"texture source cleanup");
	use(reader);
	check(adapter(software),"lost texture reader");
	glDeleteFramebuffers(1,&readFbo);
	glDeleteBuffers(1,&pack);
	check(glGetError()==GL_NO_ERROR,"texture reader cleanup");
	use(writer);
	check(exchange.destroy(),"texture writer cleanup");
}

// Run the actual desktop shader with uncompressed NV12 and P010 patterns.
// No VA, scanout or video engine credit. Coordinates below are logical,
// independently inverted for the physical 1200x1920, stride 4800 target.
template<class Use>
void panelFrames(EGLContext writer,EGLContext reader,const Use& use,unsigned first,
	unsigned& checked,ReadReceipt query,RcsFrames& hardware)
{
	constexpr int width=1200,height=1920,bytes=width*height*4;
	const bool right=first==1;
	use(reader);
	GLuint read=0,pack=0;
	glGenFramebuffers(1,&read);
	glBindFramebuffer(GL_READ_FRAMEBUFFER,read);
	glGenBuffers(1,&pack);
	glBindBuffer(GL_PIXEL_PACK_BUFFER,pack);
	glBufferData(GL_PIXEL_PACK_BUFFER,bytes,nullptr,GL_STREAM_READ);
	use(writer);
	Exchange image;
	check(image.create(reader,width,height),"panel texture");
	const auto program=textureProgram(true);
	glUseProgram(program);
	auto loc=[&](const char* name) {
		const auto id=glGetUniformLocation(program,name);
		check(id>=0,name);
		return id;
	};
	glUniform1i(loc("desk"),0);
	glUniform1i(loc("luma"),1);
	glUniform1i(loc("chroma"),2);
	glUniform1i(loc("third"),2);
	glUniform1i(loc("separateUV"),0);
	glUniform1i(loc("fullRange"),0);
	glUniform1i(loc("angle"),right?90:270);
	glUniform1i(loc("hd"),right?1:0);
	// A strip covered by a foreground window must keep desktop pixels.
	glUniform4i(loc("target"),192,168,1536,864);
	glUniform4i(loc("picture"),0,0,256,144);
	glUniform4i(loc("visible[0]"),192,168,597,864);
	glUniform4i(loc("visible[1]"),1043,168,685,864);
	glUniform1i(loc("count"),2);
	GLuint vao=0,layers[3]{};
	glGenVertexArrays(1,&vao);
	glBindVertexArray(vao);
	glGenTextures(3,layers);
	for (int i=0;i<3;++i) {
		glActiveTexture(GL_TEXTURE0+i);
		glBindTexture(GL_TEXTURE_2D,layers[i]);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
	}
	glViewport(0,0,width,height);
	glDisable(GL_DITHER);
	auto* bg=static_cast<uint8_t*>(std::malloc(bytes));
	check(bg,"desktop allocation");
	for (int y=0;y<width;++y) for (int x=0;x<height;++x) {
		auto* p=bg+4*(height*y+x);
		p[0]=uint8_t(7*x+y);
		p[1]=uint8_t(13*y);
		p[2]=uint8_t(x+3*y);
		p[3]=255;
	}
	glActiveTexture(GL_TEXTURE0);
	glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,height,width,0,GL_RGBA,GL_UNSIGNED_BYTE,bg);
	constexpr int samples=256*144;
	for (int ten=0;ten<2;++ten) {
		check(image.begin(),"panel start");
		const int scale=ten?4:1,alpha=ten?149:255;
		glUniform1i(loc("scale10"),scale);
		glUniform1i(loc("shift"),ten?6:0);
		glUniform1i(loc("opacity"),alpha);
		const auto source=[=](int pos) {
			return (pos*17+pos/7+pos/239+13*first+ten)%(256*scale);
		};
		auto upload=[&](auto* data) {
			for (int i=0;i<samples*3/2;++i) data[i]=source(i)<<(ten?6:0);
			const auto type=ten?GL_UNSIGNED_SHORT:GL_UNSIGNED_BYTE;
			glActiveTexture(GL_TEXTURE1);
			glTexImage2D(GL_TEXTURE_2D,0,ten?GL_R16UI:GL_R8UI,256,144,0,GL_RED_INTEGER,type,data);
			glActiveTexture(GL_TEXTURE2);
			glTexImage2D(GL_TEXTURE_2D,0,ten?GL_RG16UI:GL_RG8UI,128,72,0,GL_RG_INTEGER,type,data+samples);
		};
		if (ten) { static uint16_t data[samples*3/2]; upload(data); }
		else { static uint8_t data[samples*3/2]; upload(data); }
		check(glGetError()==GL_NO_ERROR,"panel source");
		RcsReceipt before{},after{};
		if (query) check(adapter(false) && query(&before,sizeof(before))==1 && before.valid(),"panel baseline");
		glDrawArrays(GL_TRIANGLES,0,3);
		Ticket t{};
		check(image.publish(t),"panel producer fence");
		use(reader);
		readFrame(image,t,width,height,[&](const uint8_t* result) {
			check(matchPanel(result,first,ten,true),"panel pixels");
			check(!matchPanel(result,first,!ten)
				&& !matchPanel(result,first==1?17:1,ten),"stale panel frame");
			checked+=width*height;
		});
		use(writer);
		check(image.reclaim(t),"panel consumer fence");
		if (query) {
			check(adapter(false) && query(&after,sizeof(after))==1
				&& freshFrameReceipt(before,after) && hardware.accept(after),"panel RCS completion");
			std::printf("IRIS_RCS_TEXTURE=%u completed=%llu submitted=%llu pixels=2304000 new_requests=%llu\n",
				(right?17u:35u)+ten,(unsigned long long)after.completed,(unsigned long long)after.submitted,
				(unsigned long long)(after.submitted-before.submitted));
		}
	}
	std::free(bg);
	glDeleteVertexArrays(1,&vao);
	glDeleteTextures(3,layers);
	glUseProgram(0);
	glDeleteProgram(program);
	check(glGetError()==GL_NO_ERROR,"panel cleanup");
	use(reader);
	glDeleteFramebuffers(1,&read);
	glDeleteBuffers(1,&pack);
	check(glGetError()==GL_NO_ERROR,"panel reader cleanup");
	use(writer);
	check(image.destroy(),"panel writer cleanup");
	if (query) check(hardware.end(),"texture RCS completion accounting");
}

bool cycle(bool software,bool dispatch,unsigned first,RcsFrames& hardware,unsigned& checked,
	bool images,TextureStats* texture,bool single,bool layers,bool depth)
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
	const auto share=images?EGL_NO_CONTEXT:writer;
	const auto reader=writer && !dispatch && !single ? eglCreateContext(display,config,share,gl) : EGL_NO_CONTEXT;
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
	if (!writer || (pbuffer && !surface) || (!dispatch && !single && !reader)) {
		failureStage=(pbuffer && !surface)?"egl-pbuffer":!writer?(dispatch?"egl-context-43":"egl-context-33")
			:images?"egl-independent-reader":"egl-share";
		close();
		return false;
	}
	use((dispatch || single)?writer:reader);
	if (!loadGl() || !coreContext(dispatch) || !adapter(software)) { close(); return false; }
	if (images) {
		const bool ok=textureImages(display,writer,reader,use,first!=1,checked);
		close();
		return ok;
	}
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
		// Record the actual file before the first EXECBUFFER2. The private
		// refusal path exits without flushing user buffers or draining GL.
		check(std::printf("IRIS_FD file=%llu\n",(unsigned long long)receipt.openGeneration)>0
			&& std::fflush(stdout)==0,"Iris file receipt");
	}
	if (single) {
		if (depth) depthScene(first);
		else if (layers) blend(first);
		else triangle(first);
		checked+=(layers || depth)?16384:1024;
		if (!software) {
			check(adapter(false) && query(&receipt,sizeof(receipt))==1
				&& receipt.submitted==receipt.completed && hardware.accept(receipt)
				&& hardware.end(),"triangle RCS retirement");
			check(std::printf(depth?"IRIS_RCS_DEPTH=%u completed=%llu submitted=%llu pixels=16384\n"
				:layers?"IRIS_RCS_BLEND=%u completed=%llu submitted=%llu pixels=16384\n"
				:"IRIS_RCS_TRIANGLE=%u completed=%llu submitted=%llu pixels=1024\n",
				first,(unsigned long long)receipt.completed,(unsigned long long)receipt.submitted)>0
				&& std::fflush(stdout)==0,"Iris frame receipt");
		}
		close();
		return true;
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
	if (texture) {
		drawTextures(writer,reader,use,first,*texture,checked,query,hardware);
		panelFrames(writer,reader,use,first,checked,query,hardware);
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
		// Resize and buffer updates can themselves submit work. Do not
		// count them as the following frame's fresh RCS completion.
		RcsReceipt before{};
		if (!software)
			check(adapter(false) && query(&before,sizeof(before))==1 && before.valid(),
				"draw RCS baseline");
		glClear(GL_COLOR_BUFFER_BIT);
		glDrawArrays(GL_TRIANGLES,0,3);
		Ticket t{};
		check(exchange.publish(t),"producer fence");
		use(reader);
		readFrame(exchange,t,width,height,[&](const uint8_t* data) {
			check(match(data,seq,width,height) && !match(data,seq+4,width,height),"pixels and stale frame");
			checked+=width*height;
		});
		use(writer);
		check(exchange.reclaim(t),"texture return");
		if (!software) {
			check(adapter(false) && query(&receipt,sizeof(receipt))==1
				&& freshFrameReceipt(before,receipt) && hardware.accept(receipt),
				"no fresh completion for frame");
			check(std::printf("IRIS_RCS_FRAME=%u completed=%llu submitted=%llu pixels=%d\n",
				seq,(unsigned long long)receipt.completed,(unsigned long long)receipt.submitted,width*height)>0
				&& std::fflush(stdout)==0,"Iris frame receipt");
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
	const bool images=!std::strcmp(argv[1],"--check-texture-images");
	const bool layers=!std::strcmp(argv[1],"--blend-software") || !std::strcmp(argv[1],"--blend-iris");
	const bool depth=!std::strcmp(argv[1],"--depth-software") || !std::strcmp(argv[1],"--depth-iris");
	const bool single=depth || layers || !std::strcmp(argv[1],"--triangle-software") || !std::strcmp(argv[1],"--triangle-iris");
	const bool sw=images || !std::strcmp(argv[1],"--depth-software") || !std::strcmp(argv[1],"--blend-software") || !std::strcmp(argv[1],"--triangle-software") || !std::strcmp(argv[1],"--software") || !std::strcmp(argv[1],"--compute-software")
		|| !std::strcmp(argv[1],"--texture-software");
	const bool texture=!std::strcmp(argv[1],"--texture-iris") || !std::strcmp(argv[1],"--texture-software");
	const bool dispatch=!std::strcmp(argv[1],"--compute-software") || !std::strcmp(argv[1],"--compute-iris");
	if (!sw && !dispatch && !single && !texture && std::strcmp(argv[1],"--require-iris")) return 2;
#ifdef __HAIKU__
	if (sw && setenv("GALLIUM_DRIVER","softpipe",1)) return 1;
	// Opt in only in this isolated test process, before any GL workers.
	if (!sw && setenv("N150_IRIS_STOP_ON_ERROR","1",1)) return 2;
#endif
	// Shared first-frame surfaces also cross a private PPGTT
	// boundary. Both contexts must use the same uncompressed layout.
	if (!dispatch && !sw && (setenv("INTEL_DEBUG",depth?"noccs,nofc,nohiz":"noccs,nofc",1)
		|| setenv("mesa_glthread","false",1) || setenv("MESA_SHADER_CACHE_DISABLE","true",1))) return 2;
	if (sw && setenv("LIBGL_ALWAYS_SOFTWARE","1",1)) return 1;
	RcsFrames hardware;
	static TextureStats stats;
	unsigned checked=0;
	if (!loadClient() || !cycle(sw,dispatch,1,hardware,checked,images,texture?&stats:nullptr,single,layers,depth)) {
		std::printf("UNSUPPORTED stage=%s\n",failureStage);
		return 77;
	}
	check(cycle(sw,dispatch,17,hardware,checked,images,texture?&stats:nullptr,single,layers,depth),"reopen");
	check(hardware.frames()==(sw?0u:(dispatch || single)?2u:texture?36u:32u),"wrong RCS receipt count");
	if ((layers || depth) && !exportViews()) {
		std::fprintf(stderr,"FAIL picture transport\n");
		return 1;
	}
	const char* renderer=sw?softwareRenderer():"iris-46d4";
	if (depth) {
		check(checked==32768,"depth pixel count");
		std::printf("PASS adapter=%s cycles=2 contexts=2 views=32 draws=2 exact_pixels=32768 "
			"depth=24 stale_refused=2 rcs_receipts=%s scanout=NOT_RUN\n",renderer,sw?"NOT_RUN":"2");
	} else if (layers) {
		check(checked==32768,"layer pixel count");
		std::printf("PASS adapter=%s cycles=2 contexts=2 blends=2 exact_pixels=32768 "
			"turns=1,3 stale_refused=2 rcs_receipts=%s scanout=NOT_RUN\n",renderer,sw?"NOT_RUN":"2");
	} else if (single) {
		check(checked==2048,"triangle pixel count");
		std::printf("PASS adapter=%s cycles=2 contexts=2 triangles=2 exact_pixels=2048 "
			"stale_refused=2 rcs_receipts=%s scanout=NOT_RUN\n",renderer,sw?"NOT_RUN":"2");
	} else if (texture) {
		check(checked==524288+9216000,"texture pixel count");
		stats.report();
		std::printf("PASS adapter=%s cycles=2 contexts=4 texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=%u nv12=2 p010=2 "
			"rcs_receipts=%u scanout=NOT_RUN\n",renderer,checked-524288,hardware.frames());
	} else if (images) {
		// Three reads of each 26x14 Y + 13x7 UV plane pair, then two
		// reads at 18x10 + 9x5, each in both 8- and 16-bit formats.
		check(checked==6534,"image byte count");
		std::printf("PASS adapter=%s cycles=2 independent_contexts=4 images=8 formats=R8UI,RG8UI,R16UI,RG16UI "
			"exact_bytes=%u updates=4 after_destroy=8 rejected=24 cpu_upload=1 cpu_readback=1 "
			"rcs_receipts=NOT_RUN scanout=NOT_RUN\n",renderer,checked);
	} else if (dispatch) {
		std::printf("PASS adapter=%s cycles=2 compute=2 checked_words=6144 rcs_receipts=%s scanout=NOT_RUN\n",
			renderer,sw?"NOT_RUN":"2");
	} else {
		check(checked==35840,"resize pixel count");
		std::printf("PASS adapter=%s cycles=2 contexts=4 frames=32 exact_pixels=%u resizes=6 "
			"stale_refused=32 rcs_receipts=%s scanout=NOT_RUN\n",renderer,checked,sw?"NOT_RUN":"32");
	}
	return 0;
}
