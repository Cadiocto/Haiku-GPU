// SPDX-License-Identifier: MIT
// Execute the standalone private Controller action. Media Kit, the clock,
// the window server and the fixture source are deterministic test doubles.
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <utility>
#include <vector>
#include <string>
#include <cstring>
#include <memory>

using bigtime_t=int64_t;
using int32=int32_t;
using uint64=uint64_t;
using status_t=int;
using thread_id=int;
enum { B_OK, B_ERROR=-1, B_INTERRUPTED=-2, B_TIMED_OUT=-3, B_ABSOLUTE_TIMEOUT=1, B_NORMAL_PRIORITY=10, B_PHYSICAL_OUTPUT=1, B_BUFFER_CONSUMER=2,
    B_TIME_SOURCE=4, B_SYSTEM_MIXER=8, B_MEDIA_RAW_AUDIO=16, B_NO_BORDER_WINDOW_LOOK,
    B_NORMAL_WINDOW_FEEL, B_NOT_RESIZABLE, B_NOT_CLOSABLE, B_NOT_ZOOMABLE, B_AVOID_FOCUS,
    B_FOLLOW_NONE, B_YCbCr422, B_RGB32, B_RGBA32, B_QUIT_REQUESTED };
#ifdef N150_TEST_VLD_MINUTE
extern "C" void minute_open();
extern "C" int64_t minute_audio(unsigned);
extern "C" void minute_frame(unsigned,uint8_t*,unsigned);
extern "C" void minute_close();
#endif
static std::string mode;
static unsigned refs, nodes, windows, queues, workers, syncs;
static bigtime_t now=1000000;
bigtime_t system_time() { return now; }
void snooze(bigtime_t);
static unsigned fps;
struct system_info { unsigned cpu_count=4; };
struct cpu_info { bigtime_t active_time; };
struct team_usage_info { bigtime_t user_time, kernel_time; };
enum { B_TEAM_USAGE_SELF=0 };
int get_system_info(system_info*) { return B_OK; }
int get_cpu_info(int,unsigned n,cpu_info* cpu) {
    for (unsigned i=0;i<n;++i) cpu[i].active_time=now/2;
    return mode=="cpu_missing" ? B_ERROR:B_OK;
}
int get_team_usage_info(int,int,team_usage_info* team) {
    team->user_time=now;
    team->kernel_time=mode=="cpu_bad" && now>60000000 ? 999999999 : now/4;
    return B_OK;
}
struct BReferenceable {
    int CountReferences() const { return 1; }
    virtual ~BReferenceable() {}
};
#include "N150PlaybackTrace.h"
template<typename T> struct BReference {
    std::shared_ptr<T> value;
    T* operator->() const { return value.get(); }
    T* Get() { return value.get(); }
    bool IsSet() { return bool(value); }
    void SetTo(T* p) { value.reset(p); }
    void Unset() { value.reset(); }
};
struct media_node {
    int node=-1, kind=0;
    static const media_node null;
};
const media_node media_node::null;
struct media_source {
    int id=-1;
    static const media_source null;
    bool operator==(const media_source& b) const { return id==b.id; }
};
const media_source media_source::null;
using media_destination=media_source;
struct media_raw_audio_format {
    enum { B_AUDIO_SIZE_MASK=15 };
    float frame_rate=48000;
    unsigned channel_count=2, format=0x24, byte_order=2;
    size_t buffer_size=4096;
};
struct media_format {
    int type=B_MEDIA_RAW_AUDIO;
    struct { media_raw_audio_format raw_audio; } u;
};
struct Endpoint {
    media_source source;
    media_destination destination;
    media_format format;
};
using media_input=Endpoint;
using media_output=Endpoint;
struct BTimeSource {
    int ID() const { return mode=="wrong_clock" ? 9:2; }
    void Release() { assert(refs>0); --refs; }
    bool IsRunning() const { return mode!="stopped"; }
    int GetTime(bigtime_t* performance,bigtime_t* real,float* drift) {
        *real=*performance=mode=="stale"?1000000:now;
        if (mode=="drift") *performance+=now/10000;
        *drift=1;
        return B_OK;
    }
    bigtime_t Now() const {
        if (mode=="phase_delay" && now>=6000000 && now<6100000) return now+40000;
        if (mode=="phase_delay" && now==6100000) return now+10000;
        return now;
    }
};
struct BMediaRoster {
    static bool IsRunning() { return mode!="roster"; }
    static BMediaRoster* Roster() { static BMediaRoster value; return &value; }
    int GetAudioOutput(media_node* node) {
        if (mode=="missing") return B_ERROR;
        *node={2,mode=="virtual"?6:7};
        ++nodes;
        return B_OK;
    }
    int GetAudioMixer(media_node* node) { *node={3,B_SYSTEM_MIXER}; ++nodes; return B_OK; }
    int GetTimeSource(media_node* node) { *node={mode=="system"?5:2,B_TIME_SOURCE}; return B_OK; }
    int ReleaseNode(media_node) { assert(nodes>0); --nodes; return B_OK; }
    BTimeSource* MakeTimeSourceFor(media_node) { static BTimeSource ts; ++refs; return &ts; }
    int GetConnectedInputsFor(media_node node,media_input* list,int,int32* count) {
        *count=1;
        list[0].source.id=node.node==3?4:6;
        list[0].destination.id=node.node==3?5:7;
        if (mode=="mixer" && node.node==3) list[0].source.id=81;
        if (mode=="wildcard" && node.node==3) list[0].format.u.raw_audio.frame_rate=0;
        if (node.node==2) {
            dac(list[0]);
            if (mode=="mismatch") list[0].format.u.raw_audio.format=4;
        }
        return B_OK;
    }
    void dac(Endpoint& output) {
        auto& raw=output.format.u.raw_audio;
        raw.format=2;
        raw.frame_rate=mode=="change" && now>4000000 ? 48000:44100;
        if (mode=="rebind" && now>4000000) output.destination.id=13;
        if (mode=="partial_buffer") raw.buffer_size=4095;
    }
    int GetConnectedOutputsFor(media_node,media_output* list,int,int32* count) {
        *count=1;
        list[0].source.id=6;
        list[0].destination.id=mode=="broken"?8:7;
        dac(list[0]);
        return B_OK;
    }
};
struct BApplication {
    BApplication(const char*,status_t* s) { *s=B_OK; }
    int InitCheck() const { return B_OK; }
};
struct BRect {
    int l,t,r,b;
    BRect(int x,int y,int u,int v):l(x),t(y),r(u),b(v) {}
    bool operator==(BRect a) const { return l==a.l && t==a.t && r==a.r && b==a.b; }
    bool operator!=(BRect a) const { return !(*this==a); }
};
static int logical=-1;
static unsigned reads=0;
struct BBitmap;
struct BScreen {
    status_t ReadBitmap(BBitmap*,bool,BRect*);
    bool IsValid() const { return true; }
    BRect Frame() const { return {0,0,1919,1199}; }
};
struct BBitmap {
    std::vector<uint8_t> data;
    int stride;
    explicit BBitmap(int bytes):data(1920*1080*bytes),stride(bytes) {}
    BBitmap(BRect b,int format):data(768*4),stride(4) {
        assert(b==BRect(0,0,767,0) && format==B_RGB32);
    }
    int InitCheck() const { return B_OK; }
    void* Bits() { return data.data(); }
    void set(int n) { for (int bit=0;bit<12;++bit)
        data[stride*(48*1920+48+96*bit)]=(n&(1<<bit)) ? 235:16; }
    BRect Bounds() const { return {0,0,1919,1079}; }
    int ColorSpace() const { return stride==2 ? B_YCbCr422:B_RGB32; }
    const void* Bits() const { return data.data(); }
    int BitsLength() const { return int(data.size()); }
    int BytesPerRow() const { return data.size()==768*4 ? 768*4 : stride*1920; }
};
int BScreen::ReadBitmap(BBitmap* strip,bool cursor,BRect* rect) {
    assert(!cursor && *rect==BRect(320,242,1087,242));
    assert(++reads<=2 && logical>=0);
    if (mode=="read_failure") return B_ERROR;
    static int held=logical;
    int id=mode=="stale_pixels" ? held:logical;
    for (unsigned x=0;x<768;++x)
        std::memset(strip->data.data()+x*4, id&(1<<(x/64)) ? 255:0,4);
    if (mode=="bad_channel") strip->data[4*16+1]=127;
    return B_OK;
}
struct VideoTarget {
    virtual ~VideoTarget() {}
    virtual void SetBitmap(const BBitmap*) {}
};
struct BWindow;
struct VideoView : VideoTarget {
    BWindow* owner=nullptr;
    VideoView(BRect,const char*,int) {}
    BWindow* Window() const { return owner; }
    BRect ConvertToScreen(BRect area) {
        int x=mode=="moved" ? 321:320;
        return BRect(x+area.l,210+area.t,x+area.r,210+area.b);
    }
    void SetBitmap(const BBitmap* b) override {
        if (!b) return;
        logical=0;
        for (int bit=0;bit<12;++bit)
            if (b->data[b->stride*(48*1920+48+96*bit)]>192) logical|=1<<bit;
    }
    int LockLooperWithTimeout(int) const { return mode=="view_lock"?B_ERROR:B_OK; }
    void UnlockLooper() {}
    void Sync() { ++syncs; }
};
struct BWindow {
    VideoView* view=nullptr;
    BWindow(BRect,const char*,int,int,int) { ++windows; }
    virtual ~BWindow() { delete view; --windows; }
    virtual bool QuitRequested() { return false; }
    void AddChild(VideoView* v) { view=v; v->owner=this; }
    int Run() const { return mode=="close_panel_unstarted" ? B_ERROR:B_OK; }
    bool Lock() const { return true; }
    void Unlock() {}
    void Show() {}
    void Quit() { delete this; }
    BRect Bounds() const { return {0,0,1279,719}; }
};
struct entry_ref {};
int get_ref_for_path(const char* path,entry_ref*) {
    const std::string name=fps ? std::to_string(fps) : "reference";
    assert(path=="/boot/system/data/n150-av-"+name+".mkv");
    return mode=="missing_clip" ? B_ERROR:B_OK;
}
struct FilePlaylistItem {
    inline static int serial=0;
    int id;
    explicit FilePlaylistItem(entry_ref) : id(++serial) {}
};
struct PlaylistItemRef {
    std::unique_ptr<FilePlaylistItem> item;
    PlaylistItemRef(FilePlaylistItem* p,bool) : item(p) {}
    bool IsSet() const { return bool(item); }
};
struct EventQueue {
    static bool CreateDefault() { ++queues; return true; }
    static void DeleteDefault() { --queues; }
};
int wait_for_thread(int,status_t* s) { *s=0; return B_OK; }
// Model the outer qualification watchdog. The actual closeEntry invokes
// the existing complete closeOwned method against the endpoint doubles.
static int32 (*cleanupEntry)(void*);
static void* cleanupContext;
static bool cleanupStarted,cleanupActive;
static unsigned cleanupWaits;
static bigtime_t cleanupEnd;
thread_id spawn_thread(int32 (*entry)(void*),const char* name,int priority,void* context) {
    assert(!cleanupEntry && !strcmp(name,"N150 suite close") && priority==B_NORMAL_PRIORITY);
    if (mode=="close_spawn_fail") return B_ERROR;
    cleanupEntry=entry;cleanupContext=context;
    return 17;
}
status_t resume_thread(thread_id thread) {
    assert(thread==17 && cleanupEntry && !cleanupStarted);
    if (mode=="close_resume_fail") return B_ERROR;
    cleanupStarted=true;return B_OK;
}
status_t wait_for_thread_etc(thread_id thread,uint32_t flags,bigtime_t end,status_t* result) {
    assert(thread==17 && flags==B_ABSOLUTE_TIMEOUT && cleanupStarted);
    if (!cleanupWaits++) {cleanupEnd=end;assert(end-now==10000000);}
    else assert(end==cleanupEnd);
    if (mode=="close_timeout" || mode=="close_interrupt_timeout") {
        assert(workers && windows && nodes && refs && queues);
        now=end;
        fprintf(stderr,"N150_CLOSE_MODEL quarantine=1 deadline=%lld owned_graph=1\n",(long long)end);
        return mode=="close_timeout" ? B_TIMED_OUT:B_INTERRUPTED;
    }
    if (mode=="close_interrupt_recover" && cleanupWaits==1) {
        now+=1;return B_INTERRUPTED;
    }
    cleanupActive=true;
    *result=cleanupEntry(cleanupContext);
    cleanupActive=false;
    return B_OK;
}
struct Controller {
    inline static Controller* active=nullptr;
    N150PlaybackTrace* trace=N150PlaybackTrace::Create();
    int frame=0;
    bool playing=false;
    VideoView* view=nullptr;
    Controller() { assert(!active); active=this; ++workers; }
    ~Controller() { --workers; active=nullptr; }
    auto PlaybackTrace() { return trace; }
    bool Lock() { return !(cleanupActive && mode=="close_worker_fail"); }
    void Unlock() {}
    void SetVolume(float v) { assert(v==0.25f); }
    void SetVideoTarget(void*) {}
    void SetVideoView(VideoView* v) { view=v; }
    int Thread() { return 1; }
    int PostMessage(int) {
        trace->Record("CLOSE");
#ifdef N150_TEST_VLD_MINUTE
        minute_close();
#endif
        delete this;
        return B_OK;
    }
    int SetTo(const PlaylistItemRef& item) {
        trace->Record("OPEN_REQUEST",-1,-1,0,-1,item.item->id);
#ifdef N150_TEST_VLD_MINUTE
        minute_open();
#endif
        trace->Record("OPEN_RESULT",-1,now);
        frame=0;
        return mode=="bad_clip"?B_ERROR:B_OK;
    }
    void GetSize(int* width,int* height) { *width=mode=="wrong_size" ? 1280:1920; *height=1080; }
    bigtime_t TimeForFrame(unsigned frames) {
        return frames*1000000/(mode=="wrong_rate" ? 25:fps);
    }
    int GetEncodedAudioFormat(media_format* fmt) {
        if (mode=="wrong_pcm") fmt->u.raw_audio.frame_rate=44100;
        return B_OK;
    }
    int AudioTrackCount() { return 1; }
    int VideoTrackCount() { return 1; }
    void Play() { playing=true; trace->Record("STATE",-1,0,0,0,1); }
    void Pause() {
        playing=false;
        trace->Record("STATE",-1,0,0,0,0);
        trace->Record("VIDEO_STATE",2,now,0,0,0);
    }
    int SetFramePosition(int n) {
        frame=n;
        trace->Record("SEEK",-1,-1,0,-1,n);
        trace->Record("SEEK_HANDLED",-1,-1,0,-1,n);
        return n;
    }
    bool SampleAudioPath(int,int,media_source& src,media_destination& dest) {
        src.id=4; dest.id=5; return true;
    }
    void advance(bigtime_t until) {
#ifdef N150_TEST_VLD_MINUTE
        static BBitmap pic(4);
#else
        static BBitmap pic(2);
#endif
        while (playing && 1000000+int64_t(frame)*1000000/fps<until) {
            const int index=frame++;
            now=1000000+int64_t(index)*1000000/fps;
            const auto dt=1000000+int64_t(frame)*1000000/fps-now;
            const int first=int(5*fps/2), end=first+int(60*fps);
            // The test minute starts exactly 2.5 seconds after open.
            // Move the audio label 240 samples later during the final second.
            const int skew=mode=="drift" && index>=end-int(fps) ? 240:0;
            if (mode=="muted" || (mode=="partial" && index>=300)
                || (mode=="edge_gap" && index>=first && index<first+int(3*fps/4))
                || (mode=="gap" && index>=300 && index<315))
                trace->Record("AUDIO_SILENCE");
            else
#ifdef N150_TEST_VLD_MINUTE
                trace->Record("AUDIO_SAMPLE",2,now,dt,now-2000,minute_audio(index)+skew);
#else
                trace->Record("AUDIO_SAMPLE",2,now,dt,now-2000,index*(48000/fps)+skew);
#endif
            if ((mode=="delay" && (index==160 || index==162))
                || (mode=="edges" && ((index>=first && index<first+2)
                    || (index>=end-3 && index<end)))) {
                trace->Record("VIDEO_SKIP");
                continue;
            }
#ifdef N150_TEST_VLD_MINUTE
#ifdef N150_SUITE_AV_MODEL
            pic.set(index);
#endif
            minute_frame(index,pic.data.data(),pic.data.size());
#else
            if (mode=="delay" && index==200) pic.set(index-1);
            else pic.set(index);
#endif
            N150PlaybackTrace::VideoPTS()=now;
            trace->Record("BITMAP_STAGE",2,now,pic.BitsLength(),now,index&1);
            view->SetBitmap(&pic);
            trace->Record("BITMAP_CALL",2,now,0,now,index&1);
            trace->Record("AUDIO",2,now,dt,now-2000);
        }
        now=until;
    }
    void tick() {
        if (!playing) return;
        static BBitmap pic(2);
        int delta=(frame%40==2 || frame%40==3) ? -1:0;
        pic.set(frame+delta);
        N150PlaybackTrace::VideoPTS()=now;
        trace->Record("AUDIO_SAMPLE",2,now,40000,now-2000,frame*1920);
        view->SetBitmap(&pic);
        ++frame;
    }
};
void snooze(bigtime_t delay) {
    if (Controller::active && fps) {
        Controller::active->advance(now+delay);
        return;
    }
    if (Controller::active) Controller::active->tick();
    now+=delay;
}
#include "N150AVPlayback.h"

