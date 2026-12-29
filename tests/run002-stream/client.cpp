// SPDX-License-Identifier: MIT
#include "Run002StreamClient.h"
#include "Run002Vaapi.h"
#include "Run002VideoPump.h"
#include "Run002VaWorker.h"
#include <va/va_backend.h>
extern "C" {
#include <libavformat/avformat.h>
int n150_va_decode_stream_v1();
}
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#define TRACE(...) ((void)0)
constexpr unsigned w=128,h=80;
#include "run002_va_transport.inc"
using int64=int64_t;
using bigtime_t=int64_t;
constexpr int B_NO_INIT=-42;
struct media_decode_info {};
struct media_format { int prime; };
struct FakeGraph {};
static void avfilter_graph_free(FakeGraph** graph) { *graph=nullptr; }
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#include "harness.inc"
#pragma GCC diagnostic pop

// The negotiated picture and any delayed filter output must never reach
// Decode after a failed seek, failed stop or unsuccessful format negotiation.
static FakeGraph delayed;
static void cachedPicture(AVCodecDecoder& d)
{
	d.fCodecInitDone=true;
	d.fDecodedDataSizeInBytes=1024;
	d.fFilterGraph=&delayed;
	d.fFilterFrame=av_frame_alloc();
	assert(d.fFilterFrame);
}
static void checkDiscard(AVCodecDecoder& d,bool ready)
{
	assert(!d.fDecodedDataSizeInBytes && !d.fFilterGraph && !d.fFilterFrame);
	assert(d.fCodecInitDone==ready);
	if (!ready) assert(d.Decode(nullptr,nullptr,nullptr,nullptr)==B_NO_INIT);
}

extern "C" int __wrap_av_hwdevice_ctx_create(AVBufferRef** out,AVHWDeviceType type,
	const char* name,AVDictionary*,int)
{
	assert(type==AV_HWDEVICE_TYPE_VAAPI && !strcmp(name,"/dev/misc/n150_render"));
	if (!TransportDriver::endpoint) return AVERROR(ENODEV);
	*out=av_hwdevice_ctx_alloc(type);
	assert(*out);
	auto* api=reinterpret_cast<AVHWDeviceContext*>((*out)->data);
	static_cast<AVVAAPIDeviceContext*>(api->hwctx)->display=&TransportDriver::endpoint->display;
	return av_hwdevice_ctx_init(*out);
}

// A negative decode must not pass because a worker died from a signal.
static int workerExit=-1;
static bool expectTimeout=false,reaped=false;
static unsigned interrupted=0;
extern "C" pid_t __real_waitpid(pid_t,int*,int);
extern "C" pid_t __wrap_waitpid(pid_t pid,int* status,int flags)
{
	if (expectTimeout && (flags&WNOHANG) && interrupted<200) {
		++interrupted;
		errno=EINTR;
		return -1;
	}
	const pid_t rc=__real_waitpid(pid,status,flags);
	if (rc>0 && pid==rc && status) {
		if (expectTimeout) {
			assert(!reaped && WIFSIGNALED(*status) && WTERMSIG(*status)==SIGKILL);
			reaped=true;
			return rc;
		}
		assert(WIFEXITED(*status));
		workerExit=WEXITSTATUS(*status);
	}
	return rc;
}

static int child()
{
	FILE* input=fopen("setting","r");
	int profile,ten,damaged;
	assert(input && fscanf(input,"%d%d%d",&profile,&ten,&damaged)==3 && !fclose(input));
	if (profile==-2) {
		// Hung child never consumes the request or acknowledges Close.
		// A failed test cannot leave an unbounded orphan.
		alarm(12);
		pause();
		return 3;
	}
	if (profile<0) return n150_va_decode_stream_v1();
	TransportDriver driver(VAProfile(profile),ten);
	int status=n150_va_decode_stream_v1();
	assert(!driver.context && driver.freed==driver.allocated);
	if (damaged) {
		assert(!driver.issued && !driver.reads && !driver.waits);
	} else if (!status) {
		assert(driver.issued==16 && driver.reads==16 && driver.waits>=16);
		printf("child=%d VLD=%u reads=%u waits=%u synthetic=1\n",
			int(getpid()),driver.issued,driver.reads,driver.waits);
	}
	return status;
}
static void setup(int profile,bool ten,bool damaged=false)
{
	FILE* f=fopen("setting","w");
	assert(f && fprintf(f,"%d %d %d\n",profile,int(ten),int(damaged))>0 && !fclose(f));
}

