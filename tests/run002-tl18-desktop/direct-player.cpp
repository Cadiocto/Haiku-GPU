// SPDX-License-Identifier: MIT
#define N150_DIRECT_PRODUCER 1
#include "N150DirectSlot.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>
#include <chrono>
#include <new>
#include <va/va.h>

// Exercise the real plugin callback and PID across two normal playback
// turns. The dedicated window test applies the stricter single-open policy.
static unsigned observed=0;
static int64_t workerPid=0;
extern "C" int n150_player_copy_v1(unsigned event,int64_t pid,uint64_t count,uint64_t bytes)
{
	assert(getenv("N150_TEST_OBSERVE") && event==observed%3);
	if (!event) assert(!pid && !count && !bytes);
	else if (event==1) {
		assert(pid>0 && pid!=workerPid && !count && !bytes);
		workerPid=pid;
	} else assert(pid==workerPid && count==8 && bytes==442368);
	++observed;
	return 1;
}
extern "C" bool open_stream(const char*,const char*);
extern "C" void negotiate(bool,bool rewind=false);
extern "C" void checkNoReplay();
extern "C" int64_t frame(void*);
extern "C" void close_stream();
extern "C" void check_v1();
extern "C" void checkCopy(bool);
extern "C" void checkSoftware(const char*,const char*);

