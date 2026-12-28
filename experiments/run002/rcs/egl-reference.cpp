// SPDX-License-Identifier: MIT
// Mesa reference for the fixed, off-screen RCS scene. Never submits the
// native batch or fabricates a retired ticket for a software-rendered image.
#define GL_GLEXT_PROTOTYPES 1
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/glcorearb.h>
#include "reference-fixture.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>

namespace {
using namespace n150_copy;

void require(bool ok,const char* operation)
{
	if (!ok) {
		std::fprintf(stderr,"failed %s EGL=%#x GL=%#x\n",operation,eglGetError(),glGetError());
		std::exit(EXIT_FAILURE);
	}
}

bool extension(const char* list,std::string_view wanted)
{
	if (!list) return false;
	std::string_view rest(list);
	while (!rest.empty()) {
		const auto end=rest.find(' ');
		if (rest.substr(0,end)==wanted) return true;
		if (end==rest.npos) break;
		rest.remove_prefix(end+1);
	}
	return false;
}

void checkAdapter(EGLDisplay display)
{
	// Query the device of the active display, not the first enumerated
	// device. A renderer substring alone does not identify this path.
	require(extension(eglQueryString(EGL_NO_DISPLAY,EGL_EXTENSIONS),"EGL_EXT_device_query"),
		"EGL device query");
	const auto queryDisplay=reinterpret_cast<PFNEGLQUERYDISPLAYATTRIBEXTPROC>(
		eglGetProcAddress("eglQueryDisplayAttribEXT"));
	const auto queryDevice=reinterpret_cast<PFNEGLQUERYDEVICESTRINGEXTPROC>(
		eglGetProcAddress("eglQueryDeviceStringEXT"));
	EGLAttrib device=0;
	require(queryDisplay && queryDevice && queryDisplay(display,EGL_DEVICE_EXT,&device)
		&& device,"current device");
	const auto* extensions=queryDevice(reinterpret_cast<EGLDeviceEXT>(device),EGL_EXTENSIONS);
	const auto* renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
	const auto software=[](const char* list,const char* name) {
		return name && std::string_view(name).find("llvmpipe (")==0
			&& extension(list,"EGL_MESA_device_software");
	};
	require(software(extensions,renderer),"Mesa software device and llvmpipe context");
	require(!software("EGL_MESA_device_software_extra",renderer)
		&& !software(extensions,"Mesa Intel(R) Graphics")
		&& !software(nullptr,renderer),"reject mismatched device evidence");
}

GLuint shader(GLenum type,const char* source)
{
	const GLuint handle=glCreateShader(type);
	glShaderSource(handle,1,&source,nullptr);
	glCompileShader(handle);
	GLint ok=0;
	glGetShaderiv(handle,GL_COMPILE_STATUS,&ok);
	if (!ok) {
		char log[1024]{};
		glGetShaderInfoLog(handle,sizeof(log),nullptr,log);
		std::fprintf(stderr,"%s\n",log);
	}
	require(ok,"compile");
	return handle;
}

bool match(const uint32_t* pixels,unsigned variant)
{
	// An independent edge test at sample centers. Coordinates doubled.
	constexpr int v[][2]={{8,8},{56,8},{56,56},{8,56}};
	unsigned edges=0;
	for (int y=0;y<32;++y) for (int x=0;x<32;++x) {
		bool inside=true,tie=false;
		for (unsigned j=0;j<3;++j) {
			const auto& a=v[(variant+j)%4];
			const auto& b=v[(variant+(j+1)%3)%4];
			const int side=(b[0]-a[0])*(2*y+1-a[1])-(b[1]-a[1])*(2*x+1-a[0]);
			inside &= side>=0;
			tie |= side==0;
		}
		const auto pixel=pixels[y*32+x];
		if (inside && tie) {
			++edges;
			if (pixel!=kRcsPoison && pixel!=kRcsColor) return false;
		} else if (pixel!=(inside ? kRcsColor : kRcsPoison)) return false;
	}
	return edges==24;
}

// Exercise the real 4800-byte portrait pitch too. Guard both rows
// outside the 32x32 rectangle and both sides of every scanline.
constexpr unsigned stride=4800/4, rows=34, left=73;
constexpr uint32_t untouched=0x5c33a176;
// A second pbuffer with margins. No native window or physical presentation.
void presentPbuffer(GLuint pack,const uint32_t (&pixels)[1024],bool flip)
{
	GLuint texture=0,framebuffer=0;
	glGenTextures(1,&texture);
	glBindTexture(GL_TEXTURE_2D,texture);
	glBindBuffer(GL_PIXEL_UNPACK_BUFFER,pack);
	glPixelStorei(GL_UNPACK_ROW_LENGTH,stride);
	glPixelStorei(GL_UNPACK_SKIP_ROWS,1);
	glPixelStorei(GL_UNPACK_SKIP_PIXELS,left);
	glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,32,32,0,GL_BGRA,GL_UNSIGNED_BYTE,nullptr);
	glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);
	glGenFramebuffers(1,&framebuffer);
	glBindFramebuffer(GL_READ_FRAMEBUFFER,framebuffer);
	glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
	require(glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE,
		"shared pack to presentation texture");
	glDisable(GL_DITHER);
	glClearColor(0,0,0,1);
	glClear(GL_COLOR_BUFFER_BIT);
	glBlitFramebuffer(0,0,32,32,11,flip?50:18,43,flip?18:50,GL_COLOR_BUFFER_BIT,GL_NEAREST);
	glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
	glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
	uint32_t canvas[64][96];
	glReadPixels(0,0,96,64,GL_BGRA,GL_UNSIGNED_BYTE,canvas);
	for (int y=0;y<64;++y) for (int x=0;x<96;++x) {
		const bool inside=x>=11 && x<43 && y>=18 && y<50;
		const auto expected=inside ? pixels[(flip ? 49-y : y-18)*32+x-11]:0xff000000u;
		require(canvas[y][x]==expected,"presentation pixel or margin");
	}
	glDeleteFramebuffers(1,&framebuffer);
	glDeleteTextures(1,&texture);
	require(glGetError()==GL_NO_ERROR,"present and release GL resources");
}

