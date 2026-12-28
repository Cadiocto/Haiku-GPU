// SPDX-License-Identifier: MIT
#include "MesaImageQueue.h"
#include "MesaVertexBuffer.h"
#include "../../experiments/run002/research/tl17-window/present/PlaneUpload.h"
#include "host-services.inc"
#include <chrono>
#include <cstdarg>
#include <thread>

// Only the host test redirects the three OS calls to the compiled Lab driver.
// No DRM file, native GPU mapping, RCS completion or device opens are faked.
static void* sessions[4];
static device_hooks* hooks() { return find_device("misc/n150_buffer_lab"); }
extern "C" int __wrap_open(const char* path,int flags,...)
{
	assert(!strcmp(path,RENKU_N150_BUFFER_LAB) && (flags&O_CLOEXEC));
	for (int i=0;i<4;++i) {
		if (sessions[i]) continue;
		return hooks()->open("misc/n150_buffer_lab",flags,&sessions[i])==B_OK ? 300+i : -1;
	}
	return -1;
}
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd>=300 && fd<304 && sessions[fd-300]);
	va_list ap;
	va_start(ap,op);
	auto* p=va_arg(ap,void*);
	const auto n=va_arg(ap,size_t);
	va_end(ap);
	return hooks()->control(sessions[fd-300],op,p,n);
}
extern "C" int __wrap_close(int fd)
{
	assert(fd>=300 && fd<304 && sessions[fd-300]);
	auto& cookie=sessions[fd-300];
	assert(hooks()->close(cookie)==B_OK && hooks()->free(cookie)==B_OK);
	cookie=nullptr;
	return 0;
}

using namespace n150_copy;
using namespace n150_gl;
using namespace n150_render;
using Target=MesaImageQueue::Target;
using QueueResult=MesaImageQueue::Result;
using Frame=MesaImageQueue::Frame;