int main(int argc,char** argv)
{
	if (argc==2 && !strcmp(argv[1],"--decode")) return child();
	assert(argc==4);
	if (!strcmp(argv[2],"h264")) {
		transportControls();
#ifdef RUN002_LIVE_READER
		assert(!setenv("RENKU_N150_PRIVATE_VA","1",1));
		checkReader();
#endif
	}
	bool ten=atoi(argv[3])==10;
	int profile=!strcmp(argv[2],"h264") ? VAProfileH264High :
		!strcmp(argv[2],"hevc") ? (ten ? VAProfileHEVCMain10 : VAProfileHEVCMain) :
		!strcmp(argv[2],"vp9") ? (ten ? VAProfileVP9Profile2 : VAProfileVP9Profile0) :
		VAProfileAV1Profile0;
	AVCodecDecoder d;
	assert(avformat_open_input(&d.input,argv[1],nullptr,nullptr)==0);
	assert(!avformat_find_stream_info(d.input,nullptr) && d.input->nb_streams==1);
	d.fCodec=d.fContextCodec=avcodec_find_decoder_by_name(argv[2]);
	d.fCodecContext=avcodec_alloc_context3(d.fCodec);
	assert(!avcodec_parameters_to_context(d.fCodecContext,d.input->streams[0]->codecpar));
	d.fCodecContext->pkt_timebase={1,1000000};
	assert(!setenv("RENKU_N150_PRIVATE_VA","1",1));
	if (profile==VAProfileH264High) {
		setup(-2,false);
		expectTimeout=true;
		assert(d._OpenVideoCodec()==B_ERROR && !d.fRun002Stream.active());
		assert(interrupted==200 && reaped);
		expectTimeout=false;
		puts("TIMEOUT stalled=1 interrupted=200 reaped=1");
	}
	setup(-1,false);
	assert(d._OpenVideoCodec()==B_ERROR && !d.fRun002Stream.active());
	setup(profile,ten);
	assert(d._OpenVideoCodec()==B_OK && !avcodec_is_open(d.fCodecContext));
	assert(d.fRun002Stream.active());
	for (int pass=0;pass<2;++pass) {
		if (pass) {
			assert(!av_seek_frame(d.input,0,0,AVSEEK_FLAG_BACKWARD));
			cachedPicture(d);
			assert(d.fRun002Stream.frames()==16 && d.SeekedTo(0,0)==B_OK);
			checkDiscard(d,true);
			assert(!d.fChunkBuffer && !d.fChunkBufferSize && !d.fTempPacket->data);
		} else assert(d._ResetTempPacket());
		int64_t last=-1;
		for (unsigned i=0;i<16;++i) {
			assert(d._DecodeNextVideoFrame()==B_OK);
			const auto& f=*d.fRawDecodedPicture;
			assert(f.width==int(w) && f.height==int(h));
			assert(f.format==(ten ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12));
			assert(f.colorspace==AVCOL_SPC_BT709 && f.color_range==AVCOL_RANGE_MPEG);
			assert(f.color_primaries==AVCOL_PRI_BT709 && f.color_trc==AVCOL_TRC_BT709);
			assert(f.pts==f.best_effort_timestamp && f.pts>last && (i || !f.pts));
			assert(!f.hw_frames_ctx && f.buf[0] && f.data[0] && f.data[1]);
			assert(f.data[1][ten]==128);
			last=f.pts;
		}
		assert(d._DecodeNextVideoFrame()==B_LAST_BUFFER_ERROR);
	}
	assert(d.fRun002Stream.frames()==16);
	assert(d.fRun002Stream.downloaded()==16*w*h*3/2*(ten?2:1));
	setup(-1,false);
	cachedPicture(d);
	assert(d.SeekedTo(5,150000)==B_ERROR && !d.fRun002Stream.active());
	checkDiscard(d,false);
	assert(d.fRun002Stream.stop());
	setup(profile,ten,true);
	workerExit=-1;
	assert(d._OpenVideoCodec()==B_OK);
	uint8_t garbage[99]{};
	AVPacket bad{};
	bad.data=garbage;
	bad.size=sizeof(garbage);
	bad.flags=AV_PKT_FLAG_KEY;
	int result=d.fRun002Stream.sendPacket(&bad);
	if (result==0) result=d.fRun002Stream.receive(d.fRawDecodedPicture);
	assert(result<0 && !d.fRun002Stream.frames());
	const bool closed=d.fRun002Stream.stop();
	assert((result==AVERROR(EAGAIN) && closed && workerExit==0)
		|| (result==AVERROR(EIO) && !closed && workerExit==1));
	printf("DAMAGED output=0 exit=%d close=%d result=%d\n",workerExit,int(closed),result);
	if (profile==VAProfileH264High) {
		assert(d._OpenVideoCodec()==B_OK);
		cachedPicture(d);
		// Reject an invalid local packet before submitting it. The broken
		// connection cannot acknowledge Close at renegotiation.
		bad.flags=AV_PKT_FLAG_CORRUPT;
		assert(d.fRun002Stream.sendPacket(&bad)==AVERROR(EIO));
		media_format fmt{B_OK};
		assert(d.NegotiateOutputFormat(&fmt)==B_ERROR && !d.fRun002Stream.active());
		checkDiscard(d,false);
		// A real AVCodecContext owns extradata in this host fixture.
		// Free it here before testing the Media Kit allocator shim.
		avcodec_free_context(&d.fCodecContext);
		fmt.prime=B_ERROR;
		assert(d.NegotiateOutputFormat(&fmt)==B_ERROR);
		checkDiscard(d,false);
		fmt.prime=B_OK;
		assert(d.NegotiateOutputFormat(&fmt)==B_OK);
		checkDiscard(d,true);
		puts("PASS Media Kit failed seek, stop, prime, successful renegotiation, stale output=0");
	}
	printf("PASS parent=%d codec=%s bits=%s seek=1 frames=32 missing=reject damaged=no_output VCS=NOT_RUN\n",
		int(getpid()),argv[2],argv[3]);
}

// posix_spawn deliberately clears the environment. This sandbox does
// not permit the ptrace access needed by LeakSanitizer in the child.
extern "C" const char* __asan_default_options() { return "detect_leaks=0"; }
