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

namespace {
using namespace n150_copy;

void require(bool ok,const char* operation)
{
	if (!ok) {
		std::fprintf(stderr,"failed %s EGL=%#x GL=%#x\n",operation,eglGetError(),glGetError());
		std::exit(EXIT_FAILURE);
	}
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
	const auto* renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
	require(renderer && std::strstr(renderer,"llvmpipe"),"requires software llvmpipe");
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
		slot.finish();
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
		r.finish();
		require(lab.drop(r.handle)==B_OK,"release vertex BO");
		glDeleteBuffers(1,&r.buffer);
	}
	require(!views && !active,"all CPU views and BOs released");
	glDeleteBuffers(1,&vbo);
	glDeleteVertexArrays(1,&vao);
	glUseProgram(0);
	glDeleteProgram(program);
	require(glGetError()==GL_NO_ERROR,"release GL");
	require(eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)
		&& eglDestroyContext(display,ctx) && eglDestroySurface(display,surface)
		&& eglTerminate(display) && eglReleaseThread(),"release EGL");
	std::puts("PASS software GL 64 readbacks pitch 4800 with margins, four RCS vertex sets "
		"through BufferLab CPU leases, rejected 62 stale and 2 empty tickets, "
		"192 stale-image controls, native RCS pending");
}