namespace {
constexpr int W=1920,H=1200;
constexpr unsigned capacity=MesaImageQueue::capacity;
alignas(4096) uint64_t storage[capacity][kRcsVmPages][512];
uint32_t image[H][W],reference[H][W],panel[W][H];
Surface logical{reinterpret_cast<uint8_t*>(image),sizeof(image),W,H,4*W};
Surface front{reinterpret_cast<uint8_t*>(panel),sizeof(panel),H,W,4*H};

template<class F> void until(F ready)
{
	using namespace std::chrono;
	const auto deadline=steady_clock::now()+seconds(5);
	while (!ready()) {
		assert(steady_clock::now()<deadline);
		std::this_thread::yield();
	}
}
template<class F> QueueResult waitFor(F poll)
{
	QueueResult r=QueueResult::Pending;
	until([&]{ r=poll(); return r!=QueueResult::Pending; });
	return r;
}

struct Display {
	EGLDisplay d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
	EGLContext writer,reader,compositor;
	EGLSurface small,output;
	Display()
	{
		EGLint major=0,minor=0;
		assert(eglInitialize(d,&major,&minor) && major==1 && minor>=5 && eglBindAPI(EGL_OPENGL_API));
		const EGLint attrs[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
			EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
		EGLConfig config{};
		EGLint n=0;
		assert(eglChooseConfig(d,attrs,&config,1,&n) && n==1);
		const EGLint profile[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
			EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
		writer=eglCreateContext(d,config,EGL_NO_CONTEXT,profile);
		reader=eglCreateContext(d,config,EGL_NO_CONTEXT,profile);
		compositor=eglCreateContext(d,config,reader,profile);
		const EGLint s[]={EGL_WIDTH,128,EGL_HEIGHT,80,EGL_NONE};
		const EGLint o[]={EGL_WIDTH,H,EGL_HEIGHT,W,EGL_NONE};
		small=eglCreatePbufferSurface(d,config,s);
		output=eglCreatePbufferSurface(d,config,o);
		assert(writer && reader && compositor && small && output);
		use(writer);
		const char *driver,*renderer;
		assert(currentAdapter(driver,renderer)==Adapter::Software);
		printf("EGL=%d.%d driver=%s renderer=%s\n",major,minor,driver,renderer);
	}
	void use(EGLContext ctx)
	{
		const auto s=ctx==compositor ? output : small;
		assert(eglMakeCurrent(d,s,s,ctx) && glGetError()==GL_NO_ERROR);
	}
	~Display()
	{
		assert(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));
		for (auto ctx:{writer,reader,compositor}) assert(eglDestroyContext(d,ctx));
		assert(eglDestroySurface(d,small) && eglDestroySurface(d,output));
		assert(eglTerminate(d) && eglReleaseThread());
	}
};

struct Program {
	GLuint p=glCreateProgram(),vao=0,vbo=0;
	GLint serial;
	void add(GLenum type,const char* text) {
		const auto s=glCreateShader(type);
		glShaderSource(s,1,&text,nullptr);
		glCompileShader(s);
		GLint ok=0;
		glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
		assert(ok);
		glAttachShader(p,s);
		glDeleteShader(s);
	}
	Program()
	{
		add(GL_VERTEX_SHADER,R"(#version 330 core
layout(location=0) in vec4 pos;
void main(){ gl_Position=pos; })");
		add(GL_FRAGMENT_SHADER,R"(#version 330 core
uniform uint seq;
out vec4 color;
void main(){
	uvec2 at=uvec2(gl_FragCoord.xy);
	color=vec4((at.x+seq)&255u,(7u*at.y+seq)&255u,seq,255u)/255.;
})");
		glLinkProgram(p);
		GLint ok=0;
		glGetProgramiv(p,GL_LINK_STATUS,&ok);
		assert(ok);
		glUseProgram(p);
		serial=glGetUniformLocation(p,"seq");
		assert(serial>=0);
		glDisable(GL_DITHER);
		glDisable(GL_MULTISAMPLE);
		glGenVertexArrays(1,&vao);
		glBindVertexArray(vao);
		glGenBuffers(1,&vbo);
		glBindBuffer(GL_ARRAY_BUFFER,vbo);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,16,nullptr);
		assert(glGetError()==GL_NO_ERROR);
	}
	~Program() {
		glDeleteVertexArrays(1,&vao);
		glDeleteBuffers(1,&vbo);
		glUseProgram(0);
		glDeleteProgram(p);
		assert(glGetError()==GL_NO_ERROR);
	}
};

struct Input {
	MesaVertexBuffer bo;
	DmaPage pages[kRcsVmPages]{};
	RcsReferenceUpload upload;
	ReferenceTicket lease{};
	MesaImageQueue* images=nullptr;
	Frame frame{};
	Rect damage{};
	GLsync fence=nullptr;
	unsigned seq=0;
	unsigned variant() const { return (seq-1)%4; }
	uint32_t nonce() const { return 0x10203040u+seq; }
	void open(unsigned i)
	{
		assert(bo.open() && !bo.open());
		for (unsigned j=0;j<kRcsVmPages;++j)
			pages[j]={storage[i][j],0x800000+(i*kRcsVmPages+j)*kGpuPage};
	}
	static ReferenceFence draw(void* data,const void* bytes,size_t length)
	{
		auto& f=*static_cast<Input*>(data);
		assert(length==48);
		glBufferData(GL_ARRAY_BUFFER,length,bytes,GL_STREAM_DRAW);
		glClearColor(11/255.f,19/255.f,f.seq/255.f,1.f);
		glClear(GL_COLOR_BUFFER_BIT);
		glDrawArrays(GL_TRIANGLES,0,3);
		f.fence=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
		assert(f.fence && f.images->publish(f.frame,f.damage));
		return {f.fence,[](void* token) {
			const auto r=glClientWaitSync(static_cast<GLsync>(token),0,0);
			if (r==GL_TIMEOUT_EXPIRED) return ReferenceWait::Pending;
			return r==GL_ALREADY_SIGNALED || r==GL_CONDITION_SATISFIED
				? ReferenceWait::Signaled : ReferenceWait::Failed;
		}};
	}
	void produce(MesaImageQueue& q,Program& p,unsigned serial,uint64_t epoch,Rect rect,bool requireFull)
	{
		seq=serial;
		images=&q;
		damage=rect;
		glUniform1ui(p.serial,seq);
		constexpr float xy[][2]={{-.75f,-.75f},{.75f,-.75f},{.75f,.75f},{-.75f,.75f}};
		float vertices[3][4]{};
		for (unsigned i=0;i<3;++i) {
			const auto& a=xy[(variant()+i)%4];
			vertices[i][0]=a[0]; vertices[i][1]=a[1];
			vertices[i][2]=.5f; vertices[i][3]=1.f;
		}
		assert(stageRcsProof(pages,3,variant(),nullptr,0,seq,nonce()));
		assert(bo.write(vertices) && q.begin(epoch,frame));
		auto other=frame;
		++other.serial;
		assert(!q.publish(other,rect) && !q.publish(frame,{0,0,W+1,H}));
		if (requireFull) assert(!q.publish(frame,{0,0,1,1}));
		assert(upload.submit(bo.transport(),bo.handle(),MesaVertexBuffer::offset,
			{pages,3,variant(),seq,nonce()},draw,this,lease)==ReferenceResult::Queued);
		assert(!bo.write(vertices) && !bo.close() && !q.publish(frame,rect));
	}
	void release()
	{
		assert(upload.finish({lease.handle,lease.serial-1})==ReferenceResult::Stale);
		if (seq==4) {
			revokeFault=true;
			assert(upload.finish(lease)==ReferenceResult::RetryRelease && !bo.close());
			revokeFault=false;
		}
		assert(upload.finish(lease)==ReferenceResult::Complete);
		glDeleteSync(fence);
		assert(validateRcsProofImage(pages,3,variant(),seq,nonce()));
	}
	// Exact CPU oracle using integer half spaces evaluated at pixel centers.
	uint32_t expected(int x,int y,int width=W,int height=H) const
	{
		const int xy[][2]={{width/4,height/4},{7*width/4,height/4},
			{7*width/4,7*height/4},{width/4,7*height/4}};
		for (unsigned i=0;i<3;++i) {
			const auto& a=xy[(variant()+i)%4];
			const auto& b=xy[(variant()+(i+1)%3)%4];
			if ((b[0]-a[0])*(2*y+1-a[1])<=(b[1]-a[1])*(2*x+1-a[0]))
				return 0xff0b1300u|seq;
		}
		return 0xff000000u|(((x+seq)&255)<<16)|(((7*y+seq)&255)<<8)|seq;
	}
};

void checkSmall(const Input& f)
{
	uint32_t rgb[80][128];
	glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
	glReadPixels(0,0,128,80,GL_BGRA,GL_UNSIGNED_BYTE,rgb);
	assert(glGetError()==GL_NO_ERROR);
	for (int y=0;y<80;++y) for (int x=0;x<128;++x)
		assert(rgb[y][x]==f.expected(x,y,128,80));
}

void presentCpu(DesktopQueue& desktop,MesaImageQueue& q,const Input& f,const Input* next,
	unsigned angle,bool first)
{
	const uint64_t epoch=f.frame.generation;
	DesktopQueue::Ticket key{};
	assert(q.retireSurface(f.frame)==QueueResult::Stale);
	if (!first) {
		auto remapped=logical;
		remapped.pixels=reinterpret_cast<uint8_t*>(reference);
		DesktopQueue wrong;
		assert(q.deliver(f.frame,desktop,remapped,key)==QueueResult::Stale);
		assert(q.deliver(f.frame,wrong,logical,key)==QueueResult::Stale);
	}
	assert(waitFor([&]{return q.deliver(f.frame,desktop,logical,key);})==QueueResult::Submitted);
	assert(q.deliver(f.frame,desktop,logical,key)==QueueResult::Stale);
	if (next) {
		DesktopQueue::Ticket other{};
		assert(waitFor([&]{return q.deliver(next->frame,desktop,logical,other);})==QueueResult::Busy);
		assert(!other.owner);
	}
	const int64_t now=f.seq*1000;
	assert(desktop.present(front,epoch+1,angle,now,100)==Present::Invalid);
	if (!first) assert(desktop.present(front,epoch,angle,now-999,100)==Present::Deferred);
	assert(desktop.present(front,epoch,angle,now,100)==Present::Published);
	DesktopQueue::Receipt r{};
	const auto& b=f.damage;
	assert(desktop.reclaim(key,r) && r.generation==epoch && r.pixels==b.width*b.height
		&& r.commands==1 && !desktop.reclaim(key,r));
	for (int y=b.y;y<b.y+int(b.height);++y) for (int x=b.x;x<b.x+int(b.width);++x)
		reference[y][x]=f.expected(x,H-1-y);
	assert(!memcmp(image,reference,sizeof(image)));
	for (int y=0;y<H;++y) for (int x=0;x<W;++x)
		assert((angle==90?panel[x][H-1-y]:panel[W-1-x][y])==reference[y][x]);
}

void compose(Display& display,MesaImageQueue& q,const Input& f,const Input* next,
	DesktopVideo& video,PlaneUpload& upload,unsigned angle)
{
	assert(q.transfer(f.frame) && !q.present(f.frame,video,angle,nullptr));
	if (next) assert(!q.transfer(next->frame));
	display.use(display.compositor);
	const auto epoch=f.frame.generation;
	// Limited-range neutral chroma. Luma alternates black and white in
	// asymmetric 2x2 groups. The excluded vertical bar models an overlay.
	uint8_t bytes[128]{};
	const bool ten=f.seq%2;
	const n150_media::LinearSurface layout{sizeof(bytes),0,80,7,4,20,20,ten};
	auto sample=[&](unsigned at,uint8_t v){
		bytes[at+unsigned(ten)]=v; // v*4 in bits 15:6 for P010
	};
	for (int y=0;y<4;++y) for (int x=0;x<7;++x)
		sample(y*20+x*(1+ten),((x+y+f.seq)&1)?235:16);
	for (int y=0;y<2;++y) for (int x=0;x<8;++x)
		sample(80+y*20+x*(1+ten),128);
	VideoView view{{},{230,205,700,400},{{230,205,300,400},{580,205,350,400}},2,epoch};
	assert(upload.stage(bytes,sizeof(bytes),layout,n150_media::SdrMatrix::Limited709,view.planes));
	++view.generation;
	assert(!q.present(f.frame,video,angle,&view));
	--view.generation;
	auto stale=f.frame;
	++stale.lease;
	assert(!q.skip(stale) && !q.present(stale,video,angle,&view));
	assert(!q.present(f.frame,video,0,&view) && q.present(f.frame,video,angle,&view));
	assert(!q.present(f.frame,video,angle,&view) && !q.skip(f.frame));
	glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
	glReadPixels(0,0,H,W,GL_BGRA,GL_UNSIGNED_BYTE,panel);
	assert(glGetError()==GL_NO_ERROR);
	for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
		const bool visible=y>=205 && y<605 && x>=230 && x<930 && (x<530 || x>=580);
		const bool white=(((x-230)/100+(y-205)/100+f.seq)&1)!=0;
		const auto expected=visible ? (white?0xffffffffu:0xff000000u) : f.expected(x,H-1-y);
		assert((angle==90?panel[W-1-x][H-1-y]:panel[x][y])==expected);
	}
	display.use(display.reader);
	until([&]{ return q.reclaim(f.frame); });
	assert(!q.reclaim(f.frame));
}

