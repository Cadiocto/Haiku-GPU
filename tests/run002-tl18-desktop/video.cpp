// SPDX-License-Identifier: MIT
// Real parser, private VLD driver, EGLImage sharing and GLSL. The fixture
// makes GL test patterns for each synthetic target. No hardware decode.
#define N150_VIDEO_API 1
#include "IrisClientApi.h"
#include "N150VideoImages.h"
#include "N150DesktopLayer.h"
#include "N150VideoUpload.h"
#include "Run002StreamWorker.h"
#include <va/va_backend.h>
extern "C" {
#include <libavformat/avformat.h>
}
#include <cassert>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <vector>
#include <chrono>
#include <thread>
constexpr unsigned w=128,h=80;
#include "run002_va_transport.inc"
namespace n150_gl {
// These four calls are specific to the patterned GL producer in this fixture.
static decltype(&::glEnable) glEnable;
static decltype(&::glScissor) glScissor;
static decltype(&::glTexStorage2D) glTexStorage2D;
static decltype(&::glClearBufferuiv) glClearBufferuiv;
static void loadFixture()
{
#define LOAD_FIXTURE(f) assert((f=reinterpret_cast<decltype(f)>(eglGetProcAddress(#f))))
	LOAD_FIXTURE(glEnable);
	LOAD_FIXTURE(glScissor);
	LOAD_FIXTURE(glTexStorage2D);
	LOAD_FIXTURE(glClearBufferuiv);
#undef LOAD_FIXTURE
}
using namespace std::chrono;
constexpr int W=1920,H=1200;
constexpr uint64_t generation=73;
constexpr unsigned bg[3]={25,51,117};
constexpr Box target{-27,137,1825,833};
constexpr Box visible[]={{0,137,671,833},{913,137,885,833}};
static uint64_t checked=0;
static std::vector<uint8_t> pixels(W*H*4);

extern "C" int __wrap_av_hwdevice_ctx_create(AVBufferRef** out,AVHWDeviceType type,
	const char* name,AVDictionary* options,int)
{
	if (TransportDriver::endpoint && TransportDriver::endpoint->state.caps.codecs==RENKU_N150_CODEC_HCP_IP_ONLY) {
		const auto* item=av_dict_get(options,"connection_type",nullptr,0);
		assert(item && !strcmp(item->value,"renku-hcp") && av_dict_count(options)==1);
	} else if (TransportDriver::endpoint && TransportDriver::endpoint->profile==RENKU_AVC_HIGH_IP) {
		const auto* item=av_dict_get(options,"connection_type",nullptr,0);
		assert(item && !strcmp(item->value,"renku-ip") && av_dict_count(options)==1);
	} else assert(!options);
	assert(type==AV_HWDEVICE_TYPE_VAAPI && !strcmp(name,"/dev/misc/n150_render"));
	assert(TransportDriver::endpoint);
	*out=av_hwdevice_ctx_alloc(type);
	assert(*out);
	auto* api=reinterpret_cast<AVHWDeviceContext*>((*out)->data);
	static_cast<AVVAAPIDeviceContext*>(api->hwctx)->display=&TransportDriver::endpoint->display;
	return av_hwdevice_ctx_init(*out);
}

template<class Poll> static void waitFor(Poll done)
{
	const auto end=steady_clock::now()+seconds(5);
	while (!done()) {
		assert(steady_clock::now()<end);
		std::this_thread::yield();
	}
}

struct Context {
	EGLDisplay d=EGL_NO_DISPLAY;
	EGLContext writer=EGL_NO_CONTEXT,reader=EGL_NO_CONTEXT;
	EGLSurface output=EGL_NO_SURFACE,scratch=EGL_NO_SURFACE;
	Exchange desk;
	VideoSession session;
	Context()
	{
		assert(loadEgl());
		d=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);
		assert(d && eglInitialize(d,nullptr,nullptr) && eglBindAPI(EGL_OPENGL_API));
		const EGLint attr[]={EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_BIT,
			EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
		EGLConfig cfg{};
		EGLint count=0;
		assert(eglChooseConfig(d,attr,&cfg,1,&count) && count==1);
		const EGLint profile[]={EGL_CONTEXT_MAJOR_VERSION,3,EGL_CONTEXT_MINOR_VERSION,3,
			EGL_CONTEXT_OPENGL_PROFILE_MASK,EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT,EGL_NONE};
		const EGLint size[]={EGL_WIDTH,H,EGL_HEIGHT,W,EGL_NONE};
		const EGLint tiny[]={EGL_WIDTH,4,EGL_HEIGHT,4,EGL_NONE};
		writer=eglCreateContext(d,cfg,EGL_NO_CONTEXT,profile);
		reader=eglCreateContext(d,cfg,writer,profile);
		output=eglCreatePbufferSurface(d,cfg,size);
		scratch=eglCreatePbufferSurface(d,cfg,tiny);
		assert(reader && writer && output && scratch);
		read();
		assert(loadGl());
		loadFixture();
		assert(!session.start(writer,generation)); // refuse llvmpipe by default
		assert(session.start(writer,generation,Adapter::Software));
		write();
		assert(desk.create(reader,W,H));
	}
	void read() { assert(eglMakeCurrent(d,output,output,reader)); }
	void write() { assert(eglMakeCurrent(d,scratch,scratch,writer)); }
	Ticket publish()
	{
		assert(desk.begin());
		glDisable(GL_SCISSOR_TEST);
		glDisable(GL_DITHER);
		glClearColor(bg[0]/255.f,bg[1]/255.f,bg[2]/255.f,1);
		glClear(GL_COLOR_BUFFER_BIT);
		Ticket t{};
		assert(desk.publish(t));
		return t;
	}
	~Context()
	{
		write();
		assert(desk.destroy());
		read();
		assert(session.close());
		assert(eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT));
		assert(eglDestroyContext(d,reader) && eglDestroyContext(d,writer));
		assert(eglDestroySurface(d,output) && eglDestroySurface(d,scratch));
		assert(eglTerminate(d) && eglReleaseThread());
	}
};

