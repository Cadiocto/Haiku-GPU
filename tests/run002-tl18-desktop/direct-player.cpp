// SPDX-License-Identifier: MIT
#define N150_DIRECT_PRODUCER 1
#include "N150DirectSlot.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <new>
#include <va/va.h>

extern "C" bool open_stream(const char*,const char*);
extern "C" void negotiate(bool);
extern "C" int64_t frame(void*);
extern "C" void close_stream();
extern "C" void check_v1();
extern "C" void checkSoftware(const char*,const char*);

enum { B_OK, B_TIMED_OUT, B_LAST_BUFFER_ERROR, B_ERROR };
static int64_t system_time() { return 2000000; }
struct Clock {
	int64_t RealTimeFor(int64_t when,int zero) { assert(!zero); return when; }
};
struct Buffer {
	unsigned char storage[128*80*4]{};
	unsigned recycled=0;
	void* Data() { return storage; }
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
struct media_video_display_info {
	unsigned format=1,bytes_per_row=128*4,line_count=80;
};
struct media_raw_video_format { media_video_display_info display; };
struct BAutolock { explicit BAutolock(int) {} };
static unsigned min_c(unsigned a,unsigned b) { return a<b ? a:b; }
static void clear_uncovered(uint8*,media_video_display_info,media_video_display_info) { abort(); }
struct Track {
	int64_t last=-1,position=0;
	int64_t CountFrames() const { return 16; }
	int64_t CurrentFrame() const { return position; }
	status_t ReadFrames(void* data,int64_t* count,media_header* h) {
		assert(*count==1);
		h->start_time=frame(data);
		assert(h->start_time>last && (position || !h->start_time));
		if (getenv("N150_FRACTIONAL"))
			assert(h->start_time==((position+2*(position>=8))*100100+2)/3);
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
	status_t SeekToFrame(int64_t* index) {
		assert(!fCurrentFrame && *index==4);
		*index=0;
		return B_OK;
	}
	status_t _SwitchFormat(unsigned,unsigned) { abort(); }
	status_t ReadFrame(void*,bigtime_t*,const media_raw_video_format&,bool&);
};
struct ProxyVideoSupplier {
	MediaTrackVideoSupplier supplier;
	MediaTrackVideoSupplier* fSupplier=&supplier;
	int fSupplierLock=0;
	int64_t fProcessingLatency=0;
	status_t FillBuffer(int64_t,void*,const media_raw_video_format&,bool,bool&);
	void DeleteCaches() { abort(); }
};
#include "supplier.inc"
static int SendBuffer(Buffer*,int,int) { abort(); }
#define ERROR(...) ((void)0)
static void produce(Clock* clock,Buffer* buffer,ProxyVideoSupplier* fSupplier,unsigned playlistFrame) {
	int err=B_ERROR;
	media_raw_video_format fConnectedFormat;
	struct { int source,destination; } fOutput{};
	bool forceSendingBuffer=false;
	struct Header { int64_t start_time; size_t size_used; };
	Header header{system_time()+500,sizeof(buffer->storage)};
	Header* h=&header;
#include "producer.inc"
	assert(claimed && wasCached && err==B_OK);
}
static void setup(int profile,bool ten,int count)
{
	FILE* f=fopen("setting","w");
	assert(f && fprintf(f,"%d %d %d\n",profile,int(ten),count)>0 && !fclose(f));
}
int main(int argc,char** argv)
{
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
	assert(!setenv("RENKU_N150_PRIVATE_VA","direct",1));
	setup(profile,ten,0);
	if (getenv("UNEXPORTED")) {
		assert(!open_stream(argv[1],argv[2]));
		return 0;
	}
	assert(open_stream(argv[1],argv[2]));
	Buffer buffer{};
	memset(buffer.Data(),0xa5,sizeof(buffer.storage));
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
		n150_direct::Scope s(buffer.Data(),&clock,system_time()+100001,[](void*){ return system_time(); });
		n150_direct::TrackRead read(buffer.Data(),buffer.Data());
		assert(frame(buffer.Data())==-2 && s.claimed());
	}
	setup(profile,ten,16);
	// Seek while negotiation holds an unpublished VA surface.
	for (int pass=0;pass<2;++pass) {
		negotiate(true);
		ProxyVideoSupplier supplier;
		if (pass) supplier.supplier.fFormat.u.raw_video.display.bytes_per_row+=32;
		for (unsigned i=0;i<16;++i) produce(&clock,&buffer,&supplier,i);
		assert((supplier.supplier.fFitBuffer!=nullptr)==bool(pass));
		assert(frame(buffer.Data())==-1);
	}
	setup(profile,ten,12);
	negotiate(true);
	ProxyVideoSupplier rolled;
	for (unsigned i=4;i<16;++i) produce(&clock,&buffer,&rolled,i);
	assert(frame(buffer.Data())==-1 && rolled.supplier.CurrentFrame()==16);
	assert(buffer.recycled==44);
	for (auto b:buffer.storage) assert(b==0xa5);
	close_stream();
	if (profile==VAProfileH264High) check_v1();
	if (getenv("N150_FRACTIONAL")) puts("PASS 3003/90000 presentation after reorder + seek");
	printf("DIRECT codec=%s bits=%s seek=3 canceled=1 preroll=4 frames=44 RGB_send=0 VCS=NOT_RUN\n",argv[2],argv[3]);
}
