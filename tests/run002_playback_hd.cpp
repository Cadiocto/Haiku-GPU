// SPDX-License-Identifier: MIT
// The methods in methods.inc are cut from the patched Media Kit and
// MediaPlayer sources. Linux substitutes only the surrounding services.
// Monotonic wakeups are real. No physical panel or audio output is opened.
#include "Run002VideoConvert.h"
#include "Run002VideoPump.h"
#include "Run002PresentWindow.h"
#include "run002_yuv_reference.h"
extern "C" {
#include <libavformat/avformat.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#include <libavutil/timestamp.h>
#include <libswscale/swscale.h>
}
#include <algorithm>
#include <cassert>
#include <chrono>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <thread>
#include <vector>
#include "metadata.inc"

using Clock=std::chrono::steady_clock;
using Us=std::chrono::microseconds;
using status_t=int;
using int32=int32_t;
using uint32=uint32_t;
using int64=int64_t;
using bigtime_t=int64_t;
using addr_t=uintptr_t;
static int64 now() { return std::chrono::duration_cast<Us>(Clock::now().time_since_epoch()).count(); }
static int64 cpu() { return int64(std::clock())*1000000/CLOCKS_PER_SEC; }
static void until(int64 time) { std::this_thread::sleep_until(Clock::time_point(Us(time))); }
constexpr int W=1920,H=1080,bytes=W*H*4;
constexpr unsigned AVPACKET_USER_DATA_TYPE=0x66666176;
constexpr unsigned kBufferCount=3;
#define USE_SWS_FOR_COLOR_SPACE_CONVERSION 1
#define TRACE(...)
#define LOOP(...)
#define PROGRESS(...)
#define ERROR(...)
enum { B_OK, B_ERROR=-100, B_NO_MEMORY, B_BAD_DATA, B_LAST_BUFFER_ERROR, B_WOULD_BLOCK };
enum { B_RGB32=1, B_MEDIA_RAW_VIDEO, B_OFFLINE, B_STARTED, B_STOPPED };

struct media_header {
	int type=0,file_pos=0,orig_size=0;
	int64 start_time=0;
	uint32 user_data_type=0,size_used=0;
	alignas(avpacket_user_data) unsigned char user_data[64]{};
	struct { struct {
		int display_line_width,display_line_count,bytes_per_row,field_gamma,
			field_sequence,field_number,pulldown_number,first_active_line,line_count,
			pixel_width_aspect,pixel_height_aspect;
	} raw_video; } u{};
};
struct media_decode_info {};
struct system_info { int cpu_count=1; };
static void get_system_info(system_info*) {}
static int min_c(int a,int b) { return std::min(a,b); }
static AVPixelFormat colorspace_to_pixfmt(int f) { assert(f==B_RGB32); return AV_PIX_FMT_RGB32; }
static int CalculateBytesPerRowWithColorSpaceAndVideoWidth(int f,int w)
{ assert(f==B_RGB32); return w*4; }
static void ConvertAVCodecContextToVideoAspectWidthAndHeight(AVCodecContext&,int& w,int& h)
{ w=h=1; }