static void sample(unsigned* rgb,bool ten,unsigned seq,unsigned quad)
{
	const int k=ten?4:1;
	rgb[0]=k*(29+(seq*19+quad*37)%201)+(ten?1:0);
	rgb[1]=k*(58+quad*38)+(ten?2:0);
	rgb[2]=k*(162-quad*27)+(ten?3:0);
}

// A zero VA id is distinct from an empty slot. Exercise a separate
// fixed pool backed by an existing pair of fixture textures.
static void zeroSurface(VADisplay d,const AVFrame& source,n150_ipc::Tag tag,GLuint* names)
{
	auto* pool=av_buffer_allocz(sizeof(AVHWFramesContext));
	assert(pool);
	auto& frames=*reinterpret_cast<AVHWFramesContext*>(pool->data);
	frames.format=AV_PIX_FMT_VAAPI;
	const auto& origin=*reinterpret_cast<AVHWFramesContext*>(source.hw_frames_ctx->data);
	frames.device_ctx=origin.device_ctx;
	frames.width=origin.width;
	frames.height=origin.height;
	frames.sw_format=origin.sw_format;
	AVVAAPIFramesContext cfg{};
	VASurfaceID ids[]={91,0};
	frames.hwctx=&cfg;
	frames.initial_pool_size=cfg.nb_surfaces=2;
	cfg.surface_ids=ids;
	AVFrame frame{};
	frame.format=AV_PIX_FMT_VAAPI;
	frame.hw_frames_ctx=pool;
	VideoImages images;
	ImageLease lease{};
	assert(!images.bind(d,pool,VA_INVALID_SURFACE,names[0],names[1]));
	assert(!images.bind(d,pool,0,names[1],names[0]));
	assert(images.bind(d,pool,0,names[0],names[1]));
	assert(!images.bind(d,pool,0,names[0],names[1]));
	assert(!images.acquire(d,frame,tag,lease)); // missing reference
	frame.buf[0]=av_buffer_create(nullptr,0,nullptr,nullptr,0);
	assert(frame.buf[0] && !frame.buf[0]->data && !frame.data[3]);
	assert(images.acquire(d,frame,tag,lease) && !lease.surface && lease.lease);
	frames.height+=2;
	assert(!images.release(lease) && !images.close());
	frames.height=origin.height;
	assert(images.release(lease) && !images.release(lease));
	assert(!images.acquire(d,frame,tag,lease));
	++tag.serial;
	assert(!images.acquire(d,frame,tag,lease)); // stale PTS
	++tag.ptsUs;
	ids[0]=0;
	assert(!images.acquire(d,frame,tag,lease)); // a different slot drifted
	ids[0]=91;
	frames.width+=2;
	assert(!images.acquire(d,frame,tag,lease));
	frames.width=origin.width;
	frames.sw_format=origin.sw_format==AV_PIX_FMT_NV12 ? AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12;
	assert(!images.acquire(d,frame,tag,lease));
	frames.sw_format=origin.sw_format;
	ids[1]=7;
	assert(!images.acquire(d,frame,tag,lease));
	ids[1]=0;
	assert(images.acquire(d,frame,tag,lease) && images.release(lease) && images.close());
	av_buffer_unref(&frame.buf[0]);
	av_buffer_unref(&pool);
}