struct Readback {
	GLuint buffer=0;
	GLsync fence=nullptr;
	unsigned variant=0;
	uint32_t sequence=0,nonce=0;
	DmaPage pages[kRcsVmPages]{};
	uint64_t handle=0;
	RcsReferenceUpload upload;
	ReferenceTicket ticket{};

	static ReferenceWait wait(void* token)
	{
		const auto status=glClientWaitSync(static_cast<GLsync>(token),
			GL_SYNC_FLUSH_COMMANDS_BIT,1000000000ULL);
		if (status==GL_TIMEOUT_EXPIRED) return ReferenceWait::Pending;
		if (status==GL_ALREADY_SIGNALED || status==GL_CONDITION_SATISFIED)
			return ReferenceWait::Signaled;
		return ReferenceWait::Failed;
	}

	static ReferenceFence draw(void* context,const void* bytes,size_t size)
	{
		auto& slot=*static_cast<Readback*>(context);
		glBufferData(GL_ARRAY_BUFFER,size,bytes,GL_STREAM_DRAW);
		glClear(GL_COLOR_BUFFER_BIT);
		glDrawArrays(GL_TRIANGLES,0,3);
		glBindBuffer(GL_PIXEL_PACK_BUFFER,slot.buffer);
		glReadPixels(0,0,32,32,GL_BGRA,GL_UNSIGNED_BYTE,nullptr);
		slot.fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
		if (glGetError()!=GL_NO_ERROR || !slot.fence) return {};
		return {slot.fence,wait};
	}