#ifdef N150_SUITE_AV_MODEL
// Synthetic worker for the Linux shell/ZIP fixture only. No FFmpeg or GPU.
extern "C" void minute_open()
{
    const int worker=getpid()+1;
    assert(n150_av::n150_capture_av_v1(0,0,0,0));
    assert(n150_av::n150_capture_av_v1(1,worker,0,0));
    fprintf(stderr,"N150_MEDIAKIT open=OK codec=AVC_IP worker=%d output=RAM submit=NOT_RUN\n",worker);
}
extern "C" int64_t minute_audio(unsigned index) { return index*800; }
extern "C" void minute_frame(unsigned index,uint8_t*,unsigned)
{
    assert(n150_av::n150_capture_av_v1(4,getpid()+1,index+1,((index*1000+30)/60)*1000));
}
extern "C" void minute_close()
{
    assert(n150_av::n150_capture_av_v1(2,getpid()+1,3780,11757312000ULL));
    fprintf(stderr,"N150_MEDIAKIT source=private-va frames=3780 ram_bytes=11757312000 close=OK\n");
}
#endif

int main(int argc,char** argv)
{
    mode=argc>=2?argv[1]:"ok";
    fps=argc>2 ? unsigned(atoi(argv[2])) : 0;
    for (int stride : {2,4}) {
        BBitmap pic(stride);
        for (int frame=0;frame<600;++frame) {
            pic.set(frame);
            assert(n150_av::label(pic.data.data(),pic.BitsLength(),pic.BytesPerRow(),stride)==frame);
        }
        pic.set(600);
        assert(n150_av::label(pic.data.data(),pic.BitsLength(),pic.BytesPerRow(),stride)==-1);
        assert(n150_av::label(pic.data.data(),pic.BitsLength()-1,pic.BytesPerRow(),stride)==-1);
    }
    if (fps==24 || fps==30 || fps==60) {
        for (int stride : {2,4}) {
            BBitmap pic(stride);
            for (unsigned frame=0;frame<fps*65;++frame) {
                pic.set(frame);
                assert(n150_av::label(pic.data.data(),pic.BitsLength(),pic.BytesPerRow(),
                    stride,fps)==int(frame));
            }
            pic.set(fps*65);
            assert(n150_av::label(pic.data.data(),pic.BitsLength(),pic.BytesPerRow(),stride,fps)==-1);
        }
    }
#ifdef N150_TEST_VLD_MINUTE
#ifdef N150_SUITE_AV_MODEL
    assert(fps==60 && (mode=="ok" || mode=="partial"));
#else
    assert(fps==60 && mode=="ok");
#endif
    const int rc=n150_av::run(fps,true);
#else
    const int rc=n150_av::run(fps,mode=="missing_worker");
#endif
    assert(!(nodes || refs || queues || windows || workers));
    if (mode=="ok") {
        assert(syncs==(fps ? fps*63 : 400));
        assert(reads==(fps ? 2 : 0));
    }
    return rc;
}
