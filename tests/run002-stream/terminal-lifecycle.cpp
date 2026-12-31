// SPDX-License-Identifier: MIT
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <algorithm>
#include <string>
#include <utility>
#include "N150DirectSlot.h"
#define TRACE(...) ((void)0)
#define print_error(...) ((void)0)
using bigtime_t=int64_t; using int32=int32_t; using uint32=uint32_t;
using int64=int64_t; using status_t=int32_t; using color_space=int;
enum { B_NORMAL_PRIORITY=1, B_OK=0, B_ERROR=-1, B_NO_INIT=-2, B_BAD_VALUE=-3, B_NO_MEMORY=-4, B_MEDIA_NO_HANDLER=-5, B_NO_COLOR_SPACE=0, LOOPING_ALL=1 };
enum { MSG_N150_VIDEO_FAILURE_POLL='nfpl' };
struct BMessage { int what; };
struct BRect { BRect(int,int,int,int){} };
struct Locker { bool held=false; };
struct BAutolock { Locker* l=nullptr; BAutolock(Locker& lock):l(&lock){assert(!l->held);l->held=true;} template<class T> BAutolock(T*){} ~BAutolock(){if(l)l->held=false;} bool IsLocked(){return true;} };
static int sem=0,spawned=0,resumed=0,joined=0,rc=0,timestamps=0,timers=0;
static std::vector<std::string> calls;
static int create_sem(int,const char*) { assert(!sem);return sem=1; }
static void delete_sem(int id) { assert(id==1 && sem);sem=0;calls.emplace_back("DELETE_SEM"); }
static int spawn_thread(int(*)(void*),const char*,int,void*) { return ++spawned; }
static void resume_thread(int id) { assert(id==spawned); ++resumed; }
static void wait_for_thread(int id,int* result) { assert(!sem && id==spawned); ++joined; *result=rc; calls.emplace_back("JOIN"); }
struct media_node { int node; static const media_node null; }; const media_node media_node::null{-1};
struct BMediaRoster {
    static BMediaRoster* Roster(status_t* e=nullptr){static BMediaRoster r;if(e)*e=B_OK;return &r;}
    status_t StopNode(media_node n,int,bool immediate){assert(immediate && n.node!=90); calls.emplace_back("STOP"+std::to_string(n.node));return B_OK;}
    status_t Disconnect(int p,int,int c,int){calls.emplace_back("DISCONNECT"+std::to_string(p)+":"+std::to_string(c));return B_OK;}
    status_t ReleaseNode(media_node n){assert(n.node==90);calls.emplace_back("RELEASE_MIXER");return B_OK;}
};
struct BMessageRunner { BMessageRunner(){++timers;} ~BMessageRunner(){--timers;calls.emplace_back("DELETE_TIMER");} };
struct PlaybackManager { void MessageReceived(BMessage*){calls.emplace_back("OTHER_MESSAGE");} };
struct NodeManager;
struct VideoProducer {
    NodeManager* fManager;
    int32 fPrivateFailure=B_OK;
    Locker fLock;
    bool fRunning=false;
    int64 fFrame=0,fFrameBase=0,fPerformanceTimeBase=0;
    int fThread=-1,fFrameSync=-1;
    status_t
#include "getter.inc"
    status_t SynchronizePrivateFailure();
    void _HandleStart(bigtime_t);
    void _HandleStop();
    static int _FrameGeneratorThreadEntry(void*){assert(false);return B_ERROR;}
    int finishError();
    int finishNonterminal();
    void Release(){ assert(fRunning); _HandleStop(); calls.emplace_back("RELEASE_VIDEO"); delete this; }
};
struct Node {
    const char* name;
    void Release(){calls.emplace_back(name);delete this;}
};
struct NodeManager:PlaybackManager {
    enum {AUDIO_AND_VIDEO=0,VIDEO_ONLY,AUDIO_ONLY};
    struct Connection { media_node producer{-1},consumer{-1}; int source=0,destination=0;bool connected=false; };
    VideoProducer* fVideoProducer=nullptr;
    Node* fVideoConsumer=nullptr,*fAudioProducer=nullptr;
    BMediaRoster* fMediaRoster=nullptr;
    BMessageRunner* fVideoFailurePoll=nullptr;
    status_t fStatus=B_NO_INIT;
    Connection fVideoConnection,fAudioConnection;
    virtual ~NodeManager()=default;
    status_t InitCheck(); void MessageReceived(BMessage*); status_t PrivateVideoFailure() const;
    bool OwnsVideoProducer(const VideoProducer* p)const{return p==fVideoProducer;}
    void RetireVideoProducer(VideoProducer*);
    bool managerHeld=false, denyLock=false; unsigned lockAttempts=0;
    status_t LockWithTimeout(int64_t timeout){assert(timeout==10000);++lockAttempts;if(denyLock)return B_ERROR;assert(!managerHeld);managerHeld=true;return B_OK;}
    void Unlock(){assert(managerHeld);managerHeld=false;}
    status_t StopFailedPlayback(bool synchronize=false); virtual void VideoStreamFailed(status_t);
    status_t _TearDownNodes(bool disconnect=true);void _StopNodes();
    void StopPlaying(){calls.emplace_back("PAUSE");}
    void StartPlaying(bool=false){calls.emplace_back("PLAY");}
    void SetCurrentVideoTime(int64_t time){assert(managerHeld && time==INT64_MAX);++timestamps;}
    int PlaybackBase(){return 20;}
    status_t Init(BRect,float,color_space,float,uint32,int,bool,float,uint32 enabled,bool){
        assert(!fVideoProducer && !fAudioProducer && !timers && fAudioConnection.consumer.node==media_node::null.node);
        assert(enabled==AUDIO_AND_VIDEO);
        fVideoProducer=new VideoProducer{this,B_OK,{}};
        fVideoConsumer=new Node{"RELEASE_CONSUMER"};
        fAudioProducer=new Node{"RELEASE_AUDIO"};
        fVideoFailurePoll=new BMessageRunner;
        fVideoConnection={{11},{12},1,2,true}; fAudioConnection={{13},{90},3,4,true};
        fVideoProducer->_HandleStart(50); calls.emplace_back("INIT_AV_GRAPH"); fStatus=B_OK;return B_OK;
    }
    status_t FormatChanged(BRect,float,color_space,float,uint32,uint32,bool){calls.emplace_back("REUSE_GRAPH");return B_OK;}
};
int VideoProducer::finishError(){
    int result=B_OK,err=n150_direct::streamFailure;
    bool running=true;
    { BAutolock lock(fLock); do {
#include "branch.inc"
        assert(false);
    }while(running); }
    assert(!running);
#include "tail.inc"
int VideoProducer::finishNonterminal(){
    status_t result=B_NO_INIT;
#include "tail.inc"
#include "producer.inc"
#include "manager.inc"
struct media_format { struct { struct {struct {int format=0;} display;} raw_video; struct {float frame_rate=48000;uint32 channel_count=2;} raw_audio; }u; };
struct TrackSupplier { status_t InitCheck(){return B_OK;} int CountAudioTracks(){return 1;} int CountVideoTracks(){return 1;} };
struct PlaylistItem {
    TrackSupplier* tracks=nullptr; int opens=0,releases=0;
    unsigned long long PlaybackItemID(){return 1;}
    TrackSupplier* GetTrackSupplier(){if(!tracks){tracks=new TrackSupplier; ++opens; calls.emplace_back("OPEN_TRACKS");}return tracks;}
    void ReleaseTrackSupplier(){assert(tracks);delete tracks;tracks=nullptr;++releases;calls.emplace_back("RELEASE_TRACKS");}
};
struct PlaylistItemRef { PlaylistItem* item; PlaylistItemRef(PlaylistItem* p=nullptr):item(p){} bool IsSet()const{return item!=nullptr;} PlaylistItem* Get()const{return item;} PlaylistItem* operator->()const{return item;} bool operator==(const PlaylistItemRef& p)const{return item==p.item;} bool operator!=(const PlaylistItemRef& p)const{return item!=p.item;} };
struct TrackSupplierReleaser { PlaylistItemRef& ref; bool release=true; TrackSupplierReleaser(PlaylistItemRef& r):ref(r){} ~TrackSupplierReleaser(){if(release)ref->ReleaseTrackSupplier();} void Detach(){release=false;} };
struct Track { media_format fmt; const char* release; ~Track(){calls.emplace_back(release);} const media_format& Format(){return fmt;} };
using VideoTrackSupplier=Track;
template<class T>struct ObjectDeleter {T* p;explicit ObjectDeleter(T* a):p(a){}~ObjectDeleter(){delete p;} };
struct Proxy {
    Track* track=nullptr; NodeManager* manager=nullptr; bool failOnDetach=false;
    void SetSupplier(Track* t,float=0){track=t; if(!t && failOnDetach){failOnDetach=false; assert(manager->fVideoProducer);rc=manager->fVideoProducer->finishError();}}
};
struct View { bool UseOverlays(){return true;} void DisableOverlay(){} };
struct N150PlaybackTrace { static bool Suite(){return false;} template<class... T> void Record(T...){} };
struct Controller:NodeManager {
    View* fVideoView=nullptr; PlaylistItemRef fItem; Proxy video,audio;
    Proxy* fVideoSupplier=&video,*fAudioSupplier=&audio;
    Track* fVideoTrackSupplier=nullptr,*fAudioTrackSupplier=nullptr;
    const void* fSubTitles=nullptr;int fSubTitlesIndex=-1;
    int64 fCurrentFrame=0,fDuration=0;float fVideoFrameRate=25.0;
    int fPendingSeekRequests=0,fSeekFrame=-1,fRequestedSeekFrame=-1;
    bool fAutoplay=true,fAutoplaySetting=false;
    int notices=0,eof=0; status_t lastNotice=0;
    Controller(){video.manager=this;}
    status_t SetTo(const PlaylistItemRef& item);void VideoStreamFailed(status_t error) override;
    void Stop();void Play();void NotifyStopFrameReached()const;void SetPosition(float){}
    N150PlaybackTrace* PlaybackTrace(){return nullptr;}
    void GetSize(int* w,int* h){*w=1920;*h=1080;}
    status_t SelectVideoTrack(int){fVideoTrackSupplier=new Track{{},"DELETE_VIDEO_TRACK"};video.SetSupplier(fVideoTrackSupplier);return B_OK;}
    status_t SelectAudioTrack(int){fAudioTrackSupplier=new Track{{},"DELETE_AUDIO_TRACK"};audio.SetSupplier(fAudioTrackSupplier);return B_OK;}
    void _NotifyFileChanged(PlaylistItem* item,status_t result){assert(item);++notices;lastNotice=result;calls.emplace_back("NOTICE");}
    void _NotifyFileFinished()const{++const_cast<Controller*>(this)->eof;}
};
#include "controller.inc"
static size_t index(const char* x){auto it=std::find(calls.begin(),calls.end(),x);assert(it!=calls.end());return size_t(it-calls.begin());}
static void expectOrder(){
    assert(index("STOP11")<index("STOP13")&&index("STOP13")<index("STOP12"));
    assert(index("STOP12")<index("DELETE_TIMER")&&index("DELETE_TIMER")<index("JOIN"));
    assert(index("DELETE_SEM")<index("JOIN")&&index("JOIN")<index("RELEASE_VIDEO"));
    assert(index("STOP13")<index("DISCONNECT13:90")&&index("DISCONNECT13:90")<index("RELEASE_AUDIO"));
    assert(index("RELEASE_MIXER")<index("DELETE_AUDIO_TRACK")&&index("DELETE_AUDIO_TRACK")<index("RELEASE_TRACKS"));
}
int main(){
    Controller c; PlaylistItem a,b; BMessage poll{MSG_N150_VIDEO_FAILURE_POLL};
    assert(c.SetTo(&a)==B_OK && a.opens==1 && c.fVideoProducer && c.fAudioProducer && timers==1);
    // A nonterminal worker retires only its own graph under the manager lock.
    VideoProducer retired{&c,B_OK,{}};
    c.denyLock=true;
    assert(c.fVideoProducer->finishNonterminal()==B_NO_INIT && timestamps==0 && !c.managerHeld);
    c.denyLock=false;
    assert(retired.finishNonterminal()==B_NO_INIT && timestamps==0 && !c.managerHeld);
    assert(c.fVideoProducer->finishNonterminal()==B_NO_INIT && timestamps==1 && !c.managerHeld && c.lockAttempts==3);
    timestamps=0;
    calls.clear();rc=c.fVideoProducer->finishError();assert(rc==n150_direct::streamFailure);
    assert(c.InitCheck()==rc && c.fVideoProducer->fRunning && timestamps==0);
    c.NotifyStopFrameReached();assert(c.eof==0);
    auto old=spawned;c.fVideoProducer->_HandleStart(100);assert(spawned==old);
    c.Play();assert(std::find(calls.begin(),calls.end(),"PLAY")==calls.end());
    c.MessageReceived(&poll);expectOrder();assert(!c.fVideoProducer && !c.fAudioProducer && !timers && !sem);
    assert(c.InitCheck()==rc && c.lastNotice==rc && c.notices==2 && !a.tracks && a.releases==1);
    auto n=c.notices, j=joined;calls.clear();c.MessageReceived(&poll);assert(c.notices==n && joined==j && calls.empty());
    assert(c.SetTo(&a)==B_OK && a.opens==2 && c.fVideoProducer && c.fAudioProducer&&timers==1);
    c.MessageReceived(&poll);assert(c.lastNotice==B_OK && c.fVideoProducer);
    calls.clear();c.video.failOnDetach=true;assert(c.SetTo(&b)==B_OK);expectOrder();
    assert(index("RELEASE_TRACKS")<index("OPEN_TRACKS")&&index("OPEN_TRACKS")<index("INIT_AV_GRAPH"));
    assert(a.releases==2 && b.opens==1 && c.fVideoProducer && c.fAudioProducer && timers==1);
    assert(std::find(calls.begin(),calls.end(),"REUSE_GRAPH")==calls.end());
    calls.clear();rc=c.fVideoProducer->finishError();assert(c.SetTo(&b)==B_OK);expectOrder();
    assert(b.opens==2 && b.releases==1 && c.InitCheck()==B_OK && c.fVideoProducer && c.fAudioProducer);
    calls.clear();rc=c.fVideoProducer->finishError();c.Stop();expectOrder();assert(c.lastNotice==rc && !b.tracks);
    c.MessageReceived(&poll);assert(!c.fVideoProducer && !c.fAudioProducer && !timers && !sem && joined==spawned);
    puts("PASS actual staged terminal branch, START/STOP, roster teardown, controller SetTo/Stop/Play and poll handlers: terminal graph joined before track release; same-item reopen creates new A/V graph; late failure on detach forces rebuild; duplicate poll ignored; EOF suppressed; bounded retirement skips locked and replaced graph");
    puts("HOST_ENDPOINT_MODEL=PASS NATIVE_PORTS=NOT_RUN GPU=NOT_RUN AUDIO_OUTPUT=NOT_RUN");
}