void run()
{
	Display display;
	Program program;
	display.use(display.reader);
	assert(!glIsBuffer(program.vbo));
	display.use(display.writer);
	Input inputs[capacity];
	MesaImageQueue q;
	DesktopQueue desktop;
	uid=1;
	assert(!inputs[0].bo.open());
	uid=0;
	for (unsigned i=0;i<capacity;++i) inputs[i].open(i);
	assert(active==capacity && !views);
	float forbidden[3][4]{};
	++team;
	assert(!inputs[0].bo.write(forbidden) && !inputs[0].bo.close());
	--team;
	n150_buffer_cpu_map wrong{N150_LAB_MAP_VERSION,0,inputs[0].bo.handle(),0,0,0,0,0};
	const auto other=inputs[1].bo.transport();
	assert(other.control(other.cookie,N150_LAB_CPU_MAP,&wrong,sizeof(wrong))!=0 && !views);
	assert(!q.createWriter(display.reader,Adapter::Iris,W,H));
	assert(!q.createWriter(display.writer,Adapter::Software,W,H));
	unsigned seq=0;
	uint64_t bytes=0;
	Frame old{};
	for (const auto target:{Target::Surface,Target::Compositor,Target::Desktop}) {
		const bool small=target==Target::Surface,composed=target==Target::Compositor;
		const uint32_t width=small?128:W,height=small?80:H;
		assert(q.createWriter(display.reader,Adapter::Software,width,height));
		glViewport(0,0,width,height);
		assert(!q.attachReader(target));
		display.use(display.reader);
		assert(!q.attachReader(Target::Compositor,display.writer));
		assert(q.attachReader(target,composed?display.compositor:EGL_NO_CONTEXT));
		assert(!q.transfer(old));
		display.use(display.writer);
		for (unsigned batch=0;batch<(small||composed?2u:4u);++batch) {
			const unsigned angle=(batch>=(small||composed?1u:2u))?270:90;
			const uint64_t epoch=1+unsigned(target)*2+(angle==270);
			bool first=small||composed||!(batch%2);
			Frame rejected{};
			if (!first) assert(!q.begin(epoch-1,rejected));
			assert(q.begin(epoch,rejected) && q.cancel(rejected));
			Frame fresh{};
			assert(q.begin(epoch,fresh) && !q.cancel(rejected) && q.cancel(fresh));
			for (auto& f:inputs) {
				++seq;
				const Rect damage=first?Rect{0,0,width,height}:Rect{141+int(seq),109+int(seq),333,117};
				f.produce(q,program,seq,epoch,damage,first);
				if (!small && !composed) {
					bytes+=4ull*damage.width*damage.height;
					first=false;
				}
			}
			assert(views==capacity && !q.begin(epoch,rejected) && !q.closeWriter());
			assert(!q.transfer(inputs[0].frame));
			display.use(display.reader);
			assert(!q.closeReader());
			auto bad=inputs[0].frame;
			++bad.generation;
			assert(!q.transfer(inputs[1].frame));
			assert(!q.transfer(bad));
			DesktopVideo video;
			PlaneUpload upload;
			if (composed) {
				display.use(display.compositor);
				assert(!video.init(epoch,Adapter::Iris) && video.init(epoch,Adapter::Software));
				display.use(display.reader);
			}
			for (unsigned i=0;i<capacity;++i) {
				auto& f=inputs[i];
				if (composed)
					compose(display,q,f,i+1<capacity?inputs+i+1:nullptr,video,upload,angle);
				else {
					assert(q.transfer(f.frame) && !q.transfer(f.frame));
					if (small) checkSmall(f);
				}
			}
			assert(q.downloadBytes()==bytes);
			assert(q.retireSurface(inputs[1].frame)==QueueResult::Stale);
			for (unsigned i=0;i<capacity;++i) {
				auto& f=inputs[i];
				if (small || composed) {
					assert(waitFor([&]{return q.retireSurface(f.frame);})==QueueResult::Submitted);
					assert(q.retireSurface(f.frame)==QueueResult::Stale);
				} else presentCpu(desktop,q,f,i+1<capacity?inputs+i+1:nullptr,angle,!(batch%2) && !i);
			}
			if (composed) {
				display.use(display.compositor);
				assert(upload.close() && video.close());
			}
			display.use(display.writer);
			for (auto& f:inputs) f.release();
			old=inputs[capacity-1].frame;
			assert(!views);
		}
		if (composed) {
			// A late compositor frame may release its input blit first,
			// but the independent Exchange still pins the output texture.
			Frame late{};
			assert(q.begin(old.generation,late));
			glClear(GL_COLOR_BUFFER_BIT);
			assert(q.publish(late,{0,0,W,H}));
			display.use(display.reader);
			assert(q.transfer(late));
			assert(waitFor([&]{return q.retireSurface(late);})==QueueResult::Submitted);
			assert(!q.closeReader() && !q.reclaim(late));
			display.use(display.compositor);
			assert(q.skip(late) && !q.skip(late));
			display.use(display.reader);
			until([&]{ return q.reclaim(late); });
		}
		display.use(display.reader);
		assert(q.closeReader() && !q.failed());
		if (target==Target::Desktop) {
			assert(q.attachReader(target));
			display.use(display.writer);
			Frame renewal{};
			assert(q.begin(old.generation,renewal));
			assert(!q.publish(renewal,{0,0,1,1}) && q.cancel(renewal));
			display.use(display.reader);
			assert(q.closeReader());
		}
		display.use(display.writer);
		assert(q.closeWriter() && !q.failed());
	}
	assert(desktop.close());
	for (auto& f:inputs) assert(f.bo.close());
	for (const auto cookie:sessions) assert(!cookie);
	assert(!views && !active && seq==24);
	printf("BO frames=%u independent_namespaces=2 slots=3 revoked_views=%u leaked_areas=%u\n",seq,seq,active);
	printf("GL swap=6 composed_swap=6 dropped_without_swap=1 NV12=3 P010=3 angles=90,270 transport_download=0 oracle_pixels=%u\n",
		6*(128*80+W*H));
	printf("CPU desktop_present=12 dense_read_bytes=%llu full_read_bytes=%u oracle_panel_pixels=%u\n",
		(unsigned long long)bytes,12*W*H*4,12*W*H);
	puts("PASS Mesa userspace, BufferLab hooks, simulated OS. Iris=0 native_RCS=0 VCS=0 scanout=0");
}
}

int main()
{
	run();
}