// No VA read or CPU upload. Draw each completed surface into an integer
// framebuffer. Avcodec may reorder surfaces at output.
struct Pattern {
	VideoImages images;
	GLuint pairs[64][2]{};
	GLuint fbo=0;
	VASurfaceID last=0;
	unsigned seq=0,leases=0;
	TransportDriver& driver;
	const bool cache;
	GLuint views[64][2]{};
	unsigned registrations=0;
	Pattern(TransportDriver& d,bool direct,bool cached=false):
		images(direct ? VideoImages::Sharing::Textures:cached ? VideoImages::Sharing::CachedImages
			:VideoImages::Sharing::Images),driver(d),cache(cached)
	{
		glGenFramebuffers(1,&fbo);
	}
	bool acquire(VADisplay d,const AVFrame& f,n150_ipc::Tag tag,ImageLease& lease)
	{
		const auto id=VASurfaceID(uintptr_t(f.data[3]));
		auto& slot=driver.surface(id);
		assert(!last && slot.tag && slot.read!=slot.tag && !driver.reads);
		// Reusing a DPB reference can also poll a later picture in
		// decode order. Require the exact output sequence to be visible.
		assert(slot.visible==slot.tag && driver.waits>=leases+1 && driver.waits<=driver.issued);
		seq=slot.tag;
		auto* names=pairs[&slot-driver.targets];
		const bool setup=!names[0];
		if (setup) glGenTextures(2,names);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbo);
		const bool ten=driver.ten;
		for (unsigned i=0;i<2;++i) {
			const auto internal=i?(ten?GL_RG16UI:GL_RG8UI):(ten?GL_R16UI:GL_R8UI);
			glBindTexture(GL_TEXTURE_2D,names[i]);
			if (setup) glTexStorage2D(GL_TEXTURE_2D,1,internal,w>>i,h>>i);
			glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,names[i],0);
			assert(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
			glEnable(GL_SCISSOR_TEST);
			for (unsigned q=0;q<4;++q) {
				unsigned yuv[4]{};
				sample(yuv,ten,seq,q);
				unsigned values[4]{};
				for (unsigned c=0;c<=i;++c)
					values[c]=ten?(yuv[i+c]<<6)|35:yuv[i+c];
				glScissor((q&1)*(w>>(i+1)),(q>>1)*(h>>(i+1)),w>>(i+1),h>>(i+1));
				glClearBufferuiv(GL_COLOR,0,values);
			}
			glDisable(GL_SCISSOR_TEST);
		}
		assert(glGetError()==GL_NO_ERROR);
		if (!leases) zeroSurface(d,f,tag,names);
		if (setup) {
			++registrations;
			assert(!images.bind(d,f.hw_frames_ctx,id,names[0],names[0]));
			assert(images.bind(d,f.hw_frames_ctx,id,names[0],names[1]));
			assert(!images.bind(d,f.hw_frames_ctx,id,names[0],names[1]));
		}
		assert(!images.acquire(nullptr,f,tag,lease));
		assert(images.acquire(d,f,tag,lease));
		assert(!images.close() && !images.acquire(d,f,tag,lease));
		if (cache) {
			auto& saved=views[&slot-driver.targets];
			assert(lease.textureY && lease.textureUV && !lease.y && !lease.uv
				&& lease.textureY!=names[0] && lease.textureUV!=names[1]);
			if (setup) { saved[0]=lease.textureY; saved[1]=lease.textureUV; }
			assert(saved[0]==lease.textureY && saved[1]==lease.textureUV);
		}
		last=id;
		++leases;
		return true;
	}
	bool release(const ImageLease& lease)
	{
		assert(last==lease.surface && driver.surface(last).tag==seq);
		auto bad=lease;
		++bad.tag.serial;
		assert(!images.release(bad));
		bad=lease;
		++bad.textureUV;
		assert(!images.release(bad));
		assert(images.release(lease) && !images.release(lease));
		// The fixture reuses the same retirement marker for both routes.
		// No RENKU_VLD_READ was issued, as asserted independently.
		driver.surface(last).read=seq;
		last=0;
		return true;
	}
	void close()
	{
		assert(!last && images.close());
		for (auto& pair:views) if (pair[0]) assert(!glIsTexture(pair[0]) && !glIsTexture(pair[1]));
		for (auto& pair:pairs) {
			if (pair[0]) assert(glIsTexture(pair[0]) && glIsTexture(pair[1]));
			glDeleteTextures(2,pair);
		}
		glDeleteFramebuffers(1,&fbo);
		assert(glGetError()==GL_NO_ERROR);
	}
};