struct AVCodecDecoder {
	AVPacket *fTempPacket=nullptr,*source=av_packet_alloc();
	uint8_t* fChunkBuffer=nullptr;
	size_t fChunkBufferSize=0;
	Run002VideoPump fRun002VideoPump{};
	AVCodecContext* fCodecContext=nullptr;
	AVFormatContext* input=nullptr;
	AVFrame *fRawDecodedPicture=av_frame_alloc(),*fPostProcessedDecodedPicture=av_frame_alloc();
	size_t fDecodedDataSizeInBytes=0;
	bool fConvertedToTarget=false,fCodecInitDone=false;
	int fOutputColorSpace=B_RGB32,fOutputWidth=0,fOutputHeight=0;
	int64 fFrame=0;
	int fDecodedDataBufferOffset=0,fDecodedDataBufferSize=0;
	AVPixelFormat fRun002InputPixelFormat=AV_PIX_FMT_NONE;
	media_header fHeader{};
	SwsContext* fSwsContext=nullptr;
	uint8_t *fDecodedData=nullptr,*fConvertTarget=nullptr;
	bool corrupt=false;
	int64 beforeConvert=0;
	unsigned scaler=0;
	bool _ResetTempPacket();
	status_t _LoadNextChunkIfNeededAndAssignStartTime();
	status_t _CopyChunkToChunkBufferAndAddPadding(const void*,size_t);
	status_t _DecodeNextVideoFrame();
	status_t _HandleNewVideoFrameAndUpdateSystemState();
	void _UpdateMediaHeaderForVideoFrame();
	status_t _DeinterlaceAndColorConvertVideoFrame();
	status_t _DecodeVideo(void*,int64*,media_header*,media_decode_info*);
	status_t SeekedTo(int64,bigtime_t);
	status_t _ProcessFilterGraph(AVFrame*,const AVFrame*,int,int,int) { abort(); }
	SwsContext* _CreateSwsContext(int,int,AVPixelFormat);
	status_t _ScaleFrameThreaded(int,int);
	status_t GetNextChunk(const void** data,size_t* n,media_header* h)
	{
		for (;;) {
			av_packet_unref(source);
			int rc=av_read_frame(input,source);
			if (rc==AVERROR_EOF) return B_LAST_BUFFER_ERROR;
			if (rc<0) return B_ERROR;
			if (source->stream_index==0) break;
		}
		av_packet_rescale_ts(source,input->streams[0]->time_base,fCodecContext->pkt_timebase);
		if (corrupt) {
			assert(source->pts==0 && (source->flags&AV_PKT_FLAG_KEY));
			assert(!av_packet_make_writable(source));
			memset(source->data,0,source->size);
			corrupt=false;
		}
		*data=source->data;
		*n=source->size;
		h->user_data_type=AVPACKET_USER_DATA_TYPE;
		auto* a=reinterpret_cast<avpacket_user_data*>(h->user_data);
		a->pts=source->pts;
		a->dts=source->dts;
		a->stream_index=source->stream_index;
		a->flags=source->flags;
		a->duration=source->duration;
		a->pos=source->pos;
		return B_OK;
	}
	explicit AVCodecDecoder(const std::string& path)
	{
		assert(avformat_open_input(&input,path.c_str(),nullptr,nullptr)==0 && input->nb_streams==2);
		const auto* s=input->streams[0];
		assert(s->time_base.num==1 && s->time_base.den==1000);
		const AVCodec* codec=avcodec_find_decoder(s->codecpar->codec_id);
		fCodecContext=avcodec_alloc_context3(codec);
		assert(codec && fCodecContext && !avcodec_parameters_to_context(fCodecContext,s->codecpar));
		fCodecContext->thread_count=1;
		fCodecContext->pkt_timebase={1,1000000};
		fCodecContext->err_recognition=AV_EF_EXPLODE;
		assert(!avcodec_open2(fCodecContext,codec,nullptr) && _ResetTempPacket());
		fCodecInitDone=true;
	}
	void seek(int frame,int64 pts)
	{
		assert(av_seek_frame(input,0,pts/1000,AVSEEK_FLAG_BACKWARD)==0);
		assert(SeekedTo(frame,pts)==B_OK && !fRun002VideoPump.draining && !fTempPacket->size
			&& !fDecodedDataSizeInBytes && !fChunkBuffer);
	}
	~AVCodecDecoder()
	{
		sws_freeContext(fSwsContext);
		av_frame_free(&fRawDecodedPicture);
		av_frame_free(&fPostProcessedDecodedPicture);
		av_packet_free(&source);
		av_packet_free(&fTempPacket);
		free(fChunkBuffer);
		free(fDecodedData);
		avcodec_free_context(&fCodecContext);
		avformat_close_input(&input);
	}
};

