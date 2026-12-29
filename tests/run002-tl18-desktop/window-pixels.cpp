// SPDX-License-Identifier: MIT
// Two real shared EGL contexts. Compare the specialized window program,
// general desktop program and independent scalar reference over every pixel.
#define N150_VIDEO_API 1
#include "IrisClientApi.h"
#include "PlaneUpload.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <thread>
#include <time.h>

namespace n150_gl {
using Bytes=std::vector<uint8_t>;
using Matrix=n150_media::SdrMatrix;
constexpr unsigned W=1920,H=1088;
constexpr uint64_t epoch=73;
constexpr size_t pixels=windowWidth*windowHeight;
static int64_t now(clockid_t clock=CLOCK_MONOTONIC)
{
	timespec t{};
	assert(clock_gettime(clock,&t)==0);
	return int64_t(t.tv_sec)*1000000000+t.tv_nsec;
}

struct Time { int64_t ns,cpu; };
static decltype(glGetProgramiv) status;
static int links;
static void rejectOptional(GLuint program,GLenum key,GLint* value)
{
	status(program,key,value);
	if (key==GL_LINK_STATUS && ++links==2) *value=0;
}

struct Context {
	EGLDisplay display{};
	EGLContext writer{},reader{};
	EGLSurface output{},scratch{};
	Exchange desk;
	PlaneUpload upload;
	DesktopVideo generic,window,failed;
	GLint fast=0;
	Context()
	{
		assert(loadEgl());
		display=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
		assert(display && eglInitialize(display,nullptr,nullptr) && eglBindAPI(EGL_OPENGL_API));
		const EGLint spec[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
			EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
		EGLConfig cfg{};
		EGLint count=0;
		assert(eglChooseConfig(display,spec,&cfg,1,&count) && count==1);
		const EGLint profile[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
			EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
		const EGLint size[]={EGL_WIDTH,windowWidth,EGL_HEIGHT,windowHeight,EGL_NONE};
		const EGLint tiny[]={EGL_WIDTH,4,EGL_HEIGHT,4,EGL_NONE};
		writer=eglCreateContext(display,cfg,EGL_NO_CONTEXT,profile);
		assert(writer);
		reader=eglCreateContext(display,cfg,writer,profile);
		output=eglCreatePbufferSurface(display,cfg,size);
		scratch=eglCreatePbufferSurface(display,cfg,tiny);
		assert(reader && output && scratch);
		read();
		assert(loadGl() && !window.init(epoch));
		assert(generic.init(epoch,Adapter::Software));
		assert(window.init(epoch,Adapter::Software,true));
		glGetIntegerv(GL_CURRENT_PROGRAM,&fast);
		assert(fast && glGetUniformLocation(fast,"sampling")>=0);
		status=glGetProgramiv;
		glGetProgramiv=rejectOptional;
		assert(failed.init(epoch,Adapter::Software,true) && links==2);
		glGetProgramiv=status;
		write();
		assert(desk.create(reader,W,1200));
	}
	void read() { assert(eglMakeCurrent(display,output,output,reader)); }
	void write() { assert(eglMakeCurrent(display,scratch,scratch,writer)); }
	Time draw(DesktopVideo& gl,const VideoView& v,bool optimized,Bytes& result,bool bad=false)
	{
		assert(desk.begin());
		glDisable(GL_DITHER);
		glClearColor(25/255.f,51/255.f,117/255.f,1);
		glClear(GL_COLOR_BUFFER_BIT);
		Ticket t{};
		assert(desk.publish(t));
		read();
		if (bad) {
			auto refuse=[&](VideoView test) {
				assert(!gl.draw(desk,t,epoch,0,&test,true) && desk.state()==State::Ready);
			};
			auto test=v;
			test.generation++; refuse(test);
			test=v; test.planes.y=t.texture; refuse(test);
			test=v; test.opacity=256; refuse(test);
			test=v; ++test.visible[0].w; refuse(test);
			test=v; test.picture.y=17; refuse(test);
			test=v; test.planes.ten=!test.planes.ten; refuse(test);
			test=v; test.planes.uv=test.planes.y; refuse(test);
			test=v; test.count=17; refuse(test);
			assert(!gl.draw(desk,t,epoch,90,&v,true) && desk.state()==State::Ready);
			assert(!gl.draw(desk,{t.texture,t.serial+1},epoch,0,&v,true)
				&& desk.state()==State::Ready);
		}
		const auto start=now(),cpu=now(CLOCK_PROCESS_CPUTIME_ID);
		assert(gl.draw(desk,t,epoch,0,&v,true));
		glReadPixels(0,0,windowWidth,windowHeight,GL_BGRA,GL_UNSIGNED_BYTE,result.data());
		const Time cost{now()-start,now(CLOCK_PROCESS_CPUTIME_ID)-cpu};
		GLint id=0;
		glGetIntegerv(GL_CURRENT_PROGRAM,&id);
		assert(id && (id==fast)==optimized && glGetError()==GL_NO_ERROR);
		write();
		const auto until=now()+5000000000;
		while (!desk.reclaim(t)) {
			assert(desk.state()==State::Draining && now()<until);
			std::this_thread::yield();
		}
		return cost;
	}
	~Context()
	{
		write();
		assert(upload.close() && desk.destroy());
		read();
		assert(failed.close() && window.close() && generic.close());
		assert(eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));
		assert(eglDestroyContext(display,reader) && eglDestroyContext(display,writer));
		assert(eglDestroySurface(display,output) && eglDestroySurface(display,scratch));
		assert(eglTerminate(display) && eglReleaseThread());
	}
};

// Use division and byte assembly here, unrelated to the GLSL implementation.
static Bytes reference(const Bytes& data,const VideoView& v)
{
	const auto& f=v.planes;
	const int k=f.ten ? 4:1;
	const bool hd=f.matrix==Matrix::Limited709;
	int cy=76309,rv=hd?117489:104597,gu=hd?13975:25675,gv=hd?34925:53279,bu=hd?138438:132201;
	if (f.fullRange && f.ten) {
		cy=65344; rv=hd?102903:91612; gu=hd?12240:22487; gv=hd?30589:46664; bu=hd?121252:115789;
	} else if (f.fullRange) {
		cy=65536; rv=hd?103206:91881; gu=hd?12276:22553; gv=hd?30679:46802; bu=hd?121609:116130;
	}
	auto sample=[&](size_t i) { return f.ten ? (data[2*i]+256*data[2*i+1])/64:int(data[i]); };
	auto channel=[&](int x) { return uint8_t(std::clamp((x+32768*k)/(65536*k),0,255)); };
	const Box& b=v.target;
	Bytes out(pixels*4);
	for (int y=0;y<windowHeight;++y) for (int x=0;x<windowWidth;++x) {
		auto* p=out.data()+4*(y*windowWidth+x);
		p[3]=255;
		const int dx=2*x+1-b.x,dy=2*y+1-b.y;
		if (dx<0 || dy<0 || dx>=b.w || dy>=b.h) {
			p[0]=117; p[1]=51; p[2]=25;
			continue;
		}
		const auto sx=v.picture.x+dx,sy=v.picture.y+dy;
		const int l=cy*(sample(sy*W+sx)-(f.fullRange?0:16*k));
		const auto pos=H*W+sy/2*W+sx/2*2;
		const int u=sample(pos)-128*k,r=sample(pos+1)-128*k;
		p[0]=channel(l+bu*u);
		p[1]=channel(l-gu*u-gv*r);
		p[2]=channel(l+rv*r);
	}
	return out;
}

static void timing(Context& c,const VideoView& v,const Bytes& expected)
{
	Bytes a(pixels*4),b(a);
	for (unsigned n=0;n<124;++n) {
		Time old{},next{};
		auto base=[&] { old=c.draw(c.generic,v,false,a); };
		auto fast=[&] { next=c.draw(c.window,v,true,b); };
		if (n%2) { fast(); base(); } else { base(); fast(); }
		assert(a==expected && b==expected);
		if (n>=4)
			printf("%d %u %lld %lld %lld %lld\n",v.planes.ten?10:8,n-4,
				(long long)old.ns,(long long)next.ns,(long long)old.cpu,(long long)next.cpu);
	}
}

// A planar 8-bit source has identical geometry but must retain the
// third sampler. Split the exact same interleaved chroma for comparison.
static void planar(Context& c,VideoView v,const Bytes& data,const Bytes& expected)
{
	GLuint names[2]{};
	glGenTextures(2,names);
	Bytes component(W*H/4);
	for (unsigned plane=0;plane<2;++plane) {
		for (unsigned i=0;i<component.size();++i) component[i]=data[W*H+2*i+plane];
		glBindTexture(GL_TEXTURE_2D,names[plane]);
		glTexImage2D(GL_TEXTURE_2D,0,GL_R8UI,W/2,H/2,0,GL_RED_INTEGER,GL_UNSIGNED_BYTE,
			component.data());
	}
	v.planes.uv=names[0];
	v.planes.v=names[1];
	Bytes result(pixels*4);
	c.draw(c.window,v,false,result);
	assert(result==expected);
	glDeleteTextures(2,names);
}

static void run(bool timed)
{
	Context c;
	Bytes normal(pixels*4),special(normal);
	uint32_t seed=150137;
	unsigned exact=0,general=0;
	for (bool ten:{false,true}) {
		const unsigned pitch=ten ? 2*W:W;
		Bytes data(size_t(pitch)*H*3/2);
		for (auto& b:data) b=uint8_t((seed=seed*1664525u+1013904223u)>>24);
		const n150_media::LinearSurface layout{data.size(),0,H*pitch,W,H,pitch,pitch,ten};
		VideoView v{};
		v.generation=epoch;
		v.count=1;
		assert(c.upload.stage(data.data(),data.size(),layout,Matrix::Limited709,v.planes));
		for (auto matrix:{Matrix::Limited709,Matrix::Limited601}) for (bool full:{false,true}) {
			v.planes.matrix=matrix;
			v.planes.fullRange=full;
			for (Box crop: {Box{0,0,1920,1080},Box{3,5,1915,1079},Box{1,3,1917,1077},Box{}}) {
				v.picture=crop;
				v.target=crop.w ? Box{(1920-crop.w)/2,(1200-crop.h)/2,crop.w,crop.h}:Box{0,56,W,H};
				v.visible[0]=v.target;
				const auto expected=reference(data,v);
				c.draw(c.generic,v,false,normal);
				c.draw(c.window,v,true,special,!exact);
				assert(normal==expected && special==expected);
				++exact;
				if (crop.w!=1920) continue;
				c.draw(c.failed,v,false,special);
				assert(special==expected);
				if (!ten) planar(c,v,data,expected);
				if (timed && !full && matrix==Matrix::Limited709) timing(c,v,expected);
				for (int i=0;i<5;++i) {
					auto mixed=v;
					if (!i) mixed.opacity=127;
					if (i==1) mixed.visible[0].w=1409;
					if (i==2) {
						mixed.count=2;
						mixed.visible[0].w=789;
						mixed.visible[1]={955,60,965,1080};
					}
					if (i==3) mixed.picture.w-=2;
					if (i==4) mixed.count=0;
					c.draw(c.generic,mixed,false,normal);
					c.draw(c.window,mixed,false,special);
					assert(normal==special);
					++general;
				}
			}
		}
	}
	fprintf(stderr,"PASS Mesa window NV12/P010, BT.601/709, both ranges, %u full scalar frames, "
		"%u generic, 4 planar, 10 refusals, link fallback, IRIS=NOT_RUN\n",exact,general);
}
}
int main(int argc,char** argv)
{
	assert(argc==1 || (argc==2 && !strcmp(argv[1],"timing")));
	n150_gl::run(argc==2);
}
