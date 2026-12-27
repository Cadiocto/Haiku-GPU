// SPDX-License-Identifier: MIT
// Compile the actual setup and teardown methods against a counting mixer.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cinttypes>
#include <cstdio>
#include <cstring>

using status_t=int;
using int32=int32_t;
using uint32=uint32_t;
enum { B_OK=0, B_NO_INIT=-1, B_BUSY=-2, B_RESOURCE_UNAVAILABLE=-3,
	B_BAD_VALUE=-4, B_MEDIA_RAW_AUDIO=5 };
#define TRACE(...) ((void)0)
#define print_error(...) ((void)0)
struct media_node {
	int node=-1;
	static const media_node null;
};
const media_node media_node::null{};
struct media_raw_audio_format {
	static const media_raw_audio_format wildcard;
	float frame_rate=0;
	uint32 channel_count=0;
};
const media_raw_audio_format media_raw_audio_format::wildcard{};
struct media_input { int destination=-1; };
struct media_output { int source=-1; };
struct media_format {
	int type=0;
	struct { media_raw_audio_format raw_audio; } u;
};
struct BMediaNode { enum { B_INCREASE_LATENCY=1 }; };
struct AudioProducer {
	static int live;
	AudioProducer(const char*,void*) { ++live; }
	void SetPeakListener(void*) {}
	media_node Node() { return {2}; }
	void Release() { --live; delete this; }
};
int AudioProducer::live=0;
struct BMediaRoster {
	enum Fault { None, Register, Mixer, Clock, OutputError, NoOutput, InputError,
		NoInput, ConnectError, DisconnectError, ReleaseError, Offline };
	Fault fault=None;
	int mixers=0,releases=0,connects=0,disconnects=0;
	static BMediaRoster* current;
	static BMediaRoster* Roster(status_t* status) {
		*status=current->fault==Offline ? B_NO_INIT : B_OK;
		return *status==B_OK ? current : nullptr;
	}
	status_t RegisterNode(AudioProducer*) { return fault==Register ? B_BAD_VALUE : B_OK; }
	status_t GetAudioMixer(media_node* node) {
		node->node=4;
		if (fault==Mixer) return B_BAD_VALUE;
		++mixers;
		return B_OK;
	}
	status_t SetTimeSourceFor(int producer,int source) {
		assert(producer==2 && source==17);
		return fault==Clock ? B_BAD_VALUE : B_OK;
	}
	status_t GetFreeOutputsFor(media_node,media_output* out,int,int32* count) {
		if (fault==NoOutput) *count=0;
		else out->source=11;
		return fault==OutputError ? B_BAD_VALUE : B_OK;
	}
	status_t GetFreeInputsFor(media_node,media_input* in,int,int32* count) {
		if (fault==NoInput) *count=0;
		else in->destination=12;
		return fault==InputError ? B_BAD_VALUE : B_OK;
	}
	status_t Connect(int source,int dest,media_format* fmt,media_output*,media_input*) {
		assert(source==11 && dest==12 && fmt->type==B_MEDIA_RAW_AUDIO);
		++connects;
		return fault==ConnectError ? B_BAD_VALUE : B_OK;
	}
	status_t SetRunModeNode(media_node,int) { return B_OK; }
	status_t Disconnect(int id,int source,int mixer,int dest) {
		assert(id==2 && source==11 && mixer==4 && dest==12);
		++disconnects;
		return fault==DisconnectError ? B_BAD_VALUE : B_OK;
	}
	status_t ReleaseNode(media_node node) {
		assert(node.node==4 && ++releases==mixers); // never release time source 17
		return fault==ReleaseError ? B_BAD_VALUE : B_OK;
	}
};
BMediaRoster* BMediaRoster::current=nullptr;
struct NodeManager {
	struct Connection {
		media_node producer,consumer;
		int source=-1,destination=-1;
		media_format format;
		bool connected=false;
	};
	Connection fAudioConnection,fVideoConnection;
	media_node fTimeSource{17};
	BMediaRoster* fMediaRoster=BMediaRoster::current;
	AudioProducer* fAudioProducer=nullptr;
	AudioProducer* fVideoProducer=nullptr;
	AudioProducer* fVideoConsumer=nullptr;
	void* fAudioSupplier=nullptr;
	void* fPeakListener=nullptr;
	status_t fStatus=B_OK;
	status_t _SetUpAudioNodes(float,uint32);
	status_t _TearDownNodes(bool=true);
};
#include "nodes.inc"