struct BTimeSource {
	int ID() const { return 7; }
	int64 Now() const { return now(); }
};
struct BBitmap {
	uint8_t* pixels=nullptr;
	BBitmap() { assert(!posix_memalign(reinterpret_cast<void**>(&pixels),64,bytes+64)); }
	~BBitmap() { free(pixels); }
	uint8_t* Bits() { return pixels; }
	int BitsLength() const { return bytes; }
};
struct BBuffer {
	struct HeaderData { int64 start_time=0; int time_source=7,data_offset=0; } h;
	int id=0;
	uint8_t* pixels=nullptr;
	bool held=false;
	unsigned claims=0,releases=0;
	void claim() { assert(!held); ++claims; held=true; }
	void Recycle() { assert(held); ++releases; held=false; }
	HeaderData* Header() { return &h; }
	int ID() const { return id; }
	void* Data() const { return pixels; }
	size_t SizeUsed() const { return bytes; }
	size_t SizeAvailable() const { return bytes; }
};
struct BBufferGroup {
	status_t RequestBuffer(BBuffer* b,int64 timeout)
	{
		assert(timeout==0);
		if (b->held) return B_ERROR;
		b->claim();
		return B_OK;
	}
};
struct media_timed_event {
	int64 event_time;
	int type;
	void* pointer;
	int cleanup,data=0;
	int64 bigdata=0;
	media_timed_event(int64 t,int ty,void* p=nullptr,int c=0)
		: event_time(t),type(ty),pointer(p),cleanup(c) {}
};
struct BTimedEventQueue {
	enum { B_HANDLE_BUFFER, B_START, B_STOP, B_WARP, B_SEEK, B_RECYCLE_BUFFER, B_ALWAYS };
	std::vector<media_timed_event> events;
	status_t AddEvent(media_timed_event e)
	{
		assert(events.empty() && e.cleanup==B_RECYCLE_BUFFER);
		events.push_back(e);
		return B_OK;
	}
	void FlushEvents(int64,int dir,bool all,int type)
	{
		assert(dir==B_ALWAYS && all && type==B_HANDLE_BUFFER);
		for (auto& e:events) static_cast<BBuffer*>(e.pointer)->Recycle();
		events.clear();
	}
};
struct VideoConsumer {
	struct Target {
		BBitmap* current=nullptr;
		int64 time=0;
		void SetBitmap(BBitmap* p) { current=p; time=now(); }
	} target,*fTarget=&target;
	struct Manager {
		unsigned drops=0;
		int LockWithTimeout(int64 t) { assert(t==0); return B_OK; }
		void Unlock() {}
		void FrameDropped() { ++drops; }
	} manager,*fManager=&manager;
	struct TargetLock { void Lock() {} void Unlock() {} } fTargetLock;
	bool fConnectionActive=true,fGroupSent=false;
	int fLastBufferIndex=-1;
	int64 fLastPresentedTime=-1,fPerformanceTimeBase=0;
	BBuffer* fDisplayedBuffer=nullptr;
	BTimeSource clock;
	BBufferGroup group,*fBuffers=&group;
	BBitmap pixels[kBufferCount],unaligned;
	BBuffer pool[kBufferCount],foreign;
	BBitmap* fBitmap[kBufferCount]{};
	BBuffer* fBufferMap[kBufferCount]{};
	BTimedEventQueue queue;
	BTimedEventQueue* EventQueue() { return &queue; }
	int64 EventLatency() const { return 500; }
	int64 SchedulingLatency() const { return 8000; }
	BTimeSource* TimeSource() { return &clock; }
	int RunMode() const { return 0; }
	int RunState() const { return B_STARTED; }
	VideoConsumer()
	{
		for (unsigned i=0;i<kBufferCount;++i) {
			fBitmap[i]=&pixels[i];
			fBufferMap[i]=&pool[i];
			pool[i].id=i+1;
			pool[i].pixels=pixels[i].Bits();
		}
		foreign.pixels=unaligned.Bits()+32;
	}
	void BufferReceived(BBuffer*);
	void HandleEvent(const media_timed_event*,bigtime_t,bool);
	void _SetPerformanceTimeBase(bigtime_t);
	bool _QueueBuffer(BBuffer*,int32);
	void _DropBuffer(BBuffer*);
	void _HandleBuffer(BBuffer*,int32);
	void _UnsetTargetBuffer();
	void control(int type,int64 time)
	{
		media_timed_event e(time,type);
		e.bigdata=time;
		HandleEvent(&e,0,false);
		assert(queue.events.empty() && !fDisplayedBuffer && !target.current);
		for (const auto& b:pool) assert(!b.held && b.claims==b.releases);
		assert(!foreign.held && foreign.claims==foreign.releases);
	}
	BBuffer& next(bool shared)
	{
		auto& b=shared ? pool[(fLastBufferIndex+1)%kBufferCount] : foreign;
		assert(!b.held);
		return b;
	}
	int64 dispatch(int64 due,bool stall,int64& elapsed)
	{
		const auto before=manager.drops;
		assert(queue.events.size()==1);
		const auto event=queue.events.front();
		queue.events.clear();
		assert(event.event_time-EventLatency()-SchedulingLatency()==due);
		until(due+(stall ? 26000 : 0));
		const int64 started=now();
		HandleEvent(&event,started-due,false);
		elapsed=now()-started;
		assert(queue.events.empty());
		if (manager.drops!=before) {
			assert(manager.drops==before+1);
			return -1;
		}
		assert(!stall && fLastPresentedTime==due && fDisplayedBuffer && target.current);
		return target.time;
	}
};

