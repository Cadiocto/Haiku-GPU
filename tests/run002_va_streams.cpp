// SPDX-License-Identifier: MIT
// Real codec parsers, VA parameter packing and Media Kit packet methods.
// The vtable below does NOT decode. It stamps each target with a test image.
#include "../experiments/run002/media/Run002VaWorker.h"
#include "../experiments/run002/media/Run002VideoPump.h"
#include <va/va_backend.h>
extern "C" {
#include <libavformat/avformat.h>
}
#include <algorithm>
#include <cassert>
#include <chrono>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

using namespace n150_media;
using Timer=std::chrono::steady_clock;
constexpr unsigned w=128,h=80,frames=16;

#ifdef RUN002_VLD_TRANSPORT
#include "run002_va_transport.inc"
#endif

struct Driver {
	VADisplayContext display{};
	VADriverContext driver{};
	VADriverVTable va{};
	VAProfile profile;
	bool ten;
	bool context=false, image=false, mapped=false, pending=false;
	unsigned configs=0,probes=0,allocated=0,freed=0,issued=0,reads=0,waits=0;
	unsigned bufferCount=0,rendered=0,sliceBytes=0,active=0;
	unsigned reuse=0;
	struct Surface { bool live=false; unsigned tag=0, read=0; } surfaces[64]{};
	struct Buffer { VABufferType type{}; unsigned size=0; bool sent=false; } buffers[64]{};
	uint8_t pixels[3*w*h]{};
	unsigned fourcc() const { return ten ? VA_FOURCC_P010 : VA_FOURCC_NV12; }
	static Driver& get(VADriverContextP d) { return *static_cast<Driver*>(d->pDriverData); }
	Surface& surface(VASurfaceID id)
	{
		assert(id && id<=allocated && surfaces[id].live);
		return surfaces[id];
	}
	Driver(VAProfile expected,bool p010):profile(expected),ten(p010)
	{
		display.vadpy_magic=VA_DISPLAY_MAGIC;
		display.pDriverContext=&driver;
		driver.pDisplayContext=&display;
		driver.pDriverData=this;
		driver.vtable=&va;
		driver.max_profiles=driver.max_image_formats=1;
		va.vaQueryImageFormats=[](VADriverContextP d,VAImageFormat* list,int* n) {
			*n=1;
			list[0]={};
			list[0].fourcc=get(d).fourcc();
			return VA_STATUS_SUCCESS;
		};
		va.vaQueryConfigProfiles=[](VADriverContextP d,VAProfile* list,int* count) {
			*count=1;
			list[0]=get(d).profile;
			return VA_STATUS_SUCCESS;
		};
		va.vaGetConfigAttributes=[](VADriverContextP d,VAProfile p,VAEntrypoint entry,
			VAConfigAttrib* attr,int n) {
			auto& f=get(d);
			assert(p==f.profile && entry==VAEntrypointVLD && n==1
				&& attr->type==VAConfigAttribRTFormat);
			attr->value=f.ten ? VA_RT_FORMAT_YUV420_10 : VA_RT_FORMAT_YUV420;
			++f.probes;
			return VA_STATUS_SUCCESS;
		};
		va.vaCreateConfig=[](VADriverContextP d,VAProfile p,VAEntrypoint entry,
			VAConfigAttrib* attrs,int n,VAConfigID* id) {
			auto& f=get(d);
			assert(f.probes==1 && !f.configs && p==f.profile && entry==VAEntrypointVLD);
			if (n) assert(n==1 && attrs->type==VAConfigAttribRTFormat &&
				attrs->value==unsigned(f.ten ? VA_RT_FORMAT_YUV420_10 : VA_RT_FORMAT_YUV420));
			++f.configs;
			*id=41;
			return VA_STATUS_SUCCESS;
		};
		va.vaDestroyConfig=[](VADriverContextP d,VAConfigID id) {
			auto& f=get(d);
			assert(f.configs==1 && id==41 && !f.context);
			--f.configs;
			return VA_STATUS_SUCCESS;
		};
		va.vaQuerySurfaceAttributes=[](VADriverContextP d,VAConfigID id,
			VASurfaceAttrib* attrs,unsigned* n) {
			auto& f=get(d);
			assert(id==41 && f.configs==1);
			if (attrs) {
				assert(*n>=5);
				auto put=[&](unsigned i,VASurfaceAttribType type,int value) {
					attrs[i]={};
					attrs[i].type=type;
					attrs[i].value.type=VAGenericValueTypeInteger;
					attrs[i].value.value.i=value;
					attrs[i].flags=VA_SURFACE_ATTRIB_GETTABLE;
				};
				put(0,VASurfaceAttribPixelFormat,f.fourcc());
				attrs[0].flags|=VA_SURFACE_ATTRIB_SETTABLE;
				put(1,VASurfaceAttribMinWidth,16);
				put(2,VASurfaceAttribMinHeight,16);
				put(3,VASurfaceAttribMaxWidth,4096);
				put(4,VASurfaceAttribMaxHeight,4096);
			}
			*n=5;
			return VA_STATUS_SUCCESS;
		};
		va.vaCreateSurfaces2=[](VADriverContextP d,unsigned format,unsigned width,
			unsigned height,VASurfaceID* ids,unsigned n,VASurfaceAttrib*,unsigned) {
			auto& f=get(d);
			assert(n==1 && width==w && height==h && f.allocated<63);
			assert(format==unsigned(f.ten ? VA_RT_FORMAT_YUV420_10 : VA_RT_FORMAT_YUV420));
			ids[0]=++f.allocated;
			f.surfaces[ids[0]].live=true;
			return VA_STATUS_SUCCESS;
		};
		va.vaDestroySurfaces=[](VADriverContextP d,VASurfaceID* ids,int count) {
			auto& f=get(d);
			assert(!f.context && !f.image && count==1);
			f.surface(ids[0]).live=false;
			++f.freed;
			return VA_STATUS_SUCCESS;
		};
		va.vaCreateContext=[](VADriverContextP d,VAConfigID id,int width,int height,int,
			VASurfaceID* targets,int n,VAContextID* ctx) {
			auto& f=get(d);
			assert(!f.context && id==41 && f.configs && width==int(w) && height==int(h));
			assert(n>1 && unsigned(n)==f.allocated);
			for (int i=0;i<n;++i) f.surface(targets[i]);
			f.context=true;
			*ctx=37;
			return VA_STATUS_SUCCESS;
		};
		va.vaDestroyContext=[](VADriverContextP d,VAContextID id) {
			auto& f=get(d);
			assert(f.context && id==37 && !f.active && f.bufferCount==0);
			f.context=false;
			return VA_STATUS_SUCCESS;
		};
		va.vaCreateBuffer=[](VADriverContextP d,VAContextID id,VABufferType type,
			unsigned size,unsigned n,void* data,VABufferID* out) {
			auto& f=get(d);
			assert(f.context && id==37 && size && n && data && f.bufferCount<63);
			*out=++f.bufferCount;
			f.buffers[*out]={type,size*n,false};
			return VA_STATUS_SUCCESS;
		};
		va.vaBeginPicture=[](VADriverContextP d,VAContextID id,VASurfaceID target) {
			auto& f=get(d);
			assert(f.context && id==37 && !f.active && !f.rendered);
			// Every picture in these clips has one visible output. Never
			// overwrite an outstanding picture, including reordered frames.
			const auto& surface=f.surface(target);
			assert(surface.read==surface.tag);
			if (surface.read) ++f.reuse;
			f.active=target;
			return VA_STATUS_SUCCESS;
		};
		va.vaRenderPicture=[](VADriverContextP d,VAContextID id,VABufferID* ids,int n) {
			auto& f=get(d);
			assert(f.active && id==37 && n>0 && f.rendered<2);
			for (int i=0;i<n;++i) {
				assert(ids[i]<=f.bufferCount);
				auto& b=f.buffers[ids[i]];
				assert(b.size && !b.sent);
				b.sent=true;
				if (!f.rendered) {
					if (!i) assert(b.type==VAPictureParameterBufferType);
				} else {
					assert(n%2==0);
					assert(b.type==(i%2 ? VASliceDataBufferType : VASliceParameterBufferType));
					if (i%2) f.sliceBytes+=b.size;
				}
			}
			++f.rendered;
			return VA_STATUS_SUCCESS;
		};
		va.vaEndPicture=[](VADriverContextP d,VAContextID id) {
			auto& f=get(d);
			assert(id==37 && f.active && f.rendered==2);
			f.surface(f.active).tag=++f.issued;
			f.active=f.rendered=0;
			return VA_STATUS_SUCCESS;
		};
		va.vaDestroyBuffer=[](VADriverContextP d,VABufferID id) {
			auto& f=get(d);
			assert(id<64 && f.buffers[id].sent && f.bufferCount);
			f.buffers[id]={};
			--f.bufferCount;
			return VA_STATUS_SUCCESS;
		};
		va.vaDeriveImage=[](VADriverContextP,VASurfaceID,VAImage*) {
			return VA_STATUS_ERROR_UNIMPLEMENTED;
		};
		va.vaSyncSurface2=[](VADriverContextP d,VASurfaceID id,uint64_t timeout) {
			auto& f=get(d);
			assert(!timeout && f.surface(id).tag);
			++f.waits;
			return f.pending ? VA_STATUS_ERROR_TIMEDOUT : VA_STATUS_SUCCESS;
		};
		va.vaSyncSurface=[](VADriverContextP d,VASurfaceID id) {
			assert(!get(d).pending && get(d).surface(id).tag);
			return VA_STATUS_SUCCESS;
		};
		va.vaCreateImage=[](VADriverContextP d,VAImageFormat* fmt,int width,int height,
			VAImage* out) {
			auto& f=get(d);
			assert(!f.image && width==int(w) && height==int(h) && fmt->fourcc==f.fourcc());
			f.image=true;
			*out={};
			out->image_id=71;
			out->buf=72;
			out->width=w;
			out->height=h;
			out->num_planes=2;
			out->pitches[0]=out->pitches[1]=w*(f.ten ? 2 : 1);
			out->offsets[1]=out->pitches[0]*h;
			out->data_size=out->pitches[0]*h*3/2;
			out->format=*fmt;
			return VA_STATUS_SUCCESS;
		};
		va.vaGetImage=[](VADriverContextP d,VASurfaceID id,int x,int y,unsigned width,
			unsigned height,VAImageID image) {
			auto& f=get(d);
			assert(f.image && !x && !y && width==w && height==h && image==71);
			auto& surface=f.surface(id);
			const auto tag=surface.tag;
			assert(tag && tag!=surface.read);
			surface.read=tag;
			for (unsigned i=0;i<w*h*3/2;++i) {
				uint8_t v=i>=w*h ? 128 : ((i%w+3*(i/w)+tag)%17<8 ? 235 : 16);
				if (f.ten) { f.pixels[2*i]=0; f.pixels[2*i+1]=v; }
				else f.pixels[i]=v;
			}
			++f.reads;
			return VA_STATUS_SUCCESS;
		};
		va.vaMapBuffer=[](VADriverContextP d,VABufferID id,void** out) {
			auto& f=get(d);
			assert(id==72 && f.image && !f.mapped);
			f.mapped=true;
			*out=f.pixels;
			return VA_STATUS_SUCCESS;
		};
		va.vaUnmapBuffer=[](VADriverContextP d,VABufferID id) {
			auto& f=get(d);
			assert(id==72 && f.image && f.mapped);
			f.mapped=false;
			return VA_STATUS_SUCCESS;
		};
		va.vaDestroyImage=[](VADriverContextP d,VAImageID id) {
			auto& f=get(d);
			assert(id==71 && !f.mapped && f.image);
			f.image=false;
			return VA_STATUS_SUCCESS;
		};
	}
};