enum { B_OK, B_TIMED_OUT, B_LAST_BUFFER_ERROR, B_ERROR };
static int64_t system_time()
{
	if (!getenv("N150_WINDOW")) return 2000000;
	using namespace std::chrono;
	return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count();
}
static unsigned timeline=0,rate=30;
struct Clock {
	int64_t RealTimeFor(int64_t when,int zero) { assert(!zero); return origin+when; }
	int64_t origin=0,maxLate=0;
	unsigned paced=0,late=0;
	static int64_t stamp(unsigned i) { return int64_t(i)*1000000/rate; }
	void seek(unsigned i) { if (getenv("N150_WINDOW")) origin=system_time()+20000-stamp(i); }
	void sample(int64_t due) {
		const int64_t delta=system_time()-due;
		assert(delta>=0);
		++paced;
		if (delta>stamp(1)) ++late;
		if (maxLate<delta) maxLate=delta;
	}
};
struct Buffer {
	std::vector<unsigned char> storage=std::vector<unsigned char>(timeline ? 1920*1080*4:128*80*4);
	unsigned recycled=0;
	void* Data() { return storage.data(); }
	void Recycle() { ++recycled; }
};
using int64=int64_t;
using bigtime_t=int64_t;
using uint32=uint32_t;
using uint8=uint8_t;
using status_t=int;
using std::nothrow;
enum { B_NO_INIT=-1,B_BAD_VALUE=-2,B_NO_MEMORY=-3 };
struct media_header { int64_t start_time; };
void n150ObserveRead(void*,int64,const media_header&) {}
struct media_video_display_info {
	unsigned format=1,bytes_per_row=timeline ? 1920*4:128*4,line_count=timeline ? 1080:80;
};
struct media_raw_video_format { media_video_display_info display; };
struct BAutolock { explicit BAutolock(int) {} };
static unsigned min_c(unsigned a,unsigned b) { return a<b ? a:b; }
static void clear_uncovered(uint8*,media_video_display_info,media_video_display_info) { abort(); }
enum { B_MEDIA_SEEK_CLOSEST_BACKWARD=1 };
struct Track {
	int failRead=0, failedReads=0;
	int64_t last=-1,position=0;
	FILE* trace=nullptr;
	~Track() { if (trace) assert(!fclose(trace)); }
	int64_t CountFrames() const { return timeline?timeline:16; }
	int64_t CurrentFrame() const { return position; }
	int64_t CurrentTime() const { return Clock::stamp(position); }
	status_t FindKeyFrameForFrame(int64_t* index,int flags) const {
		assert(flags==B_MEDIA_SEEK_CLOSEST_BACKWARD && *index>=0);
		*index=timeline ? *index/rate*rate:0;
		return B_OK;
	}
	status_t SeekToFrame(int64_t* index) {
		const bool rewind=getenv("N150_TIMELINE_SOAK") && !*index && position==timeline;
		assert(timeline && (rewind || (*index==rate && position==2*rate)));
		negotiate(true,rewind);
		position=*index;
		last=-1;
		return B_OK;
	}
	status_t ReadFrames(void* data,int64_t* count,media_header* h) {
		assert(*count==1);
		if (failRead) {
			assert(++failedReads==1);
			if (failRead==2) {
				int64_t delay=0;
				assert(n150_player_claim_v2(data,&delay)==n150_direct::Deliver);
			}
			*count=0;
			return n150_direct::streamFailure;
		}
		h->start_time=frame(data);
		assert(h->start_time>last && (position || !h->start_time));
		if (getenv("N150_FRACTIONAL"))
			assert(h->start_time==((position+2*(position>=8))*100100+2)/3);
		if (timeline) {
			assert(position<timeline && llabs(h->start_time-Clock::stamp(position))<=500);
			if (!trace) trace=fopen("decoded.csv","a");
			assert(trace && fprintf(trace,"%lld,%lld\n",(long long)position,(long long)h->start_time)>0);
		}
		last=h->start_time;
		++position;
		return B_OK;
	}
};
struct MediaTrackVideoSupplier {
	Track track;
	Track* fVideoTrack=&track;
	struct Format { struct Union { media_raw_video_format raw_video; } u; } fFormat;
	int64_t fPerformanceTime=0,fCurrentFrame=0;
	uint8* fFitBuffer=nullptr;
	size_t fFitBufferSize=0;
	uint8* fCachedFrame=nullptr;
	size_t fCachedFrameSize=0;
	~MediaTrackVideoSupplier() { delete[] fFitBuffer; assert(!fCachedFrame); }
	int64_t CurrentFrame() const { return fCurrentFrame; }
	status_t SeekToFrame(int64_t* index);
	status_t _SwitchFormat(unsigned,unsigned) { abort(); }
	status_t ReadFrame(void*,bigtime_t*,const media_raw_video_format&,bool&);
};
struct ProxyVideoSupplier {
	MediaTrackVideoSupplier supplier;
	MediaTrackVideoSupplier* fSupplier=&supplier;
	int fSupplierLock=0;
	int64_t fProcessingLatency=0;
	status_t FillBuffer(int64_t,void*,const media_raw_video_format&,bool,bool&);
	unsigned clears=0;
	void DeleteCaches() { assert(supplier.track.failRead && ++clears==1); }
};
#include "supplier.inc"
static int SendBuffer(Buffer*,int,int) { abort(); }
#define ERROR(...) ((void)0)
static void produce(Clock* clock,Buffer* buffer,ProxyVideoSupplier* fSupplier,unsigned playlistFrame,
	int droppedFrames=0) {
	static bool previousDirect=false;
	const int playingDirection=1;
	int err=B_ERROR;
	media_raw_video_format fConnectedFormat;
	struct { int source,destination; } fOutput{};
	bool forceSendingBuffer=false;
	struct Header { int64_t start_time; size_t size_used; };
	Header header{clock->origin ? Clock::stamp(playlistFrame):system_time()+500,buffer->storage.size()};
	const auto due=clock->RealTimeFor(header.start_time,0);
	Header* h=&header;
	// Extract one iteration, including the terminal stream-failure break.
	status_t result=B_OK;
	bool running=true;
	do {
#include "producer.inc"
		assert(!fSupplier->supplier.track.failRead);
		if (!claimed && timeline) fprintf(stderr,"missed direct claim current=%lld wanted=%u drops=%d\n",
			(long long)fSupplier->supplier.CurrentFrame(),playlistFrame,droppedFrames);
		assert(claimed && wasCached && err==B_OK);
		if (clock->origin) clock->sample(due);
	} while (false);
	if (fSupplier->supplier.track.failRead) {
		assert(!running && result==n150_direct::streamFailure && !previousDirect);
	} else assert(running && result==B_OK);
}
static void setup(int profile,bool ten,int count)
{
	FILE* f=fopen("setting","w");
	assert(f && fprintf(f,"%d %d %d\n",profile,int(ten),count)>0 && !fclose(f));
}
#include "timeline.inc"
int main(int argc,char** argv)
{
	if (argc==2 && !strcmp(argv[1],"--producer-failure")) {
		for (int mode:{1,2}) {
			Buffer buffer{};
			memset(buffer.Data(),0xa5,buffer.storage.size());
			const auto before=buffer.storage;
			Clock clock;
			ProxyVideoSupplier supplier;
			supplier.supplier.track.failRead=mode;
			produce(&clock,&buffer,&supplier,0);
			assert(supplier.supplier.track.failedReads==1 && supplier.clears==1);
			assert(!n150_direct::current && !supplier.supplier.CurrentFrame());
			assert(buffer.recycled==1 && before==buffer.storage);
		}
		puts("PASS producer failure before/after claim: one recycle, no send, no advance");
		return 0;
	}
	assert(argc==4);
	if (!strcmp(argv[1],"--cpu")) {
		checkSoftware(argv[2],argv[3]);
		return 0;
	}
	bool ten=atoi(argv[3])==10;
	int profile=!strcmp(argv[2],"h264") ? VAProfileH264High :
		!strcmp(argv[2],"hevc") ? (ten ? VAProfileHEVCMain10 : VAProfileHEVCMain) :
		!strcmp(argv[2],"vp9") ? (ten ? VAProfileVP9Profile2 : VAProfileVP9Profile0) :
		VAProfileAV1Profile0;
	assert(!setenv("RENKU_N150_PRIVATE_VA",getenv("N150_WINDOW")?"auto-direct":"direct",1));
	if (getenv("N150_TIMELINE")) {
		rate=unsigned(atoi(getenv("N150_TIMELINE_FPS")));
		assert(rate==24 || rate==30 || rate==60);
		timeline=unsigned(atoi(getenv("N150_TIMELINE")))*rate;
		assert(timeline>=4*rate && timeline<=60*rate);
		return runTimeline(argv[1]);
	}
	if (getenv("N150_TEST_COPY_CLIP")) {
		const int hd=getenv("N150_COPY_COUNT") ? atoi(getenv("N150_COPY_COUNT")):16;
		assert(hd==16 || hd==128 || hd==2070);
		setup(profile,ten,getenv("N150_COPY_MODE") ? hd:8);
		if (getenv("N150_TEST_COPY_NEGATIVE") || getenv("N150_TEST_COPY_DEPTH")) {
			assert(!open_stream(argv[1],argv[2]));
			return 0;
		}
		assert(open_stream(argv[1],argv[2]));
		if (getenv("N150_TEST_LOST")) checkNoReplay();
		else checkCopy(ten);
		if (getenv("N150_TEST_OBSERVE")) {
			assert(observed==6);
			puts("PASS private AVC copy callback, matched spawned PIDs, 2 clean closes");
		}
		return 0;
	}
	setup(profile,ten,0);
	if (getenv("UNEXPORTED")) {
		assert(!open_stream(argv[1],argv[2]));
		return 0;
	}
	assert(open_stream(argv[1],argv[2]));
	if (getenv("N150_TEST_LOST")) {
		checkNoReplay();
		return 0;
	}
	Buffer buffer{};
	memset(buffer.Data(),0xa5,buffer.storage.size());
	Clock clock;
	negotiate(false);
	assert(frame(buffer.Data())==-2);
	{
		n150_direct::Scope s(buffer.Data(),&clock,system_time(),[](void*){ return system_time(); });
		n150_direct::TrackRead read(buffer.Data(),buffer.Data());
		assert(frame(&clock)==-2 && !s.claimed());
		std::thread t([&]{
			int64_t delay=0;
			assert(!n150_player_claim_v2(buffer.Data(),&delay));
		});
		t.join();
	}
	{
		n150_direct::Scope s(buffer.Data(),&clock,system_time()+200000,[](void*){ return system_time(); });
		n150_direct::TrackRead read(buffer.Data(),buffer.Data());
		assert(frame(buffer.Data())==-2 && s.claimed());
	}
	setup(profile,ten,16);
	// Seek while negotiation holds an unpublished VA surface.
	for (int pass=0;pass<2;++pass) {
		negotiate(true);
		clock.seek(0);
		ProxyVideoSupplier supplier;
		if (pass) supplier.supplier.fFormat.u.raw_video.display.bytes_per_row+=32;
		for (unsigned i=0;i<16;++i) {
			if (getenv("N150_WINDOW") && i==7) {
				const auto before=supplier.supplier.CurrentFrame();
				const auto pause=system_time();
				std::this_thread::sleep_for(std::chrono::milliseconds(80));
				clock.origin+=system_time()-pause;
				assert(supplier.supplier.CurrentFrame()==before);
			}
			produce(&clock,&buffer,&supplier,i);
		}
		assert((supplier.supplier.fFitBuffer!=nullptr)==bool(pass));
		assert(frame(buffer.Data())==-1);
	}
	setup(profile,ten,12);
	negotiate(true);
	clock.seek(4);
	ProxyVideoSupplier rolled;
	for (unsigned i=4;i<16;++i) produce(&clock,&buffer,&rolled,i);
	assert(frame(buffer.Data())==-1 && rolled.supplier.CurrentFrame()==16);
	assert(buffer.recycled==44);
	for (auto b:buffer.storage) assert(b==0xa5);
	close_stream();
	if (clock.origin) {
		assert(clock.paced==44);
		printf("WINDOW_CLOCK simulated_audio_hz=48000 paused=2 seeks=3 paced=%u early=0 over_one_frame=%u max_late_us=%lld\n",
			clock.paced,clock.late,(long long)clock.maxLate);
	}
	if (profile==VAProfileH264High && !getenv("N150_WINDOW")) check_v1();
	if (getenv("N150_FRACTIONAL")) puts("PASS 3003/90000 presentation after reorder + seek");
	printf("DIRECT codec=%s bits=%s seek=3 canceled=1 preroll=4 frames=44 RGB_send=0 VCS=NOT_RUN\n",argv[2],argv[3]);
}