// Instrument the method boundaries without changing the extracted bodies.
#define Run002EnsureCpuFrame(...) (beforeConvert=now(), ::Run002EnsureCpuFrame(__VA_ARGS__))
#define sws_scale(...) (++scaler, ::sws_scale(__VA_ARGS__))
#define sws_scale_frame(...) (++scaler, ::sws_scale_frame(__VA_ARGS__))
#include "methods.inc"
#undef sws_scale_frame
#undef sws_scale
#undef Run002EnsureCpuFrame

// Compare content at 48 distributed 2x2 groups. This intentionally stays
// outside the decode / conversion timing windows and never writes raw files.
static uint32 sample(const AVFrame& frame,const uint8_t* bgra,bool ten)
{
	assert(frame.width==W && frame.height==H && !frame.hw_frames_ctx);
	assert(frame.format==(ten ? AV_PIX_FMT_YUV420P10LE : AV_PIX_FMT_YUV420P));
	assert(frame.colorspace==AVCOL_SPC_BT709 && frame.color_range==AVCOL_RANGE_MPEG);
	const unsigned n=ten ? 2 : 1;
	uint32 hash=2166136261u;
	for (unsigned i=0;i<48;++i) {
		const int x=i*347%(W/2)*2,y=i*173%(H/2)*2;
		uint8_t block[12];
		for (int j=0;j<2;++j) {
			memcpy(block+2*j*n,frame.data[0]+(y+j)*frame.linesize[0]+x*n,2*n);
			memcpy(block+(4+j)*n,frame.data[1+j]+y/2*frame.linesize[1+j]+x/2*n,n);
		}
		auto* p=bgra+(y*W+x)*4;
		checkBgra(block,ten,true,2,2,p,W*4);
		for (unsigned j=0;j<8;++j) hash=(hash^p[j])*16777619u;
	}
	return hash;
}