static void verify(int angle,Box crop,unsigned opacity,unsigned seq,bool ten,bool full,bool hd)
{
	// An independent double-precision color reference. Allow one level
	// at fixed-point round boundaries. Occlusion must be byte-exact.
	int rgb[4][3]{};
	for (unsigned q=0;q<4;++q) {
		unsigned yuv[3]{};
		sample(yuv,ten,seq,q);
		const int k=ten?4:1,n=ten?1023:255;
		const double kr=hd?.2126:.299,kb=hd?.0722:.114;
		const double y=(double(yuv[0])-(full?0:16*k))/(full?n:219*k);
		const double u=(double(yuv[1])-128*k)/(full?n:224*k);
		const double v=(double(yuv[2])-128*k)/(full?n:224*k);
		const double r=y+2*(1-kr)*v,b=y+2*(1-kb)*u;
		const double values[]={r,(y-kr*r-kb*b)/(1-kr-kb),b};
		for (int c=0;c<3;++c) {
			const int value=std::clamp(int(255*values[c]+.5),0,255);
			rgb[q][c]=(value*opacity+bg[c]*(255-opacity)+127)/255;
		}
	}
	glReadPixels(0,0,H,W,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
	assert(glGetError()==GL_NO_ERROR);
	for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
		const int at=angle==90?(W-1-x)*H+(H-1-y):x*H+y;
		const bool video=y>=137 && y<970 && (x<671 || (x>=913 && x<1798));
		const int sx=crop.x+((x-target.x)*2+1)*crop.w/(2*target.w);
		const int sy=crop.y+((y-target.y)*2+1)*crop.h/(2*target.h);
		const int q=(sx>=int(w/2))+2*(sy>=int(h/2));
		for (int c=0;c<3;++c) {
			const int expected=video?rgb[q][c]:int(bg[c]);
			const int seen=pixels[at*4+c];
			assert(std::abs(seen-expected)<=int(video && opacity));
		}
		assert(pixels[at*4+3]==255);
	}
	checked+=W*H;
}