// These are the only Media Kit services replaced by the Linux harness.
// Packet extraction, retry, reset and the decoder pull below use the pinned
// RenkuOS implementation after applying the project's four media patches.
#include "metadata.inc"
using status_t=int;
enum { B_OK, B_LAST_BUFFER_ERROR, B_ERROR, B_BAD_DATA, B_NO_MEMORY, B_WOULD_BLOCK };
constexpr unsigned AVPACKET_USER_DATA_TYPE=0x66666176;
struct media_header {
	int64_t start_time=0;
	uint32_t user_data_type=0;
	alignas(avpacket_user_data) unsigned char user_data[64]{};
};
struct AVCodecDecoder {
	AVPacket* fTempPacket=nullptr;
	AVPacket* source=av_packet_alloc();
	uint8_t* fChunkBuffer=nullptr;
	size_t fChunkBufferSize=0;
	Run002VideoPump fRun002VideoPump{};
	AVCodecContext* fCodecContext=nullptr;
	AVFrame* fRawDecodedPicture=av_frame_alloc();
	AVFormatContext* input=nullptr;
	unsigned chunks=0;
	size_t simulated=0;
	bool _ResetTempPacket();
	status_t _LoadNextChunkIfNeededAndAssignStartTime();
	status_t _CopyChunkToChunkBufferAndAddPadding(const void*,size_t);
	status_t _DecodeNextVideoFrame();
	status_t _HandleNewVideoFrameAndUpdateSystemState() { return B_OK; }
	status_t GetNextChunk(const void** bytes,size_t* n,media_header* header)
	{
		++chunks;
		if (!input) {
			*bytes="video";
			*n=simulated;
			header->start_time=33000;
			return B_OK;
		}
		av_packet_unref(source);
		const int r=av_read_frame(input,source);
		if (r==AVERROR_EOF) return B_LAST_BUFFER_ERROR;
		if (r<0 || source->stream_index!=0) return B_ERROR;
		av_packet_rescale_ts(source,input->streams[0]->time_base,fCodecContext->pkt_timebase);
		*bytes=source->data;
		*n=source->size;
		header->user_data_type=AVPACKET_USER_DATA_TYPE;
		auto* data=reinterpret_cast<avpacket_user_data*>(header->user_data);
		data->pts=source->pts;
		data->dts=source->dts;
		data->stream_index=source->stream_index;
		data->duration=source->duration;
		data->flags=source->flags;
		data->pos=source->pos;
		return B_OK;
	}
	~AVCodecDecoder()
	{
		av_frame_free(&fRawDecodedPicture);
		av_packet_free(&source);
		av_packet_free(&fTempPacket);
		free(fChunkBuffer);
		avcodec_free_context(&fCodecContext);
		avformat_close_input(&input);
	}
};
#include "decoder.inc"

