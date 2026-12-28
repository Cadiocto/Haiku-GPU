// SPDX-License-Identifier: MIT
// Compile methods cut from the patched MediaPlayer tree. The stubs model the
// ControlLoop early wakeup and B_RECYCLE_BUFFER flush semantics. No target execution.
#include "../experiments/run002/media/Run002PresentWindow.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <vector>

using bigtime_t=int64_t;
using status_t=int;
using int32=int32_t;
using uint32=uint32_t;
using media_destination=int;
struct media_format {
	int tag;
	struct { struct { struct { int bytes_per_row=0; } display; } raw_video; } u;
	media_format(int v=0) : tag(v) {}
	operator int() const { return tag; }
};
struct media_source {
	int value;
	static constexpr int null=-1;
	media_source(int v=0) : value(v) {}
	bool operator!=(const media_source& other) const { return value!=other.value; }
};
struct media_input {
	media_source source{1};
	int destination=2, node=0;
	media_format format;
	char name[32]{};
};
enum { B_OK=0, B_NO_INIT=-1, B_BAD_VALUE=-2, B_MEDIA_BAD_DESTINATION=-3,
	B_MEDIA_BAD_SOURCE=-4, B_STARTED=1, B_STOPPED=2, B_OFFLINE=3 };
#define TRACE(...) ((void)0)
#define ERROR(...) ((void)0)
#define LOOP(...)
#define FUNCTION(...)
#define PROGRESS(...)
#define print_error(...)
static constexpr unsigned kBufferCount=4;
static constexpr int frameBytes=96*64*4;
static constexpr int clockId=17;
static int64_t estimate_max_scheduling_latency() { return 8000; }
static void snooze(int64_t us) { assert(us==20000); } // inherited DeleteBuffers teardown only
struct BTimeSource {
	int64_t time=0,step=0;
	int released=0;
	bool running=true;
	int id=clockId;
	int ID() const { return id; }
	int64_t Now() { auto t=time; time+=step; return t; }
	static int64_t RealTime() { return 2000000; }
	bool IsRunning() const { return running; }
	void Release() { ++released; }
	int64_t PerformanceTimeFor(int64_t t) const { return t-1000; }
	int64_t RealTimeFor(int64_t t,int64_t latency) const { return t+1000-latency; }
};
struct Roster {
	BTimeSource* clock;
	int64_t video=50000,audio=83000,initial=3000;
	int failLatency=0;
	std::vector<int64_t> started;
	status_t GetLatencyFor(int id,int64_t* out) {
		*out=id==1 ? video : audio;
		return failLatency==id ? B_BAD_VALUE : B_OK;
	}
	status_t SetProducerRunModeDelay(int,int64_t) { return B_OK; }
	status_t GetInitialLatencyFor(int,int64_t* out) { *out=initial; return B_OK; }
	BTimeSource* MakeTimeSourceFor(int) { return clock; }
	status_t StartTimeSource(int,int64_t) { return B_OK; }
	status_t SeekTimeSource(int,int64_t,int64_t) { return B_OK; }
	status_t StartNode(int,int64_t at) { started.push_back(at); return B_OK; }
};
using BRect=int;
using color_space=int;
enum { AUDIO_ONLY=1, VIDEO_ONLY=2, BOTH=3, MODE_PLAYING_PAUSED_FORWARD=0 };
struct PlaybackManager {
	static void Init(float,bool,int,bool,float,int,int) {}
};
struct NodeManager : PlaybackManager {
	int drops=0;
	bool busy=false;
	struct ClockNode {
		BTimeSource* clock=nullptr;
		BTimeSource* TimeSource() const { return clock; }
	} videoNode,audioNode;
	ClockNode* fVideoProducer=&videoNode;
	ClockNode* fAudioProducer=&audioNode;
	bool fVideoConsumer=true;
	color_space fRequestedVideoFormat=1;
	bool fRequestedOverlays=false;
	float fRequestedAudioRate=48000;
	uint32 fRequestedChannels=2;
	bigtime_t RealTimeForTime(bigtime_t) const;
	bigtime_t TimeForRealTime(bigtime_t) const;
	struct Connection { int producer,consumer; bool connected=true; };
	Connection fAudioConnection{2,4},fVideoConnection{1,3};
	int fTimeSource=clockId;
	int64_t fPerformanceTimeBase=0;
	Roster* fMediaRoster=nullptr;
	status_t _StartNodes();
	int fStatus=B_OK;
	int setups=0,stops=0,teardowns=0;
	BRect bounds=0;
	BRect VideoBounds() { return bounds; }
	void SetVideoBounds(BRect b) { bounds=b; }
	int LoopMode() { return 0; }
	bool IsLoopingEnabled() { return false; }
	float FramesPerSecond() { return 30; }
	float Speed() { return 1; }
	int CurrentFrame() { return 0; }
	void _StopNodes() { ++stops; }
	void _TearDownNodes() { ++teardowns; }
	status_t _SetUpNodes(color_space,uint32 enabled,bool,float,uint32) {
		++setups;
		fVideoConsumer=enabled!=AUDIO_ONLY;
		fVideoProducer=fVideoConsumer ? &videoNode : nullptr;
		fAudioProducer=enabled!=VIDEO_ONLY ? &audioNode : nullptr;
		return B_OK;
	}
	status_t FormatChanged(BRect,float,color_space,float,uint32,uint32,bool,bool);
	status_t LockWithTimeout(int64_t us) { assert(us==0); return busy ? B_NO_INIT : B_OK; }
	void Unlock() {}
	void FrameDropped() { ++drops; }
};
struct BBitmap {
	uint8_t bytes[frameBytes]{};
	void* Bits() { return bytes; }
	int BitsLength() const { return frameBytes; }
	int BytesPerRow() const { return 96*4; }
};
struct BBuffer {
	struct HeaderData { int64_t start_time; int time_source=clockId; int data_offset=0; };
	HeaderData header{};
	int id=0;
	bool held=false;
	bool valid=true;
	int releases=0;
	size_t used=frameBytes,capacity=frameBytes;
	uint8_t bytes[frameBytes]{};
	HeaderData* Header() { return &header; }
	int ID() const { return id; }
	void* Data() { return valid ? bytes : nullptr; }
	size_t SizeUsed() { return used; }
	size_t SizeAvailable() { return capacity; }
	void Recycle() { assert(held); held=false; ++releases; }
	BBuffer* claim(int ID,int64_t time) {
		assert(!held);
		id=ID; held=true; header={time};
		return this;
	}
};
struct BBufferGroup {
	int requests=0,reclaims=0;
	bool busy=false, cloned=false;
	status_t RequestBuffer(BBuffer* b,int64_t timeout) {
		assert(timeout==0 && !cloned); // cloned request would deadlock on the last free slot
		++requests;
		if (b->held || busy) return B_NO_INIT;
		b->held=true;
		return B_OK;
	}
	status_t ReclaimAllBuffers() { ++reclaims; return B_OK; }
};
struct Lock {
	bool locked=false;
	void LockIt() { assert(!locked); locked=true; }
	void Unlock() { assert(locked); locked=false; }
};
struct TargetLock : Lock { void Lock() { LockIt(); } };
struct BAutolock {
	Lock& locker;
	explicit BAutolock(Lock& l) : locker(l) { locker.LockIt(); }
	~BAutolock() { locker.Unlock(); }
	bool IsLocked() const { return locker.locked; }
};
struct VideoProducer {
	Lock fLock;
	struct { media_source source{1}; } fOutput;
	BBufferGroup* fBufferGroup=nullptr;
	BBufferGroup* fUsedBufferGroup=nullptr;
	status_t SetBufferGroup(const media_source&,BBufferGroup*);
};
struct Target {
	BBitmap* current=nullptr;
	int shown=0;
	void SetBitmap(BBitmap* b) { current=b; if (b) ++shown; }
};
struct media_timed_event {
	int64_t event_time;
	int type;
	void* pointer;
	int cleanup;
	int data=-9;
	int64_t bigdata=0;
	media_timed_event(int64_t t,int ty,void* p=nullptr,int c=0)
		: event_time(t),type(ty),pointer(p),cleanup(c) {}
};
struct BTimedEventQueue {
	enum { B_HANDLE_BUFFER, B_START, B_STOP, B_WARP, B_SEEK, B_RECYCLE_BUFFER, B_ALWAYS };
	std::vector<media_timed_event> events;
	bool fail=false;
	status_t AddEvent(media_timed_event e) {
		if (fail) return B_NO_INIT;
		assert(e.cleanup==B_RECYCLE_BUFFER && e.type==B_HANDLE_BUFFER);
		auto p=std::find_if(events.begin(),events.end(),[&](auto& i){ return i.event_time>e.event_time; });
		events.insert(p,e);
		return B_OK;
	}
	void FlushEvents(int64_t,int direction,bool inclusive,int type) {
		assert(direction==B_ALWAYS && inclusive && type==B_HANDLE_BUFFER);
		for (auto& e:events) static_cast<BBuffer*>(e.pointer)->Recycle();
		events.clear();
	}
};
struct VideoConsumer {
	int state=B_STARTED, mode=0;
	int64_t eventLatency=500, schedulingLatency=8000, fPerformanceTimeBase=0;
	bool fConnectionActive=true;
	BTimeSource source;
	BTimeSource* clock=&source;
	NodeManager manager;
	NodeManager* fManager=&manager;
	Target target;
	Target* fTarget=&target;
	TargetLock fTargetLock;
	int fLastBufferIndex=-1;
	int64_t fLastPresentedTime=-1;
	media_input fIn;
	bool fTryOverlay=false, fGroupSent=false, failSend=false;
	int Node() const { return 42; }
	BBuffer* fDisplayedBuffer=nullptr;
	BBufferGroup* fBuffers=nullptr;
	BBitmap* fBitmap[kBufferCount]{};
	BBuffer* fBufferMap[kBufferCount]{};
	BBuffer pool[kBufferCount]{};
	BTimedEventQueue pending;
	BTimedEventQueue* EventQueue() { return &pending; }
	int64_t EventLatency() const { return eventLatency; }
	int64_t SchedulingLatency() const { return schedulingLatency; }
	BTimeSource* TimeSource() { return clock; }
	int RunMode() const { return mode; }
	int RunState() const { return state; }
	status_t SetOutputBuffersFor(media_source,int,BBufferGroup* group,void*,int32*,bool) {
		assert(!target.current && pending.events.empty());
		if (group) {
			assert(group==fBuffers);
			if (failSend) return B_NO_INIT;
			group->cloned=true;
		}
		return B_OK;
	}
	status_t CreateBuffers(int format) {
		DeleteBuffers();
		if (format<0) return B_NO_INIT;
		fBuffers=new BBufferGroup;
		for (unsigned i=0;i<kBufferCount;++i) {
			fBitmap[i]=new BBitmap;
			fBufferMap[i]=&pool[i];
			pool[i].id=i+1;
		}
		return B_OK;
	}
	VideoConsumer() { assert(CreateBuffers(0)==B_OK); }
	~VideoConsumer() {
		DeleteBuffers();
		for (auto& b:pool) assert(!b.held);
		assert(!fTargetLock.locked);
	}
	void dispatch(int64_t skew=0) {
		assert(!pending.events.empty());
		auto e=pending.events.front();
		pending.events.erase(pending.events.begin());
		// Exactly the pinned looper's realtime source projection.
		source.time=e.event_time-eventLatency-schedulingLatency+skew;
		HandleEvent(&e,0,false);
	}
	void control(int type) {
		media_timed_event e(3,type);
		e.bigdata=55;
		HandleEvent(&e,0,false);
	}
	void BufferReceived(BBuffer*);
	void DeleteBuffers();
	status_t Connected(const media_source&,const media_destination&,const media_format&,media_input*);
	void Disconnected(const media_source&,const media_destination&);
	status_t FormatChanged(const media_source&,const media_destination&,int32,const media_format&);
	void HandleEvent(const media_timed_event*,bigtime_t,bool);
	void _SetPerformanceTimeBase(bigtime_t);
	bool _QueueBuffer(BBuffer*,int32);
	void _DropBuffer(BBuffer*);
	void _HandleBuffer(BBuffer*,int32);
	void _UnsetTargetBuffer();
};
#include "methods.inc"

