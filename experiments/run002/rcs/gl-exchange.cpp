// SPDX-License-Identifier: MIT
// Mesa GL 3.3 proof for the bounded triangle. OS services are simulated.
// The only CPU image download is a test oracle after the reader fence.
#include "RcsGlExchange.h"
#include "reference-fixture.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <algorithm>
#include <ctime>
#include <thread>

namespace {
void require(bool ok,const char* why)
{
	if (!ok) {
		std::fprintf(stderr,"failed %s EGL=%#x GL=%#x\n",why,eglGetError(),glGetError());
		std::exit(1);
	}
}
}
#include "../research/tl17-window/WindowTest.h"

namespace {
using namespace n150_copy;
using namespace n150_gl;

GLuint program(const char* vertex,const char* fragment)
{
	const auto p=glCreateProgram();
	const auto compile=[&](GLenum stage,const char* source) {
		const auto shader=glCreateShader(stage);
		glShaderSource(shader,1,&source,nullptr);
		glCompileShader(shader);
		GLint ok=0;
		glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
		require(ok,"compile");
		glAttachShader(p,shader);
		glDeleteShader(shader);
	};
	compile(GL_VERTEX_SHADER,vertex);
	compile(GL_FRAGMENT_SHADER,fragment);
	glLinkProgram(p);
	GLint ok=0;
	glGetProgramiv(p,GL_LINK_STATUS,&ok);
	require(ok,"link");
	glUseProgram(p);
	glDisable(GL_DITHER);
	glDisable(GL_MULTISAMPLE);
	return p;
}

struct Frame {
	Exchange slot;
	Ticket ticket{};
	uint64_t bo=0;
	DmaPage pages[kRcsVmPages]{};
	ReferenceTicket lease{};
	RcsReferenceUpload upload;
	GLsync consumed=nullptr;
	unsigned sequence=0;
	bool clockwise() const { return (sequence&4)==0; }
	unsigned variant() const { return (sequence-1)%4; }
	static ReferenceFence draw(void* raw,const void* bytes,size_t size)
	{
		auto& f=*static_cast<Frame*>(raw);
		require(f.slot.begin(),"reserve texture");
		glViewport(0,0,32,32);
		glBufferData(GL_ARRAY_BUFFER,size,bytes,GL_STREAM_DRAW);
		glClearColor(83/255.f,123/255.f,173/255.f,25/255.f);
		glClear(GL_COLOR_BUFFER_BIT);
		glDrawArrays(GL_TRIANGLES,0,3);
		// A frame-specific marker catches stale textures even if geometry repeats.
		glEnable(GL_SCISSOR_TEST);
		glScissor(0,0,1,1);
		glClearColor(f.sequence/255.f,0,0,1);
		glClear(GL_COLOR_BUFFER_BIT);
		glDisable(GL_SCISSOR_TEST);
		f.consumed=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
		require(f.consumed && f.slot.publish(f.ticket),"producer fence");
		return {f.consumed,[](void* token) {
			const auto r=glClientWaitSync(static_cast<GLsync>(token),0,0);
			if (r==GL_TIMEOUT_EXPIRED) return ReferenceWait::Pending;
			return r==GL_ALREADY_SIGNALED || r==GL_CONDITION_SATISFIED
				? ReferenceWait::Signaled : ReferenceWait::Failed;
		}};
	}

	void submit(reference_test::Lab& lab,unsigned seq)
	{
		sequence=seq;
		const auto v=variant(),nonce=0x9e112200u+seq;
		require(stageRcsProof(pages,3,v,nullptr,0,seq,nonce),"inactive proof");
		require(lab.write(bo,v)==B_OK,"vertex upload");
		const ReferenceImage fixed{pages,3,v,seq,nonce};
		require(upload.submit(lab.transport(),bo,reference_test::offset,
			fixed,draw,this,lease)==ReferenceResult::Queued,"sealed BO");
		require(!slot.begin() && !slot.read(ticket) && !slot.destroy()
			&& lab.write(bo,v)==B_BUSY,"pending ownership");
	}

	void present(GLuint pipeline)
	{
		require(!slot.read({ticket.texture,ticket.serial-1}) && !slot.read({0,ticket.serial}),
			"reject stale handoff");
		require(slot.read(ticket) && !slot.read(ticket),"bind texture once");
		glClearColor(0,0,0,1);
		glClear(GL_COLOR_BUFFER_BIT);
		glUniform1i(glGetUniformLocation(pipeline,"clockwise"),clockwise());
		glViewport(11,18,32,32);
		glDrawArrays(GL_TRIANGLES,0,3);
		require(!slot.finish({ticket.texture,ticket.serial+1}) && slot.finish(ticket)
			&& !slot.reclaim(ticket),"reader fence");
	}