	void finish()
	{
		if (!fence) return;
		require(upload.finish(ticket)==ReferenceResult::Complete,"wait and release BO");
		glBindBuffer(GL_PIXEL_PACK_BUFFER,buffer);
		const auto* p=static_cast<const uint32_t*>(
			glMapBufferRange(GL_PIXEL_PACK_BUFFER,0,stride*rows*4,GL_MAP_READ_BIT));
		require(p!=nullptr,"pitched mapping");
		uint32_t pixels[1024];
		for (unsigned y=0;y<rows;++y) for (unsigned x=0;x<stride;++x) {
			const auto v=p[y*stride+x];
			if (y && y<=32 && x>=left && x<left+32)
				pixels[(y-1)*32+x-left]=v;
			else require(v==untouched,"pack padding");
		}
		require(match(pixels,variant),"BGRA reference");
		for (unsigned other=0;other<4;++other) {
			if (other!=variant) require(!match(pixels,other),"old image accepted");
		}
		require(validateRcsProofImage(pages,3,variant,sequence,nonce),"inactive image");
		require(checkRcsPixels(pixels,1024,variant,nonce,{})==RcsCheck::Pending,
			"GLsync cannot retire a native RCS job");
		require(glUnmapBuffer(GL_PIXEL_PACK_BUFFER)==GL_TRUE,"unmap");
		presentPbuffer(buffer,pixels,(sequence&4)!=0);
		glDeleteSync(fence);
		fence=nullptr;
		require(glGetError()==GL_NO_ERROR,"retire readback");
	}
};
}