static void startTests()
{
	BTimeSource clock;
	Roster roster{};
	roster.clock=&clock;
	NodeManager manager;
	manager.fMediaRoster=&roster;
	assert(manager._StartNodes()==B_OK && roster.started.size()==3);
	for (auto t:roster.started) assert(t==2093000);
	roster.started.clear();
	roster.audio=30000;
	assert(manager._StartNodes()==B_OK);
	for (auto t:roster.started) assert(t==2060000);
	roster.started.clear();
	roster.video=INT64_MAX;
	assert(manager._StartNodes()==B_BAD_VALUE && roster.started.empty());
	roster.video=5000;
	roster.failLatency=2;
	assert(manager._StartNodes()==B_BAD_VALUE && roster.started.empty());
	roster.failLatency=1;
	assert(manager._StartNodes()==B_BAD_VALUE && roster.started.empty());
	roster.failLatency=0;
	roster.clock=nullptr;
	assert(manager._StartNodes()==B_NO_INIT && roster.started.empty());
	assert(clock.released==3);
	roster.clock=&clock;
	auto change=[&](uint32 mode){ return manager.FormatChanged(0,30,1,48000,2,mode,false,false); };
	assert(change(BOTH)==B_OK && !manager.setups);
	assert(change(VIDEO_ONLY)==B_OK && manager.setups==1 && roster.started.size()==2);
	roster.started.clear();
	roster.failLatency=2;
	assert(change(BOTH)==B_BAD_VALUE && manager.fStatus==B_BAD_VALUE && roster.started.empty());
	assert(manager.teardowns==3 && manager.stops==3);
	roster.failLatency=0;
	assert(change(BOTH)==B_OK && manager.setups==3 && roster.started.size()==3);
	VideoProducer producer;
	BBufferGroup own;
	producer.fUsedBufferGroup=producer.fBufferGroup=&own;
	assert(producer.SetBufferGroup(3,nullptr)==B_MEDIA_BAD_SOURCE);
	assert(producer.SetBufferGroup(1,new BBufferGroup)==B_OK);
	assert(producer.SetBufferGroup(1,new BBufferGroup)==B_OK);
	assert(producer.SetBufferGroup(1,nullptr)==B_OK && producer.fUsedBufferGroup==&own);
}
static void reconfigureTests()
{
	BTimeSource clock;
	Roster roster{};
	roster.clock=&clock;
	NodeManager n;
	n.fMediaRoster=&roster;
	auto change=[&](float rate,uint32 channels,int format,bool overlay,int setups) {
		assert(n.FormatChanged(0,30,format,rate,channels,BOTH,overlay,false)==B_OK);
		assert(n.setups==setups);
	};
	change(48000,2,1,false,0);
	change(44100,1,1,false,1);
	change(44100,1,1,false,1);
	change(44100,1,2,false,2);
	change(44100,1,2,true,3);
	change(44100,2,2,true,4);
	change(48000,2,2,true,5);
	change(48000,2,2,true,5);
	n.fPerformanceTimeBase=7000;
	assert(n.RealTimeForTime(100)==0 && n.TimeForRealTime(8100)==0);
	n.videoNode.clock=&clock;
	assert(n.RealTimeForTime(100)==8100 && n.TimeForRealTime(8100)==100);
	assert(n.RealTimeForTime(INT64_MAX)==0);
	n.fVideoProducer=nullptr;
	assert(n.RealTimeForTime(100)==0 && n.TimeForRealTime(8100)==0);
	n.audioNode.clock=&clock;
	assert(n.RealTimeForTime(100)==8100 && n.TimeForRealTime(8100)==100);
	n.fAudioProducer=nullptr;
	assert(n.RealTimeForTime(100)==0 && n.TimeForRealTime(8100)==0);
	puts("PASS rebuild on audio format, video format and overlay changes, conversion without clock");
}
static void lifecycleTests()
{
	for (int id:{1,9}) {
		VideoConsumer v;
		BBuffer a;
		v.BufferReceived(a.claim(id,100000));
		v.source.step=-5;
		v.dispatch(10); // Both samples in-window, second precedes the first.
		assert(!a.held && a.releases==1 && !v.target.shown && v.manager.drops==1);
		assert(!v.fDisplayedBuffer && v.pending.events.empty());
		for (auto& b:v.pool) assert(!b.held);
	}
	using Q=BTimedEventQueue;
	VideoConsumer v;
	BBuffer a,b,c;
	v.BufferReceived(a.claim(1,100000));
	assert(v.pending.events.front().event_time==108500 && a.header.start_time==100000);
	v.dispatch(-5400);
	assert(a.held && !v.manager.drops && !v.target.shown);
	v.dispatch(-1);
	assert(a.held && !v.manager.drops && !v.target.shown);
	v.dispatch();
	assert(v.target.shown==1 && a.held && v.fDisplayedBuffer==&a);
	v.BufferReceived(b.claim(9,110000));
	v.pool[1].held=true;
	b.bytes[0]=91;
	v.dispatch();
	assert(!a.held && !b.held && v.pool[2].held && v.target.current==v.fBitmap[2]);
	assert(v.target.current->bytes[0]==91 && v.pool[1].releases==0);
	v.pool[1].Recycle();
	v.BufferReceived(c.claim(10,120000));
	v.fBuffers->busy=true;
	v.dispatch();
	assert(!c.held && v.pool[2].held && v.manager.drops==1);
	v.fBuffers->busy=false;
	v.BufferReceived(c.claim(11,120000));
	v.source.step=20000;
	v.dispatch();
	assert(!c.held && v.pool[2].held && v.manager.drops==2);
	v.source.step=0;
	v.BufferReceived(c.claim(2,120000));
	v.dispatch(19999);
	assert(c.held && !v.pool[2].held && v.target.shown==3);
	v.BufferReceived(a.claim(1,119999));
	v.dispatch(1);
	assert(!a.held && c.held && v.manager.drops==3);
	v.BufferReceived(b.claim(12,150000));
	v.dispatch(-7000);
	v.control(Q::B_SEEK);
	assert(!b.held && !c.held && !v.target.current && v.fPerformanceTimeBase==55);
	for (int control:{Q::B_STOP,Q::B_WARP}) {
		v.BufferReceived(a.claim(1,40000));
		v.dispatch();
		v.BufferReceived(b.claim(2,75000));
		v.control(control);
		assert(!a.held && !b.held && !v.target.current && v.pending.events.empty());
	}
	v.BufferReceived(a.claim(1,40000));
	v.dispatch();
	v.BufferReceived(b.claim(2,75000));
	assert(v.FormatChanged(1,2,0,9)==B_OK && v.fIn.format==9);
	assert(!a.held && !b.held && !v.target.current);
	v.BufferReceived(a.claim(1,150000));
	v.dispatch();
	v.BufferReceived(b.claim(2,200000));
	v.Disconnected(1,2);
	assert(!a.held && !b.held && !v.target.current && v.fBuffers->reclaims==1);
	v.BufferReceived(a.claim(1,200000));
	assert(!a.held);
}
static void clonedGroupTests()
{
	VideoConsumer v;
	media_input negotiated;
	BBuffer own,foreign;
	assert(v.Connected(1,2,0,&negotiated)==B_OK && v.fGroupSent && v.fBuffers->cloned);
	v.BufferReceived(own.claim(1,60000));
	v.dispatch();
	assert(v.fDisplayedBuffer==&own && own.held);
	v.fTryOverlay=true; // changing a future preference does not unshare a live group
	v.pool[1].held=v.pool[2].held=true;
	v.BufferReceived(foreign.claim(20,80000));
	v.dispatch();
	assert(v.fBuffers->requests==0 && foreign.releases==1 && !foreign.held);
	assert(v.target.shown==1 && v.manager.drops==1 && own.held && v.fDisplayedBuffer==&own);
	v.pool[1].Recycle();
	v.pool[2].Recycle();
	v.Disconnected(1,2);
	assert(!own.held && own.releases==1);
	// An overlay uses a newly allocated private group. Foreign copies are
	// safe here. A rejected transfer of a different group also stays local.
	for (bool overlay:{true,false}) {
		v.fTryOverlay=overlay;
		v.failSend=!overlay;
		assert(v.Connected(1,2,0,&negotiated)==B_OK && !v.fGroupSent && !v.fBuffers->cloned);
		v.BufferReceived(foreign.claim(20,100000));
		v.dispatch();
		assert(v.fBuffers->requests==1 && !foreign.held && v.fDisplayedBuffer);
		v.Disconnected(1,2);
	}
	assert(v.target.shown==3 && foreign.releases==3);
	puts("PASS shared group has no consumer requests, private copy after reconnect and failed sharing");
}