	void check()
	{
		// Read only the finished 96x64 scene. No source pixels are
		// downloaded in draw(), read(), or the presentation shader.
		uint32_t canvas[64][96];
		glReadPixels(0,0,96,64,GL_BGRA,GL_UNSIGNED_BYTE,canvas);
		require(glGetError()==GL_NO_ERROR,"diagnostic read");
		unsigned ties=0,markers=0;
		for (int y=0;y<64;++y) for (int x=0;x<96;++x) {
			const uint32_t value=canvas[y][x]&0xffffff;
			uint32_t expected=0;
			if (x>=11 && x<43 && y>=18 && y<50) {
				const int sx=clockwise() ? 49-y : y-18;
				const int sy=clockwise() ? x-11 : 42-x;
				// Signed edge functions at the centers of the pixels.
				constexpr int xy[4][2]={{8,8},{56,8},{56,56},{8,56}};
				bool inside=true,tie=false;
				for (int j=0;j<3;++j) {
					const auto& a=xy[(variant()+j)%4];
					const auto& b=xy[(variant()+(j+1)%3)%4];
					const int d=(b[0]-a[0])*(2*sy+1-a[1])-(b[1]-a[1])*(2*sx+1-a[0]);
					inside &= d>=0;
					tie |= d==0;
				}
				expected=(inside ? kRcsColor:kRcsPoison)&0xffffff;
				if (inside && tie) {
					++ties;
					if (value==(kRcsPoison&0xffffff)) expected=value;
				}
				if (!sx && !sy) { ++markers; expected=sequence<<16; }
			}
			require(value==expected,"rotated pixel, serial or guard");
			expectedWindow[y][x]=expected;
		}
		require(ties==24 && markers==1,"triangle and marker coverage");
	}

	unsigned recycle(bool yieldOnly)
	{
		require(!slot.reclaim({ticket.texture,ticket.serial-1})
			&& !slot.begin() && !slot.destroy(),"read dependency");
		const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(2);
		unsigned pending=0;
		while (!slot.reclaim(ticket)) {
			++pending;
			require(slot.state()==State::Draining && std::chrono::steady_clock::now()<until,
				"consumer timeout");
			// This fixture has no compositor event loop. Keep the driver
			// poll nonblocking and back off in the diagnostic caller.
			if (yieldOnly) std::this_thread::yield();
			else std::this_thread::sleep_for(std::chrono::microseconds(100));
		}
		require(upload.finish(lease)==ReferenceResult::Complete,"vertex retire");
		glDeleteSync(consumed);
		consumed=nullptr;
		require(validateRcsProofImage(pages,3,variant(),sequence,0x9e112200u+sequence),
			"GL cannot write or retire the inactive native image");
		return pending;
	}
};
}