static void packetCases()
{
	AVCodecDecoder d;
	assert(d._ResetTempPacket());
	auto* pkt=d.fTempPacket;
	pkt->pts=44000;
	pkt->flags=AV_PKT_FLAG_CORRUPT;
	pkt->duration=24;
	pkt->pos=210;
	pkt->stream_index=13;
	d.simulated=5;
	assert(d._LoadNextChunkIfNeededAndAssignStartTime()==B_OK && pkt->size==5);
	assert(pkt->pts==AV_NOPTS_VALUE && pkt->dts==33000 && !pkt->flags
		&& !pkt->duration && pkt->pos==-1 && !pkt->stream_index);
	for (int i=0;i<AV_INPUT_BUFFER_PADDING_SIZE;++i) assert(!pkt->data[5+i]);
	pkt->pts=45000;
	assert(d._LoadNextChunkIfNeededAndAssignStartTime()==B_OK && d.chunks==1
		&& pkt->pts==45000 && pkt->size==5);
	d.fRun002VideoPump.draining=true;
	assert(d._ResetTempPacket() && !d.fRun002VideoPump.draining && !pkt->size
		&& !pkt->data && pkt->pts==AV_NOPTS_VALUE);
	for (size_t n:{size_t(0),size_t(INT_MAX-AV_INPUT_BUFFER_PADDING_SIZE),SIZE_MAX}) {
		d.simulated=n;
		assert(d._LoadNextChunkIfNeededAndAssignStartTime()==B_BAD_DATA && !pkt->size);
	}
	auto& f=*d.fRawDecodedPicture;
	int64_t us=99;
	assert(!decodedTime(f,{1,90000},us) && us==99);
	f.pts=3003;
	assert(decodedTime(f,{1,90000},us) && us==33367);
	f.best_effort_timestamp=1;
	assert(decodedTime(f,{1001,24000},us) && us==41708);
	f.best_effort_timestamp=INT64_MAX;
	assert(decodedTime(f,{1,1000000},us) && us==INT64_MAX);
	assert(!decodedTime(f,{1,1000},us) && !decodedTime(f,{INT_MAX,1},us));
	assert(!decodedTime(f,{0,1},us) && !decodedTime(f,{1,0},us));
	f.best_effort_timestamp=-1;
	assert(!decodedTime(f,{1,1000000},us));
}