template<class Owner>
static void compose(Context& c,Owner& owner,n150_ipc::Tag tag,int angle,unsigned seq,
	bool ten,bool full,bool hd,Box crop,unsigned opacity,DesktopLayer* active=nullptr,Ticket scene={})
{
	auto& session=c.session;
	auto& desk=c.desk;
	auto t=active?scene:c.publish();
	c.read();
	auto draw=[&](uint64_t output,Ticket scene,int64_t media,unsigned alpha) {
		if (active) return active->draw(session,scene,output,tag,media,target,visible,2,alpha);
		return session.draw(desk,scene,output,angle,tag,media,target,visible,2,alpha);
	};
	assert(!draw(generation+1,t,tag.ptsUs,opacity));
	assert(!draw(generation,t,int64_t(tag.ptsUs)-1,opacity));
	assert(!draw(generation,{t.texture,t.serial+1},tag.ptsUs,opacity));
	assert(!draw(generation,t,tag.ptsUs,256));
	assert((active?active->state():desk.state())==State::Ready && session.state()==VideoState::Ready);
	assert(draw(generation,t,tag.ptsUs,opacity));
	assert(session.state()==VideoState::Drawn);
	verify(angle,crop,opacity,seq,ten,full,hd);
	VideoSwap swap{};
	assert(session.swap(tag,swap) && session.state()==VideoState::Sent);
	auto bad=swap;
	++bad.desktop.serial;
	assert(!session.acknowledge(bad));
	c.write();
	assert(!owner.release(swap));
	// Simulated display acknowledgement only. A pbuffer has no scanout.
	assert(session.acknowledge(swap) && !session.acknowledge(swap));
	assert(!owner.release(bad));
	waitFor([&]{return owner.release(swap);});
	assert(!owner.release(swap) && session.state()==VideoState::Idle);
	waitFor([&]{return active?active->reclaim(t):desk.reclaim(t);});
}