// Decode and index the real PCM first. This tests container timestamps and
// sample continuity. The later clock is a projection, never a sound card.
struct Audio {
	struct Block { int64 pts,first,count; };
	std::vector<Block> blocks;
	explicit Audio(const std::string& path)
	{
		AVFormatContext* input=nullptr;
		assert(!avformat_open_input(&input,path.c_str(),nullptr,nullptr) && input->nb_streams==2);
		const auto* s=input->streams[1];
		assert(s->codecpar->codec_id==AV_CODEC_ID_PCM_S16LE && s->codecpar->sample_rate==48000);
		const auto* codec=avcodec_find_decoder(s->codecpar->codec_id);
		auto* ctx=avcodec_alloc_context3(codec);
		assert(ctx && !avcodec_parameters_to_context(ctx,s->codecpar));
		ctx->thread_count=1;
		ctx->pkt_timebase=s->time_base;
		assert(!avcodec_open2(ctx,codec,nullptr));
		auto* pkt=av_packet_alloc();
		auto* out=av_frame_alloc();
		int64 samples=0;
		int rc;
		while ((rc=av_read_frame(input,pkt))==0) {
			if (pkt->stream_index==1) {
				assert(!avcodec_send_packet(ctx,pkt) && !avcodec_receive_frame(ctx,out));
				assert(out->pts==pkt->pts && out->sample_rate==48000 && out->nb_samples>0);
				assert(out->ch_layout.nb_channels==1 && out->nb_samples*2==pkt->size);
				const auto pts=av_rescale_q(out->pts,s->time_base,AVRational{1,1000000});
				assert(std::abs(pts-av_rescale(samples,1000000,48000))<=500);
				blocks.push_back({pts,samples,out->nb_samples});
				samples+=out->nb_samples;
				av_frame_unref(out);
			}
			av_packet_unref(pkt);
		}
		assert(rc==AVERROR_EOF && samples==387200);
		av_frame_free(&out);
		av_packet_free(&pkt);
		avcodec_free_context(&ctx);
		avformat_close_input(&input);
	}
	int64 nearest(int64 pts) const
	{
		// Project an ideal 48 kHz sample onto its decoded packet's PTS.
		auto index=av_rescale(pts,48000,1000000);
		for (auto& b:blocks) if (index>=b.first && index<b.first+b.count)
			return b.pts+av_rescale(index-b.first,1000000,48000);
		abort();
	}
};