static void stream(char* path,const char* codec,bool ten)
{
	VAProfile profile;
	uint32_t mask;
	if (!strcmp(codec,"h264")) { profile=VAProfileH264High; mask=RENKU_N150_CODEC_H264; }
	else if (!strcmp(codec,"hevc")) {
		profile=ten ? VAProfileHEVCMain10 : VAProfileHEVCMain;
		mask=RENKU_N150_CODEC_HEVC;
	} else if (!strcmp(codec,"vp9")) {
		profile=ten ? VAProfileVP9Profile2 : VAProfileVP9Profile0;
		mask=RENKU_N150_CODEC_VP9;
	} else { assert(!strcmp(codec,"av1")); profile=VAProfileAV1Profile0; mask=RENKU_N150_CODEC_AV1; }
#ifdef RUN002_VLD_TRANSPORT
	TransportDriver driver(profile,ten);
#else
	Driver driver(profile,ten);
#endif
	VaDecoder gate;
	AVCodecDecoder decoder;
	assert(decoder._ResetTempPacket() && decoder.source && decoder.fRawDecodedPicture);
	auto*& input=decoder.input;
	assert(!avformat_open_input(&input,path,nullptr,nullptr) && input->nb_streams==1);
	const auto* implementation=avcodec_find_decoder_by_name(codec);
	auto*& ctx=decoder.fCodecContext;
	ctx=avcodec_alloc_context3(implementation);
	assert(ctx && implementation && input->streams[0]->codecpar->codec_id==implementation->id);
	assert(!avcodec_parameters_to_context(ctx,input->streams[0]->codecpar));
	ctx->pkt_timebase={1,1000000};
	ctx->thread_count=1;
	assert(!gate.attach(*ctx,mask));
	ctx->hw_device_ctx=av_hwdevice_ctx_alloc(AV_HWDEVICE_TYPE_VAAPI);
	assert(ctx->hw_device_ctx);
	auto* api=reinterpret_cast<AVHWDeviceContext*>(ctx->hw_device_ctx->data);
	static_cast<AVVAAPIDeviceContext*>(api->hwctx)->display=&driver.display;
	assert(!av_hwdevice_ctx_init(ctx->hw_device_ctx));
	assert(!n150_va_attach(&gate,ctx,0) && n150_va_attach(&gate,ctx,mask)
		&& !n150_va_attach(&gate,ctx,mask));
	assert(avcodec_open2(ctx,implementation,nullptr)==0);
	uint8_t storage[3][w*h*3]{},bitmap[2][4*w*h]{};
	const unsigned pitch=w*(ten ? 2 : 1);
	WorkerStorage slots{};
	for (unsigned j=0;j<3;++j)
		slots[j]={storage[j],sizeof(storage[j]),{pitch*h*3/2,0,pitch*h,w,h,pitch,pitch,ten}};
	using Output=WorkerPlayback;
	using R=Output::Result;
	using E=Output::Event;
	auto* held=av_frame_alloc();
	assert(held);
	Output playback(*held);
	unsigned shown=0,dropped=0,previous=0,reordered=0,pendingFrames=0;
	int64_t elapsed[frames]{};
	const auto cpuStart=std::clock();
	for (unsigned i=0;i<frames;++i) {
		const auto start=Timer::now();
		assert(decoder._DecodeNextVideoFrame()==B_OK);
		auto* raw=decoder.fRawDecodedPicture;
		assert(raw->format==AV_PIX_FMT_VAAPI && gate.probe().advertised());
		if (!i) {
			assert(n150_va_configure(&playback,&slots,SdrMatrix::Limited709,raw->hw_frames_ctx));
			assert(n150_va_pause(&playback,true) && n150_va_pause(&playback,false));
		}
		const int64_t pts=int64_t(((i+(i>=8 ? 2 : 0))*1000+15)/30)*1000;
		assert(raw->best_effort_timestamp==pts);
		const auto id=VASurfaceID(reinterpret_cast<uintptr_t>(raw->data[3]));
		const unsigned tag=driver.surface(id).tag;
		assert(tag);
		reordered+=tag<previous;
		previous=tag;
		assert(n150_va_frame(&gate,&playback,raw) && !n150_va_frame(&gate,&playback,raw));
		av_frame_unref(raw);
		// A DPB consumer may have been polled already for reference
		// reuse. Never inject a timeout on an already visible sequence.
#ifdef RUN002_VLD_TRANSPORT
		const bool visible=driver.surface(id).visible==tag;
#else
		const bool visible=false;
#endif
		if (!visible) {
			driver.pending=true;
			assert(n150_va_advance(&playback)==R::Pending && held->hw_frames_ctx && driver.reads==i);
			assert(playback.lastTransfer()==Output::Transfer::None);
			driver.pending=false;
			++pendingFrames;
		}
		assert(n150_va_advance(&playback)==R::Queued && !held->buf[0] && driver.reads==i+1);
		assert(playback.lastTransfer()==Output::Transfer::Direct);
		const auto rot=i%2 ? VideoRotation::Left : VideoRotation::Right;
		Output::Bitmap back{bitmap[shown%2],sizeof(bitmap[0]),4*h,rot};
		int64_t now=pts,wait=-1;
		struct Clock { int64_t& now; int64_t pts; uint8_t* bits; } clock{now,pts,back.bits};
		auto present=[&] {
			return n150_va_present(&playback,&back,3000,&wait,&clock,
				[](void* p) { return static_cast<Clock*>(p)->now; },
				[](void* p,Output::Bitmap target,int64_t stamp) {
					const auto& c=*static_cast<Clock*>(p);
					assert(stamp==c.pts && target.bits==c.bits);
					return true;
				});
		};
		if (i) {
			now=pts-1;
			assert(present()==E::Wait && wait==1);
		}
		now=pts+(i==10 ? 3000 : 0);
		const auto event=present();
		elapsed[i]=std::chrono::duration_cast<std::chrono::microseconds>(Timer::now()-start).count();
		if (i==10) { assert(event==E::Late); ++dropped; continue; }
		assert(event==E::Display);
		++shown;
		for (unsigned y=0;y<w;++y) for (unsigned x=0;x<h;++x) {
			const auto sx=i%2 ? w-1-y : y, sy=i%2 ? x : h-1-x;
			const auto* pixel=back.bits+4*(y*h+x);
			const int expected=(sx+3*sy+tag)%17<8 ? 255 : 0;
			assert(pixel[0]==expected && pixel[1]==expected && pixel[2]==expected && pixel[3]==255);
		}
	}
	assert(decoder._DecodeNextVideoFrame()==B_LAST_BUFFER_ERROR);
	const auto cpuEnd=std::clock();
	assert(cpuStart!=std::clock_t(-1) && cpuEnd>=cpuStart);
	const double cpuUs=1.e6*(cpuEnd-cpuStart)/CLOCKS_PER_SEC;
	assert(decoder.fRun002VideoPump.draining && driver.issued==frames && driver.reads==frames
		&& pendingFrames && driver.waits==frames+pendingFrames && driver.sliceBytes);
#ifndef RUN002_VLD_TRANSPORT
	assert(driver.probes==1 && pendingFrames==frames);
#endif
	if (mask==RENKU_N150_CODEC_H264 || mask==RENKU_N150_CODEC_HEVC) assert(reordered);
	assert(shown==frames-1 && dropped==1);
	assert(n150_va_seek(&playback));
	assert(!n150_va_close(&playback,nullptr,[](void*,Output::Bitmap){ return false; }));
	assert(n150_va_close(&playback,nullptr,[](void*,Output::Bitmap){ return true; }));
	assert(n150_va_release_probe(&gate)==VA_STATUS_SUCCESS);
	av_frame_free(&held);
	avcodec_free_context(&ctx);
	assert(!driver.context && driver.allocated==driver.freed);
#ifdef RUN002_VLD_TRANSPORT
	constexpr auto label="renku_iHD mock_ioctl";
#else
	assert(!driver.configs && !driver.bufferCount && !driver.mapped && !driver.image);
	constexpr auto label="synthetic VA";
#endif
	std::sort(elapsed,elapsed+frames);
	printf("PASS %s %s %s VLD=%u slice_bytes=%u reorder_edges=%u displayed=%u "
		"injected_late=%u surfaces=%u/%u reuse=%u worker_us_p50=%lld p95=%lld direct=%u "
		"host_cpu_us=%.0f\n",label,codec,
		ten ? "P010" : "NV12",driver.issued,driver.sliceBytes,reordered,shown,dropped,
		driver.freed,driver.allocated,driver.reuse,(long long)elapsed[7],(long long)elapsed[15],
		driver.reads,cpuUs);
}