static void cpuCases(Context& c)
{
	auto& session=c.session;
	assert(session.begin(2));
	VideoUpload upload;
	using n150_render::Surface;
	using n150_render::Rect;
	n150_render::DesktopQueue queue;
	std::vector<uint32_t> back(W*H,0xff193375),panel(W*H,0xa5a5a5a5);
	const Surface logical{reinterpret_cast<uint8_t*>(back.data()),back.size()*4,W,H,W*4};
	const Surface front{reinterpret_cast<uint8_t*>(panel.data()),panel.size()*4,H,W,H*4};
	const Rect fullDesk{0,0,W,H};
	DesktopLayer layer;
	auto publish=[&](unsigned angle,const Rect* r,unsigned count,Ticket& out) {
		return layer.publish(queue,logical,front,angle,generation,{generation,true},r,count,out);
	};
	for (unsigned angle:{90u,270u}) {
		assert(layer.open(c.reader));
		Ticket t{};
		assert(!publish(angle,nullptr,0,t));
		assert(!layer.publish(queue,logical,front,angle,generation,{generation,false},&fullDesk,1,t));
		assert(publish(angle,&fullDesk,1,t));
		auto restore=[&] {
			c.read();
			assert(!layer.restore(session,t,generation-1));
			assert(layer.restore(session,t,generation));
			glReadPixels(0,0,H,W,GL_BGRA,GL_UNSIGNED_BYTE,pixels.data());
			assert(glGetError()==GL_NO_ERROR);
			for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
				const int at=angle==90?(W-1-x)*H+(H-1-y):x*H+y;
				assert(!memcmp(&back[y*W+x],pixels.data()+at*4,4));
			}
			checked+=W*H;
			c.write();
			waitFor([&]{return layer.reclaim(t);});
		};
		restore();
		Rect damage[]={{5,113,603,38},{1311,75,325,881}};
		Rect invalid[]={damage[0],{1900,5,21,1}};
		assert(!publish(angle,invalid,2,t));
		assert(!publish(angle==90?270:90,damage,2,t));
		for (int pass=0;pass<2;++pass) {
			for (auto r:damage) for (int y=0;y<int(r.height);++y)
				for (int x=0;x<int(r.width);++x) back[(r.y+y)*W+x+r.x]^=0x00834723u;
			assert(publish(angle,damage,2,t));
			restore();
		}
		if (angle==90) assert(layer.close());
	}
	const auto sent=layer.uploadBytes();
	assert(sent==8ull*(W*H+2*(603*38+325*881)));
	for (unsigned i=1;i<=16;++i) {
		bool ten=(i-1)&1,hd=(i-1)&2,full=(i-1)&4;
		auto* f=av_frame_alloc();
		f->format=ten?AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12;
		// 130x82 and 129x81 require the final pair, including
		// chroma from the rounded-up row on the odd-height case.
		const unsigned extra=i<=8 ? 0:i<=12 ? 2:1;
		f->width=w+extra;
		f->height=h+extra;
		assert(!av_frame_get_buffer(f,512));
		f->pts=i*11111;
		f->colorspace=hd?AVCOL_SPC_BT709:AVCOL_SPC_SMPTE170M;
		f->color_trc=AVCOL_TRC_BT709;
		f->color_primaries=hd?AVCOL_PRI_BT709:AVCOL_PRI_SMPTE170M;
		f->color_range=full?AVCOL_RANGE_JPEG:AVCOL_RANGE_MPEG;
		f->crop_left=3; f->crop_top=5;
		if (!extra) { f->crop_right=2; f->crop_bottom=4; }
		else {
			f->color_trc=AVCOL_TRC_UNSPECIFIED;
			f->color_primaries=AVCOL_PRI_UNSPECIFIED;
		}
		const Box crop{3,5,extra ? f->width-3:123,extra ? f->height-5:71};
		for (unsigned p=0;p<2;++p) for (unsigned y=0;y<((h+extra+p)>>p);++y)
			for (unsigned x=0;x<w+extra+(extra&p);++x) {
				unsigned buf[3]{};
				sample(buf,ten,i,unsigned(x>=w/2)+2*unsigned(y>=(h>>(p+1))));
				auto* ptr=f->data[p]+f->linesize[p]*y;
				const auto v=buf[p?p+(x&1):0];
				if (ten) reinterpret_cast<uint16_t*>(ptr)[x]=(v<<6)|63;
				else ptr[x]=v;
			}
		n150_ipc::Tag tag{2,i,uint64_t(f->pts)};
		const auto path=(i>8)?VideoPath::SoftwareUpload:VideoPath::DownloadUpload;
		assert(!upload.offer(session,tag,f,VideoPath::Shared));
		if (i==13) {
			f->color_trc=AVCOL_TRC_SMPTE2084;
			assert(!upload.offer(session,tag,f,path));
			f->color_trc=AVCOL_TRC_UNSPECIFIED;
			f->crop_right=SIZE_MAX;
			assert(!upload.offer(session,tag,f,path));
			f->crop_right=0;
			f->color_range=AVCOL_RANGE_UNSPECIFIED;
			assert(!upload.offer(session,tag,f,path));
			f->color_range=AVCOL_RANGE_JPEG;
		}
		assert(upload.offer(session,tag,f,path) && !upload.close());
		av_frame_free(&f);
		Ticket t{};
		assert(publish(270,nullptr,0,t));
		compose(c,upload,tag,270,i,ten,full,hd,crop,i==1?0:i*15,&layer,t);
	}
	assert(upload.close() && layer.uploadBytes()==sent && layer.close());
	for (auto px:panel) assert(px==0xa5a5a5a5);
	printf("GL_DESKTOP rotate=90,270 full=2 dirty=4 video_only=16 bytes=%llu front_CPU_writes=0\n",
		(unsigned long long)sent);
	const auto& t=session.traffic();
	const uint64_t tailBytes=6*(130*82+129*81+4*65*41);
	assert(t.software==8 && t.downloaded==8 && t.uploadBytes==12*w*h*3/2+tailBytes
		&& t.downloadBytes==12*w*h*3/2 && t.released==32);
	printf("GL_UPLOAD NV12/P010 BT601/709 full/limited alpha=0..240 odd_crop=16 GPU=NOT_RUN\n");
	printf("GL_UPLOAD rounded_uv=129x81,130x82 bytes=%llu HDR/overflow/unknown_range refused\n",
		(unsigned long long)tailBytes);
}