static void queueHorizonTests()
{
	constexpr int64_t kHorizon=int64_t(1)<<23;
	VideoConsumer v;
	BBuffer b;
	const auto lead=v.eventLatency+estimate_max_scheduling_latency();
	const int64_t now=3*kHorizon;
	v.source.time=now;
	for (const int64_t delta:{-2*kHorizon,-kHorizon,-kHorizon+1,int64_t(0),
			kHorizon-1,kHorizon,kHorizon+1}) {
		const auto at=now+delta-lead;
		const auto releases=b.releases, drops=v.manager.drops;
		v.BufferReceived(b.claim(9,at));
		const bool queued=-kHorizon<delta && delta<kHorizon;
		assert(v.pending.events.size()==size_t(queued) && b.held==queued);
		assert(b.header.start_time==at && v.manager.drops==drops+!queued);
		assert(b.releases==releases+!queued);
		if (queued) {
			const auto& e=v.pending.events.front();
			assert(e.event_time==now+delta && e.pointer==&b && e.data==0);
			v.control(BTimedEventQueue::B_SEEK);
		}
		assert(!b.held && b.releases==releases+1);
	}
	assert(!v.target.shown && v.manager.drops==4 && v.pending.events.empty());
	// Offline mode still accepts arbitrary timestamps without a clock.
	v.mode=B_OFFLINE;
	v.clock=nullptr;
	v.BufferReceived(b.claim(9,-1));
	assert(v.pending.events.size()==1 && v.pending.events.front().event_time==-1);
	v.DeleteBuffers();
	assert(!b.held && b.releases==8 && v.pending.events.empty());
	puts("PASS MediaPlayer queue horizon, 4 drops, 3 seek flushes, offline, 8/8 recycled once");
}