static VAStatus stuck(VADriverContextP,VAConfigID) { return VA_STATUS_ERROR_OPERATION_FAILED; }
static void gateControls()
{
	for (unsigned i=0;i<18;++i) {
		Driver driver(VAProfileH264High,false);
		VaDecoder gate;
		AVCodecContext* c=avcodec_alloc_context3(avcodec_find_decoder_by_name("h264"));
		c->hw_device_ctx=av_hwdevice_ctx_alloc(AV_HWDEVICE_TYPE_VAAPI);
		auto* api=reinterpret_cast<AVHWDeviceContext*>(c->hw_device_ctx->data);
		static_cast<AVVAAPIDeviceContext*>(api->hwctx)->display=&driver.display;
		assert(!av_hwdevice_ctx_init(c->hw_device_ctx));
		c->thread_count=1;
		c->coded_width=128;
		c->coded_height=80;
		c->profile=AV_PROFILE_H264_HIGH;
		c->sw_pix_fmt=AV_PIX_FMT_YUV420P;
		AVPixelFormat list[]={AV_PIX_FMT_VAAPI, AV_PIX_FMT_YUV420P, AV_PIX_FMT_NONE};
		auto destroy=driver.va.vaDestroyConfig;
		switch(i) {
		case 0:c->thread_count=0;break;
		case 1:c->opaque=c;break;
		case 2:c->hwaccel_flags|=AV_HWACCEL_FLAG_ALLOW_PROFILE_MISMATCH;break;
		case 3:break;
		case 4:c->profile=AV_PROFILE_H264_HIGH_10;break;
		case 5:c->sw_pix_fmt=AV_PIX_FMT_YUV420P10LE;break;
		case 6:c->sw_pix_fmt=AV_PIX_FMT_YUV422P;break;
		case 7:c->coded_height=0;break;
		case 8:c->coded_width=0;break;
		case 9:c->coded_width=9000;break;
		case 10:c->coded_height=8;break;
		case 11:list[0]=AV_PIX_FMT_NONE;break;
		case 12:list[0]=AV_PIX_FMT_CUDA;break;
		case 13:driver.va.vaDestroyConfig=stuck;break;
		case 14:c->codec_id=AV_CODEC_ID_VP8;break;
		case 15:c->codec_id=AV_CODEC_ID_AV1;break;
		case 16:break;
		case 17:break;
		}
		bool attach=gate.attach(*c,i==3 ? RENKU_N150_CODEC_AV1 : RENKU_N150_CODEC_H264);
		if (i<3) assert(!attach);
		else {
			assert(attach);
			if(i==16) c->hwaccel_flags|=AV_HWACCEL_FLAG_ALLOW_PROFILE_MISMATCH;
			if(i==17) {
#if LIBAVCODEC_VERSION_MAJOR >= 61
				assert(!avcodec_open2(c,c->codec,nullptr));
				c->sw_pix_fmt=AV_PIX_FMT_YUV420P;
#endif
				assert(c->get_format(c,list)==AV_PIX_FMT_VAAPI);
				assert(driver.probes==1);
#if LIBAVCODEC_VERSION_MAJOR >= 61
				assert(c->hw_frames_ctx && driver.allocated==20);
				av_buffer_unref(&c->hw_frames_ctx);
#endif
			}
			assert(c->get_format(c,list)==AV_PIX_FMT_NONE);
			auto count=driver.probes;
			assert(c->get_format(c,list)==AV_PIX_FMT_NONE && driver.probes==count);
			if(i==13) {
				assert(!gate.probe().advertised() && gate.probe().retained==41 && driver.configs==1);
				driver.va.vaDestroyConfig=destroy;
				assert(n150_va_release_probe(&gate)==VA_STATUS_SUCCESS);
				assert(!gate.probe().advertised() && gate.probe().retained==VA_INVALID_ID);
			}
		}
		assert(!driver.configs && !driver.context && !driver.issued && driver.allocated==driver.freed);
		if (i!=17) assert(!driver.allocated);
		avcodec_free_context(&c);
	}
	puts("PASS 18 gate cases: profile, mask, depth, bounds, thread, ownership, config cleanup failure, retries");
}

int main(int argc,char** argv)
{
	assert(avutil_version()==LIBAVUTIL_VERSION_INT && avcodec_version()==LIBAVCODEC_VERSION_INT
		&& avformat_version()==LIBAVFORMAT_VERSION_INT);
	if (argc==1) {
		gateControls();
#ifdef RUN002_VLD_TRANSPORT
		transportControls();
#endif
		return 0;
	}
	assert(argc==4);
	packetCases();
	stream(argv[1],argv[2],!strcmp(argv[3],"10"));
}