int exercise(int argc,char** argv)
{
	assert(argc==5);
	const bool direct=!strcmp(argv[4],"textures");
	const bool cache=!strcmp(argv[4],"cached");
	assert(direct || cache || !strcmp(argv[4],"images"));
	const bool ten=atoi(argv[3])==10;
	const bool avc=!strcmp(argv[2],"h264");
	auto profile=avc ? VAProfileH264High :
		!strcmp(argv[2],"hevc") ? (ten ? VAProfileHEVCMain10 : VAProfileHEVCMain) :
		!strcmp(argv[2],"vp9") ? (ten ? VAProfileVP9Profile2 : VAProfileVP9Profile0) :
		VAProfileAV1Profile0;
	if (avc && !direct && !cache) transportControls();
	AVFormatContext* input=nullptr;
	assert(!avformat_open_input(&input,argv[1],nullptr,nullptr));
	assert(!avformat_find_stream_info(input,nullptr) && input->nb_streams==1);
	auto* original=avcodec_alloc_context3(avcodec_find_decoder_by_name(argv[2]));
	assert(!avcodec_parameters_to_context(original,input->streams[0]->codecpar));
	original->pkt_timebase={1,1000000};
	TransportDriver driver(profile,ten);
	Context c;
	Pattern pattern(driver,direct,cache);
	VideoImport<Pattern> view(c.session,pattern);
	n150_stream::Decoder decoder;
	assert(view.begin(1) && !view.begin(1));
	assert(!decoder.openSurfaces(*original) && decoder.openSurfaces(*original)<0);
	AVPacket* packet=av_packet_alloc();
	unsigned count=0;
	int64_t last=-1;
	for (;;) {
		const int rc=decoder.receiveSurface(view);
		if (rc==AVERROR_EOF) break;
		if (rc==AVERROR(EAGAIN)) {
			const int read=av_read_frame(input,packet);
			assert(read==0 || read==AVERROR_EOF);
			if (!read) av_packet_rescale_ts(packet,input->streams[0]->time_base,original->pkt_timebase);
			assert(!decoder.sendSurfacePacket(read?nullptr:packet));
			av_packet_unref(packet);
			continue;
		}
		assert(rc==0);
		const auto tag=view.token();
		assert(tag.generation==1 && tag.serial==count+1 && int64_t(tag.ptsUs)>last);
		last=tag.ptsUs;
		assert(!decoder.retireSurface(view) && !decoder.closeSurfaces());
		assert(decoder.receiveSurface(view)<0 && decoder.sendSurfacePacket(nullptr)<0);
		compose(c,view,tag,count%2?270:90,pattern.seq,ten,false,true,{0,0,w,h},
			(count%3==0)?128:255);
		assert(!pattern.images.close()); // still borrowed until exact decoder retirement
		c.read();
		assert(!decoder.retireSurface(view)); // wrong EGL context
		c.write();
		assert(!view.lost() && decoder.retireSurface(view) && !decoder.retireSurface(view));
		++count;
	}
	pattern.close();
	assert(decoder.closeSurfaces() && !driver.context);
	const auto& t=c.session.traffic();
	assert(count==16 && driver.issued==count && !driver.reads && driver.waits==count
		&& t.shared==count && !t.uploadBytes && !t.downloadBytes && t.draws==count
		&& t.swaps==count && t.acknowledged==count && t.released==count);
	const auto& stats=pattern.images.traffic();
	const unsigned created=direct ? 0:2*(cache ? pattern.registrations:count);
	assert(stats.creates==created && stats.destroys==created);
	assert(stats.cacheHits==(cache ? count-pattern.registrations:0)
		&& stats.cachedPairs==(cache ? pattern.registrations:0));
	if (cache) printf("GL_REUSE pairs=%u hits=%llu creates=%u destroys=%llu VLD_READ=0\n",
		pattern.registrations,(unsigned long long)stats.cacheHits,created,(unsigned long long)stats.destroys);
	printf("GL_IMPORT codec=%s bits=%s mode=%s EGLImage=%u shared=%u VLD_READ=0 upload=0 "
		"synthetic=1 llvmpipe=1 simulated_ack=1 VCS=NOT_RUN\n",argv[2],argv[3],argv[4],created,count);
	if (avc && !direct && !cache) cpuCases(c);
	printf("GL_PIXELS checked=%llu PASS\n",(unsigned long long)checked);
	av_packet_free(&packet);
	avcodec_free_context(&original);
	avformat_close_input(&input);
	return 0;
}
} // namespace n150_gl
int main(int argc,char** argv) { return n150_gl::exercise(argc,argv); }