using Event=BTimedEventQueue;
static void play(VideoConsumer& consumer,const std::string& dir,const char* name,FILE* log,bool brief)
{
	const std::string stem=dir+"/"+name;
	const bool ten=strstr(name,"_10")!=nullptr;
	FILE* csv=fopen((stem+".csv").c_str(),"r");
	assert(csv);
	std::vector<int64> pts;
	int t;
	char flags[12];
	while (fscanf(csv,"%d,%11s",&t,flags)==2) pts.push_back(int64(t)*1000);
	assert(feof(csv) && pts.size()==240);
	fclose(csv);
	std::sort(pts.begin(),pts.end());
	assert(pts[0]==0 && pts[90]==3000000 && pts[120]-pts[119]==100000);
	const Audio audio(stem+".mkv");
	AVCodecDecoder decoder(stem+".mkv");
	auto& d=decoder;
	std::vector<uint32> hashes(pts.size());
	// Corrupt the first actual compressed packet in memory. An invalid
	// packet may be discarded, but its timestamp must never be published.
	d.corrupt=true;
	media_header header{};
	int64 count=0;
	av_log_set_level(AV_LOG_QUIET);
	const int error=d._DecodeVideo(consumer.foreign.pixels,&count,&header,nullptr);
	av_log_set_level(AV_LOG_ERROR);
	assert(!d.corrupt && !d.fDecodedDataSizeInBytes && !d.fConvertTarget);
	assert(error==B_OK && count==1 && header.start_time==pts[30]);
	assert(d.fRawDecodedPicture->flags&AV_FRAME_FLAG_KEY);
	const uint32 recovered=sample(*d.fRawDecodedPicture,consumer.foreign.pixels,ten);
	printf("CORRUPT %s resumed_pts=%lld key=1 sample=%u pcm_samples=387200\n",
		name,(long long)header.start_time,recovered);
	for (int round=0;round<3;++round) {
		const int first=round==1 ? 90 : 0;
		const int last=brief ? first+4 : int(pts.size());
		// A pending pre-seek lease must not survive the discontinuity.
		auto& stale=consumer.foreign;
		stale.claim();
		stale.h.start_time=now()+300000;
		consumer.BufferReceived(&stale);
		assert(consumer.queue.events.size()==1);
		consumer.control(Event::B_SEEK,now());
		d.seek(first,pts[first]);
		int64 base=now()+50000-pts[first];
		consumer.control(Event::B_START,base+pts[first]);
		unsigned seen=0,stalls=0;
		const unsigned previousDrops=consumer.manager.drops;
		for (int i=first;i<last;++i) {
			const bool shared=round!=1;
			const bool stall=round==1 && i==first+(brief ? 2 : 45);
			auto& b=consumer.next(shared);
			const auto start=now(),cpuStart=cpu();
			if (i==first) assert(d._DecodeNextVideoFrame()==B_OK); // cache during negotiation
			count=0;
			const auto result=d._DecodeVideo(b.pixels,&count,&header,nullptr);
			const auto done=now(),cost=cpu()-cpuStart;
			if (result!=B_OK || header.start_time!=pts[i])
				fprintf(stderr,"mismatch %s round=%d i=%d rc=%d pts=%lld expected=%lld\n",
					name,round,i,result,(long long)header.start_time,(long long)pts[i]);
			assert(result==B_OK && count==1 && header.start_time==pts[i]);
			assert(header.size_used==bytes && header.u.raw_video.field_sequence==i);
			assert(d.fConvertedToTarget==(shared && i!=first) && !d.fDecodedDataSizeInBytes);
			assert(!d.scaler && d.beforeConvert>=start && d.beforeConvert<=done);
			b.claim();
			b.h.start_time=base+header.start_time;
			consumer.BufferReceived(&b);
			int64 paused=0;
			if (!round && i==(brief ? 1 : 45)) {
				const auto at=now();
				consumer.control(Event::B_STOP,at);
				std::this_thread::sleep_for(Us(120000));
				paused=now()-at;
				base+=paused;
				consumer.control(Event::B_START,base+header.start_time);
				b.claim();
				b.h.start_time=base+header.start_time;
				consumer.BufferReceived(&b);
			}
			const int64 due=b.h.start_time;
			int64 eventUs;
			const int64 shown=consumer.dispatch(due,stall,eventUs);
			const int64 finish=now();
			const uint32 hash=sample(*d.fRawDecodedPicture,b.pixels,ten);
			if (i==30) assert(hash==recovered);
			if (!round || brief) hashes[i]=hash;
			else assert(hash==hashes[i]);
			if (shown>=0) {
				assert(shown>=due);
				assert(sample(*d.fRawDecodedPicture,consumer.target.current->Bits(),ten)==hash);
				++seen;
			}
			if (stall) { assert(shown<0); ++stalls; }
			const auto audioUs=audio.nearest(header.start_time);
			fprintf(log,"%s,%d,%d,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%u,%u,%d,%d,%d\n",
				name,round,i,(long long)pts[i],(long long)audioUs,(long long)due,(long long)shown,
				(long long)finish,(long long)(d.beforeConvert-start),(long long)(done-d.beforeConvert),
				(long long)cost,(long long)eventUs,(long long)paused,hash,consumer.manager.drops-previousDrops,
				int(shared),int(stall),int(d.fConvertedToTarget));
		}
		if (!brief) {
			assert(d._DecodeVideo(consumer.foreign.pixels,&count,&header,nullptr)==B_LAST_BUFFER_ERROR);
			assert(d.fRun002VideoPump.draining && !d.fDecodedDataSizeInBytes);
		}
		consumer.control(Event::B_STOP,now());
		const auto drops=consumer.manager.drops-previousDrops;
		assert(seen+drops==unsigned(last-first));
		printf("PLAY %s round=%d first=%d frames=%d shown_in_ram=%u late=%u injected=%u scaler=%u\n",
			name,round,first,last-first,seen,drops,stalls,d.scaler);
		fflush(log);
		fflush(stdout);
	}
}