static void rejectionTests()
{
	VideoConsumer v;
	BBuffer a;
	for (int branch=0;branch<16;++branch) {
		v.clock=&v.source;
		v.source.id=clockId;
		v.pending.fail=false;
		auto* b=a.claim(branch==6 ? 1 : 7,100000);
		a.used=frameBytes;
		a.valid=true;
		switch (branch) {
			case 0: a.header.start_time=-1; break;
			case 1: a.header.start_time=INT64_MAX; break;
			case 2: a.header.time_source++; break;
			case 3: v.clock=nullptr; break;
			case 4: v.pending.fail=true; break;
			case 5: a.used++; break;
			case 6: a.used--; break;
			case 7: a.header.data_offset=1; break;
			case 8: a.valid=false; break;
			case 9: a.header.start_time=20000000; break;
		}
		v.BufferReceived(b);
		if (branch==10) v.clock=nullptr;
		if (branch==11) ++v.source.id;
		if (branch==12) v.pending.fail=true;
		if (branch==13) v.fTarget=nullptr;
		if (branch==14) v.dispatch(20000);
		if (branch==15) {
			v.dispatch(-1);
			v.dispatch(-1);
		}
		if (!v.pending.events.empty()) v.dispatch(branch==12 || branch==15 ? -1 : 0);
		assert(!a.held && !v.target.shown && v.manager.drops==branch+1);
		v.fTarget=&v.target;
	}
	v.mode=B_OFFLINE;
	v.clock=nullptr;
	v.BufferReceived(a.claim(9,-1));
	v.dispatch();
	assert(!a.held && v.target.shown==1);
	assert(v.FormatChanged(1,2,0,-1)==B_NO_INIT && !v.fConnectionActive);
}
static void play(char** argv)
{
	std::ifstream times(argv[1]),audio(argv[2]),video(argv[3],std::ios::binary);
	VideoConsumer v;
	BBuffer frame;
	int64_t lastAudio=-1,samples=0,endAudio=0,stamp=0;
	while (audio>>stamp>>samples) {
		assert(stamp>lastAudio && samples>0);
		assert(stamp*1000-endAudio>=-1000 && stamp*1000-endAudio<=1000);
		lastAudio=stamp;
		endAudio=stamp*1000+samples*1000000/48000;
	}
	assert(audio.eof() && lastAudio>0);
	int64_t previous=-1;
	std::vector<int64_t> diffs;
	while (times>>stamp) {
		assert(stamp>previous && stamp*1000<endAudio);
		const auto at=1000000+stamp*1000;
		v.BufferReceived(frame.claim(8,at));
		video.read(reinterpret_cast<char*>(frame.bytes),frameBytes);
		assert(video.gcount()==frameBytes);
		// Model an audio master clock with 48 kHz sample ticks and a
		// 64-sample presentation quantum, using stream PTS rather than FPS.
		const auto tick=((stamp*48+63)/64)*64;
		const auto offset=tick*1000000/48000-stamp*1000;
		v.dispatch(offset);
		assert(!frame.held && v.target.current && !v.manager.drops);
		assert(v.source.time>=at && v.source.time-at<1334);
		assert(!memcmp(frame.bytes,v.target.current->bytes,frameBytes));
		diffs.push_back(v.source.time-at);
		previous=stamp;
	}
	assert(times.eof() && diffs.size()==6 && v.target.shown==6 && video.get()==EOF);
	std::sort(diffs.begin(),diffs.end());
	printf("PASS MediaPlayer methods, software video + PCM, modeled clock, frames=6 drops=%d skew_us p50=%lld p95=%lld\n",
		v.manager.drops,(long long)diffs[2],(long long)diffs[5]);
}
int main(int argc,char** argv)
{
	if (argc==4) play(argv);
	else {
		assert(argc==1);
#ifdef RUN002_PLAYER_TEST_DSO
		const auto stage=Run002BitmapWorker();
		const bool fallback=std::getenv("RUN002_EXPECT_FALLBACK")!=nullptr;
		assert((stage==Run002CpuBitmapStage)==fallback);
		unsigned char bitmap[]={1,2,3,4,5}, source[]={9,8,7,6};
		assert(!stage(nullptr,4,source,4,0));
		assert(!stage(bitmap,4,source,3,0));
		assert(!stage(bitmap,4,bitmap+1,4,0));
		assert(!stage(bitmap,4,source,4,2));
		assert(stage(bitmap,4,source,4,1) && bitmap[0]==1);
		assert(stage(bitmap,4,source,4,0) && !std::memcmp(bitmap,source,4) && bitmap[4]==5);
		puts(fallback ? "PASS CPU bitmap fallback" : "PASS loaded NativeVaWorker bitmap DSO");
#endif
		startTests();
		reconfigureTests();
		lifecycleTests();
		clonedGroupTests();
		queueHorizonTests();
		rejectionTests();
		puts("PASS MediaPlayer extracted methods: audio startup, clock, retries, seek/stop, disconnect, leases, rejects");
	}
}