int main(int argc,char** argv)
{
	const bool useWindow=argc==2 && !strcmp(argv[1],"--window");
	const bool iris=argc==2 && !strcmp(argv[1],"--require-iris");
	const bool yieldOnly=argc==2 && !strcmp(argv[1],"--pipeline-yield");
	const bool pipeline=yieldOnly || (argc==2 && !strcmp(argv[1],"--pipeline"));
	require(argc==1 || useWindow || iris || pipeline,"usage with --window, --pipeline or --require-iris");
	if (useWindow) openWindow();
	const auto display=useWindow ? eglGetDisplay(x11)
		: eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
	EGLint major=0,minor=0;
	require(display!=EGL_NO_DISPLAY && eglInitialize(display,&major,&minor)
		&& eglBindAPI(EGL_OPENGL_API),"EGL display");
	const EGLint spec[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT|(useWindow ? EGL_WINDOW_BIT:0),
		EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,
		EGL_ALPHA_SIZE,8,EGL_NONE};
	EGLConfig config{},configs[256]{};
	EGLint n=0;
	require(eglChooseConfig(display,spec,configs,256,&n) && n>0,"config");
	for (EGLint i=0;i<n && !config;++i) {
		EGLint id=0;
		if (!useWindow || (eglGetConfigAttrib(display,configs[i],EGL_NATIVE_VISUAL_ID,&id)
			&& static_cast<unsigned long>(id)==visual)) config=configs[i];
	}
	require(config,"matching visual");
	const EGLint profile[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
		EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
	const EGLint size[]={EGL_WIDTH,96,EGL_HEIGHT,64,EGL_NONE};
	const auto writer=eglCreateContext(display,config,EGL_NO_CONTEXT,profile);
	const auto source=eglCreatePbufferSurface(display,config,size);
	require(writer && source && eglMakeCurrent(display,source,source,writer),"producer");
	const char *driver,*renderer;
	const auto adapter=currentAdapter(driver,renderer);
	printf("EGL %d.%d Mesa driver=%s renderer=%s\n",major,minor,driver?driver:"?",renderer?renderer:"?");
	if (iris && adapter!=Adapter::Iris) {
		require(eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)
			&& eglDestroySurface(display,source) && eglDestroyContext(display,writer)
			&& eglTerminate(display) && eglReleaseThread(),"release refused adapter");
		puts("UNSUPPORTED Iris, no native execution evidence");
		return 77;
	}
	require(adapter==(iris ? Adapter::Iris:Adapter::Software),"requested Mesa backend");
	const auto reader=eglCreateContext(display,config,writer,profile);
	const auto output=useWindow ? eglCreateWindowSurface(display,config,window,nullptr)
		: eglCreatePbufferSurface(display,config,size);
	require(reader && output,"presentation context");
	const auto draw=program(
		"#version 330 core\nlayout(location=0) in vec4 pos;void main(){gl_Position=pos;}",
		"#version 330 core\nout vec4 color;void main(){color=vec4(1,.25,0,1);}");
	GLuint input=0,vbo=0,quad=0;
	glGenVertexArrays(1,&input);
	glBindVertexArray(input);
	glGenBuffers(1,&vbo);
	glBindBuffer(GL_ARRAY_BUFFER,vbo);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,16,nullptr);
	reference_test::Lab lab;
	alignas(4096) static uint64_t storage[3][kRcsVmPages][512];
	Frame frames[3];
	for (unsigned i=0;i<3;++i) {
		auto& f=frames[i];
		f.bo=lab.allocate();
		for (unsigned j=0;j<kRcsVmPages;++j)
			f.pages[j]={storage[i][j],0x800000+(i*kRcsVmPages+j)*kGpuPage};
		require(!f.slot.create(writer,32,32) && f.slot.create(reader,32,32),"shared target");
	}
	require(eglMakeCurrent(display,output,output,reader),"reader");
	const auto present=program(R"(#version 330 core
		void main(){gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0.,1.);})",
		R"(#version 330 core
		uniform sampler2D frame;
		uniform bool clockwise;
		out vec4 color;
		void main(){
			ivec2 d=ivec2(gl_FragCoord.xy)-ivec2(11,18);
			ivec2 p=clockwise?ivec2(31-d.y,d.x):ivec2(d.y,31-d.x);
			color=texelFetch(frame,p,0);
		})");
	glGenVertexArrays(1,&quad);
	glBindVertexArray(quad);
	unsigned seq=0,diagnostic=0,pending=0;
	using Clock=std::chrono::steady_clock;
	const auto elapsed=[](Clock::time_point start) {
		return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
	};
	constexpr unsigned batches=64;
	long long latency[batches]{};
	const auto cpu=std::clock();
	const auto wall=Clock::now();
	for (unsigned i=0;i<(pipeline ? batches : 32);++i) {
		const auto began=Clock::now();
		require(eglMakeCurrent(display,source,source,writer),"enter producer");
		for (auto& f:frames) f.submit(lab,++seq);
		require(eglMakeCurrent(display,output,output,reader),"enter consumer");
		for (auto& f:frames) {
			f.present(present);
			if (!pipeline) { f.check(); ++diagnostic; }
			require(eglSwapBuffers(display,output),"swap");
			if (useWindow) checkWindow();
		}
		require(eglMakeCurrent(display,source,source,writer),"reclaim textures");
		for (auto& f:frames) pending+=f.recycle(yieldOnly);
		latency[i]=elapsed(began);
	}
	if (pipeline) {
		const auto wallUs=elapsed(wall);
		const auto processUs=1000000.0*(std::clock()-cpu)/CLOCKS_PER_SEC;
		for (unsigned i=0;i<batches;++i)
			printf("GL batch=%u frames=3 wall_us=%lld\n",i+1,latency[i]);
		std::sort(latency,latency+batches);
		const auto p=[&](unsigned q) { return latency[(q*batches+99)/100-1]; };
		printf("GL pipeline policy=%s batches=%u wall_us=%lld process_cpu_us=%.0f pending_polls=%u "
			"batch_us_p50=%lld p95=%lld p99=%lld physical_present=NOT_RUN\n",
			yieldOnly?"yield":"sleep100us",batches,static_cast<long long>(wallUs),processUs,pending,p(50),p(95),p(99));
	}
	for (auto& f:frames) require(f.slot.destroy() && lab.drop(f.bo)==B_OK,"release BO and texture");
	require(!active && !views,"return all BufferLab resources");
	glDeleteVertexArrays(1,&input);
	glDeleteBuffers(1,&vbo);
	glUseProgram(0);
	glDeleteProgram(draw);
	require(glGetError()==GL_NO_ERROR && eglMakeCurrent(display,output,output,reader),"close producer");
	glDeleteVertexArrays(1,&quad);
	glUseProgram(0);
	glDeleteProgram(present);
	require(glGetError()==GL_NO_ERROR
		&& eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT)
		&& eglDestroySurface(display,output) && eglDestroyContext(display,reader)
		&& eglDestroySurface(display,source) && eglDestroyContext(display,writer)
		&& eglTerminate(display) && eglReleaseThread(),"release EGL");
	if (useWindow) { XDestroyWindow(x11,window); XCloseDisplay(x11); }
	printf("GL EXCHANGE PASS frames=%u slots=3 swaps=%u quarter_turns=90/270 rgb=%u "
		"X11=%d source_readbacks=0 diagnostic_bytes=%u native_rcs=NOT_RUN\n",
		seq,seq,diagnostic*96*64,useWindow,diagnostic*96*64*4);
}