// A matrix and range can be signaled independently of the transfer and
// primaries. Reconvert the *same* real frame after clearing only those two
// fields. Compare central pixels of broad flat patches to avoid edges.
static void matrixProbe(const std::string& path,bool requireMatch)
{
	AVCodecDecoder d(path);
	assert(d._DecodeNextVideoFrame()==B_OK && !d.scaler);
	auto& f=*d.fRawDecodedPicture;
	assert(f.colorspace==AVCOL_SPC_BT709 && f.color_range==AVCOL_RANGE_MPEG);
	std::vector<uint8_t> reference(d.fDecodedData,d.fDecodedData+bytes);
	f.color_primaries=AVCOL_PRI_UNSPECIFIED;
	f.color_trc=AVCOL_TRC_UNSPECIFIED;
	assert(d._DeinterlaceAndColorConvertVideoFrame()==B_OK);
	int delta=0,changed=0;
	for (unsigned y=128;y<600;y+=40) for (unsigned x=80;x<1920;x+=160)
		for (unsigned c=0;c<3;++c) {
			const auto i=(y*W+x)*4+c;
			const int error=std::abs(int(reference[i])-int(d.fDecodedData[i]));
			delta=std::max(delta,error);
			changed+=error>3;
		}
	int *src=nullptr,*dst=nullptr,srcRange=0,dstRange=0,brightness=0,contrast=0,saturation=0;
	assert(!sws_getColorspaceDetails(d.fSwsContext,&src,&srcRange,&dst,&dstRange,
		&brightness,&contrast,&saturation));
	printf("MATRIX bits=%d swscale_calls=%u channel_max=%d over_3=%d/432 "
		"context_coeff=%d expected_coeff=%d\n",f.format==AV_PIX_FMT_YUV420P ? 8 : 10,
		d.scaler,delta,changed,src[0],sws_getCoefficients(SWS_CS_ITU709)[0]);
	if (requireMatch) assert(!changed && !delta && !d.scaler);
	auto fallback=[&] {
		assert(n150_media::convertVideoBgra(&f,d.fDecodedData,bytes,W*4)
			==n150_media::Conversion::UseScaler);
	};
	f.color_trc=AVCOL_TRC_SMPTE2084; fallback();
	f.color_trc=AVCOL_TRC_ARIB_STD_B67; fallback();
	f.color_trc=AVCOL_TRC_UNSPECIFIED;
	f.color_primaries=AVCOL_PRI_BT2020; fallback();
	f.color_primaries=AVCOL_PRI_UNSPECIFIED;
	f.colorspace=AVCOL_SPC_UNSPECIFIED; fallback();
	f.colorspace=AVCOL_SPC_BT709;
	f.color_range=AVCOL_RANGE_UNSPECIFIED; fallback();
}

int main(int argc,char** argv)
{
	assert(argc==4);
	setvbuf(stdout,nullptr,_IOLBF,0);
	if (!strcmp(argv[3],"matrix")) {
		for (auto* name:{"h264_8","hevc_10"}) matrixProbe(std::string(argv[1])+"/"+name+".mkv",false);
		return 0;
	}
	for (auto* name:{"h264_8","hevc_10"}) matrixProbe(std::string(argv[1])+"/"+name+".mkv",true);
	const bool brief=!strcmp(argv[3],"smoke");
	assert(brief || !strcmp(argv[3],"realtime"));
	auto* log=fopen(argv[2],"wx");
	assert(log);
	fputs("codec,round,frame,pts_us,pcm_us,due_us,shown_us,finish_us,decode_us,convert_us,cpu_us,"
		"consumer_us,pause_us,rgb_sample,drops,shared,stall,direct\n",log);
	VideoConsumer consumer;
	for (auto* name:{"h264_8","hevc_10","vp9_8","av1_10","hevc_8","vp9_10","av1_8"})
		play(consumer,argv[1],name,log,brief);
	assert(!ferror(log) && !fclose(log));
	printf("PASS mode=%s tracks=7 switches=6 actual=host_cpu_and_monotonic_clock "
		"audio_clock=projected display=NOT_RUN sound=NOT_RUN VCS=NOT_RUN\n",argv[3]);
}