namespace producer {
using bigtime_t=int64_t;
using int64=int64_t;
#define B_PRId64 PRId64
#define B_PRIdBIGTIME PRId64
#define ERROR(...) ((void)0)
enum { B_TIMED_OUT=-10, B_ABSOLUTE_TIMEOUT=1, B_MEDIA_RAW_VIDEO=2, B_LAST_BUFFER_ERROR=-11 };
static int64 system_time() { return 100; }
static int waits;
static int acquire_sem_etc(int,int,int,int64) {
	return ++waits==1 ? int(B_TIMED_OUT) : int(B_NO_INIT);
}
struct BTimeSource {
	int ID() const { return 17; }
	int64 RealTimeFor(int64 t,int64 lead) { return t-lead; }
};
struct BAutolock {
	bool& locked;
	explicit BAutolock(bool& l) : locked(l) { assert(!locked); locked=true; }
	~BAutolock() { locked=false; }
	bool IsLocked() const { return locked; }
};
struct media_header {
	int type=0,time_source=0,size_used=0,file_pos=0,orig_size=0,data_offset=0;
	int64 start_time=0;
	struct { struct {
		double field_gamma=0;
		int64 field_sequence=0;
		int field_number=0,pulldown_number=0,first_active_line=0,line_count=0;
	} raw_video; } u;
};
struct BBuffer {
	media_header h;
	uint8_t bytes[128]{};
	media_header* Header() { return &h; }
	void* Data() { return bytes; }
	void Recycle() { assert(false); }
};
struct Group {
	int requests=0;
	BBuffer buffer;
	BBuffer* RequestBuffer(int size,int64 timeout) {
		assert(size==128 && timeout==5000);
		++requests;
		return &buffer;
	}
};
struct Manager {
	bool locked=false;
	bool* groupLocked=nullptr;
	int ended=0;
	status_t LockWithTimeout(int64) { assert(!locked); locked=true; return B_OK; }
	void Unlock() { assert(locked); locked=false; }
	void FrameDropped() { assert(false); }
	int64 TimeForFrame(int64 frame) { return frame*1000; }
	int64 PlaylistFrameAtFrame(int64 f,int32& dir,bool& fresh) {
		dir=1; fresh=false; return f;
	}
	void SetCurrentVideoTime(int64 t) {
		if (t==INT64_MAX) {
			assert(!locked && !*groupLocked);
			++ended;
		} else assert(locked);
	}
};
struct Format { struct { int bytes_per_row=16,line_count=8; } display; };
struct Supplier {
	status_t FillBuffer(int64,void*,Format,bool,bool&) { return B_OK; }
	void DeleteCaches() { assert(false); }
};
struct VideoProducer {
	bool fLock=false,fEnabled=true,fRunning=true;
	int64 fFrame=0,fPerformanceTimeBase=10000,fBufferLatency=3000;
	int fFrameSync=0;
	int calls=0,missing=0,sent=0;
	BTimeSource clock;
	Group group;
	Group* fUsedBufferGroup=&group;
	Manager manager;
	Manager* fManager=&manager;
	Supplier supplier;
	Supplier* fSupplier=&supplier;
	Format fConnectedFormat;
	struct { int source=0,destination=1; } fOutput;
	BTimeSource* TimeSource() { return ++calls==missing ? nullptr : &clock; }
	status_t SendBuffer(BBuffer* b,int,int) {
		assert(b->h.size_used==128 && b->h.time_source==17 && b->h.start_time==10000);
		++sent;
		return B_OK;
	}
	int32 _FrameGeneratorThread();
};
#include "producer.inc"
static void check()
{
	for (int failure=0;failure<=2;++failure) {
		VideoProducer p;
		p.missing=failure;
		p.manager.groupLocked=&p.fLock;
		waits=0;
		assert(p._FrameGeneratorThread()==(failure ? B_NO_INIT : B_OK));
		assert(p.manager.ended==1 && !p.manager.locked && !p.fLock);
		assert(p.sent==int(!failure) && p.group.requests==int(!failure));
		assert(waits==(failure ? failure-1 : 2));
	}
	puts("PASS producer missing clock before wait or before request, one end event after unlock");
}
} // namespace producer