int main()
{
	EGLDisplay display=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
	EGLint major=0,minor=0;
	require(display!=EGL_NO_DISPLAY && eglInitialize(display,&major,&minor),"display");
	require(eglBindAPI(EGL_OPENGL_API),"OpenGL API");
	const EGLint spec[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
		EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
	EGLConfig config{};
	EGLint count=0;
	require(eglChooseConfig(display,spec,&config,1,&count) && count==1,"config");
	const EGLint size[]={EGL_WIDTH,32,EGL_HEIGHT,32,EGL_NONE};
	EGLSurface surface=eglCreatePbufferSurface(display,config,size);
	const EGLint profile[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
		EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
	EGLContext ctx=eglCreateContext(display,config,EGL_NO_CONTEXT,profile);
	require(surface!=EGL_NO_SURFACE && ctx!=EGL_NO_CONTEXT
		&& eglMakeCurrent(display,surface,surface,ctx),"current");
	checkAdapter(display);
	EGLContext reader=eglCreateContext(display,config,ctx,profile);
	EGLContext isolated=eglCreateContext(display,config,EGL_NO_CONTEXT,profile);
	const EGLint outputSize[]={EGL_WIDTH,96,EGL_HEIGHT,64,EGL_NONE};
	EGLSurface output=eglCreatePbufferSurface(display,config,outputSize);
	require(reader!=EGL_NO_CONTEXT && isolated!=EGL_NO_CONTEXT && output!=EGL_NO_SURFACE,
		"shared reader, independent context and second drawable");
	const auto* renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
	std::printf("EGL %d.%d renderer=%s OpenGL=%s\n",major,minor,renderer,glGetString(GL_VERSION));

	const GLuint vs=shader(GL_VERTEX_SHADER,
		"#version 330 core\nlayout(location=0) in vec4 pos;void main(){gl_Position=pos;}");
	const GLuint fs=shader(GL_FRAGMENT_SHADER,
		"#version 330 core\nout vec4 color;void main(){color=vec4(1,.25,0,1);}");
	const GLuint program=glCreateProgram();
	glAttachShader(program,vs);
	glAttachShader(program,fs);
	glLinkProgram(program);
	GLint linked=0;
	glGetProgramiv(program,GL_LINK_STATUS,&linked);
	require(linked,"link");
	glDeleteShader(vs);
	glDeleteShader(fs);
	glUseProgram(program);
	GLuint vao=0,vbo=0;
	glGenVertexArrays(1,&vao);
	glBindVertexArray(vao);
	glGenBuffers(1,&vbo);
	glBindBuffer(GL_ARRAY_BUFFER,vbo);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,16,nullptr);
	glDisable(GL_DITHER);
	glDisable(GL_MULTISAMPLE);
	glViewport(0,0,32,32);
	glClearColor(83/255.f,123/255.f,173/255.f,25/255.f);
	static uint32_t initial[stride*rows];
	for (auto& pixel:initial) pixel=untouched;
	glPixelStorei(GL_PACK_ROW_LENGTH,stride);
	glPixelStorei(GL_PACK_SKIP_ROWS,1);
	glPixelStorei(GL_PACK_SKIP_PIXELS,left);
	reference_test::Lab lab;
	n150_buffer_lab query{};
	query.op=N150_LAB_QUERY;
	query.version=N150_LAB_VERSION+1;
	require(lab.request(query)==B_BAD_VALUE,"reject unsupported BufferLab ABI");
	query.version=N150_LAB_VERSION;
	require(lab.request(query)==B_OK && query.version==N150_LAB_VERSION
		&& query.capabilities==1,"BufferLab v1 CPU staging");
	unsigned completed=0;
	const auto finish=[&](Readback& slot) {
		if (!slot.fence) return;
		// Waiting from another context cannot flush the producer for us.
		glFlush();
		require(eglMakeCurrent(display,output,output,isolated),"isolated context");
		require(!glIsBuffer(slot.buffer) && !glIsProgram(program),"reject foreign objects");
		glUseProgram(program);
		require(glGetError()==GL_INVALID_VALUE,"reject unshared program");
		require(eglMakeCurrent(display,output,output,reader),"switch to reader");
		require(glIsSync(slot.fence) && glIsBuffer(slot.buffer),"shared fence and pack buffer");
		slot.finish();
		require(eglSwapBuffers(display,output),"pbuffer swap");
		++completed;
		require(eglMakeCurrent(display,surface,surface,ctx),"restore producer");
	};
	alignas(4096) static uint64_t storage[2][kRcsVmPages][512];
	Readback readers[2];
	for (unsigned i=0;i<2;++i) {
		auto& r=readers[i];
		for (unsigned p=0;p<kRcsVmPages;++p)
			r.pages[p]={storage[i][p],0x800000+(i*kRcsVmPages+p)*kGpuPage};
		r.handle=lab.allocate();
		glGenBuffers(1,&r.buffer);
		glBindBuffer(GL_PIXEL_PACK_BUFFER,r.buffer);
		glBufferData(GL_PIXEL_PACK_BUFFER,sizeof(initial),initial,GL_STREAM_READ);
	}
	for (unsigned n=0;n<64;++n) {
		auto& slot=readers[n%2];
		finish(slot);
		slot.variant=n%4;
		slot.sequence=n+1;
		slot.nonce=0x9d345600+n;
		require(stageRcsProof(slot.pages,3,slot.variant,nullptr,0,slot.sequence,slot.nonce),
			"stage image");
		require(lab.write(slot.handle,slot.variant)==B_OK,"write vertex BO");
		const auto previous=slot.ticket;
		const ReferenceImage image{slot.pages,3,slot.variant,slot.sequence,slot.nonce};
		require(slot.upload.submit(lab.transport(),slot.handle,reference_test::offset,
			image,Readback::draw,&slot,slot.ticket)==ReferenceResult::Queued,"upload");
		require(slot.upload.finish(previous)==ReferenceResult::Stale,"stale BO ticket");
		require(lab.write(slot.handle,slot.variant+1)==B_BUSY && lab.drop(slot.handle)==B_BUSY,
			"immutable pending BO");
	}
	for (auto& r:readers) {
		finish(r);
		require(lab.drop(r.handle)==B_OK,"release vertex BO");
		glDeleteBuffers(1,&r.buffer);
	}
	require(completed==64 && !views && !active,"all shared reads, CPU views and BOs released");
	glDeleteBuffers(1,&vbo);
	glDeleteVertexArrays(1,&vao);
	glUseProgram(0);
	glDeleteProgram(program);
	require(glGetError()==GL_NO_ERROR,"release GL");
	require(eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)
		&& eglDestroyContext(display,isolated) && eglDestroySurface(display,output)
		&& eglDestroyContext(display,reader) && eglDestroyContext(display,ctx)
		&& eglDestroySurface(display,surface)
		&& eglTerminate(display) && eglReleaseThread(),"release EGL");
	std::puts("PASS TL17 software EGL: 64 independent context refusals, 64 shared PBO texture "
		"blits to 96x64 pbuffer with flips and margin checks, no window or GPU");
	std::puts("PASS TL16 Mesa software device, 3 adapter mismatches rejected, BufferLab CPU v1, "
		"unknown ABI rejected, 64 shared-context fence waits");
	std::puts("PASS software GL 64 readbacks pitch 4800 with margins, four RCS vertex sets "
		"through BufferLab CPU leases, rejected 62 stale and 2 empty tickets, "
		"192 stale-image controls, native RCS pending");
}