namespace timeline {
using std::max;
using std::min;
using bigtime_t=int64_t;
using int64=int64_t;
struct PlaybackManager {
	bool fNoAudio=false;
	bigtime_t fCurrentVideoTime=0, fCurrentAudioTime=0, fPerformanceTime=0;
	float fFrameRate=30;
	int64 FrameForTime(bigtime_t) const;
	bigtime_t TimeForFrame(int64) const;
	int64 NextFrame() const;
	bigtime_t _TimeForLastFrame() const;
};
#include "playback.inc"
static void check()
{
	for (float rate:{24.0f,30.0f,59.94f,60.0f}) {
		PlaybackManager p;
		p.fFrameRate=rate;
		p.fPerformanceTime=p.TimeForFrame(3);
		p.fCurrentVideoTime=p.TimeForFrame(5);
		p.fCurrentAudioTime=p.TimeForFrame(7);
		assert(p.NextFrame()==7 && p._TimeForLastFrame()==p.TimeForFrame(5));
		p.fCurrentVideoTime=INT64_MAX;
		assert(p.NextFrame()==7 && p._TimeForLastFrame()==p.TimeForFrame(7));
		p.fNoAudio=true;
		assert(p.NextFrame()==3 && p._TimeForLastFrame()==p.TimeForFrame(3));
		p.fNoAudio=false;
		p.fCurrentAudioTime=INT64_MAX;
		assert(p.NextFrame()==3 && p._TimeForLastFrame()==p.TimeForFrame(3));
		p.fCurrentVideoTime=p.TimeForFrame(8);
		assert(p.NextFrame()==8 && p._TimeForLastFrame()==p.TimeForFrame(8));
	}
	puts("PASS retired producer time excluded from frame conversion at 24/30/59.94/60 fps");
}
} // namespace timeline

int main()
{
	timeline::check();
	producer::check();
	using R=BMediaRoster;
	for (int f=R::None;f<=R::ReleaseError;++f) {
		R roster;
		R::current=&roster;
		NodeManager n;
		roster.fault=R::Fault(f);
		const auto result=n._SetUpAudioNodes(48000,2);
		const bool connected=f==R::None || f>=R::DisconnectError;
		const bool empty=f==R::NoOutput || f==R::NoInput;
		assert(result==(connected ? B_OK : empty ? B_RESOURCE_UNAVAILABLE : B_BAD_VALUE));
		assert(n.fAudioConnection.connected==connected);
		assert(roster.connects==int(connected || f==R::ConnectError));
		const auto teardown=n._TearDownNodes();
		assert(teardown==(f>=R::DisconnectError ? B_BAD_VALUE : B_OK));
		assert(!AudioProducer::live && roster.disconnects==int(connected));
		assert(roster.mixers==int(f!=R::Mixer && f!=R::Register));
		assert(roster.releases==roster.mixers && n.fAudioConnection.consumer.node==-1);
		assert(n._TearDownNodes()==B_OK && roster.releases==roster.mixers);
		roster.fault=R::None;
		assert(n._SetUpAudioNodes(44100,1)==B_OK && n._TearDownNodes()==B_OK);
		assert(roster.releases==roster.mixers && !AudioProducer::live);
	}
	R roster;
	R::current=&roster;
	NodeManager n;
	roster.fault=R::Clock;
	assert(n._SetUpAudioNodes(48000,2)==B_BAD_VALUE);
	roster.fault=R::Offline;
	assert(n._TearDownNodes()==B_NO_INIT && !AudioProducer::live);
	assert(n._SetUpAudioNodes(48000,2)==B_BUSY && !roster.releases && roster.mixers==1);
	roster.fault=R::None;
	assert(n._TearDownNodes()==B_OK && roster.releases==1);
	puts("PASS mixer reference counts, empty ports, setup failures, roster loss, reconnect and cleanup");
}
