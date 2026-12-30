// SPDX-License-Identifier: MIT
// Include the staged MediaPlayer methods unchanged. Model only the track,
// factory, image registry and roster endpoints.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <new>
#define N150_DIRECT_PRODUCER
#include "N150DirectSlot.h"
using namespace std;
using uint8=uint8_t;
using uint32=uint32_t;
using uint64=uint64_t;
using int32=int32_t;
using int64=int64_t;
using bigtime_t=int64;
using status_t=int;
using color_space=int;
#define B_PRId16 "d"
#define B_PRId32 "u"
#define B_PRId64 "ld"
#define TRACE(...)
#define CALLED()
#define max_c max
#define min_c min
enum { B_OK=0, B_ERROR=-1, B_BAD_VALUE=-2, B_NO_INIT=-3, B_NO_MEMORY=-4,
    B_MEDIA_BAD_FORMAT=-5, B_LAST_BUFFER_ERROR=-6 };
enum { B_NO_COLOR_SPACE, B_YCbCr422, B_RGB32, B_RGBA32, B_RGB24, B_RGB16, B_RGB15, B_MEDIA_RAW_AUDIO };
struct media_video_display_info {
    int format=0;
    uint32 line_width=0, line_count=0, bytes_per_row=0;
};
struct media_raw_video_format { media_video_display_info display; uint32 last_active=0; };
struct media_raw_audio_format {
    enum { B_AUDIO_SIZE_MASK=15 };
    float frame_rate=48000;
    uint32 channel_count=2, format=2;
    size_t buffer_size=2048;
};
struct media_format {
    int type=0;
    struct {
        media_raw_video_format raw_video;
        struct { media_raw_video_format output; } encoded_video;
        media_raw_audio_format raw_audio;
    } u;
    void Clear() { *this={}; }
};
struct media_header { bigtime_t start_time; };
void n150ObserveRead(void*, int64, const media_header&) {}
static const char* color_space_to_string(int) { return "model"; }

struct BMediaTrack {
    bool audio=false, shortRow=false;
    int attempts=0, packets=0, firstError=B_OK;
    media_raw_audio_format pcm;
    status_t EncodedFormat(media_format* out) {
        out->u.encoded_video.output.display={B_NO_COLOR_SPACE,8,2,0};
        return B_OK;
    }
    status_t DecodedFormat(media_format* out) {
        ++attempts;
        if (audio) {
            out->type=B_MEDIA_RAW_AUDIO;
            out->u.raw_audio=pcm;
            return firstError;
        }
        // An unsupported format is refused before consuming any bytes.
        if (attempts==1 && firstError==B_MEDIA_BAD_FORMAT) return firstError;
        ++packets;
        if (attempts==1 && firstError!=B_OK) return firstError;
        out->u.raw_video.display={B_RGB32,8,2,shortRow?16u:32u};
        out->u.raw_video.last_active=1;
        return B_OK;
    }
    int64 CountFrames() { return 100; }
    int64 CurrentFrame() { return packets; }
    int ReadFrames(void* data,int64* frames,media_header* h) {
        assert(*frames==1);
        memset(data,packets,64);
        h->start_time=(packets-1)*33333;
        return B_OK;
    }
};
struct MediaTrackVideoSupplier {
    BMediaTrack* fVideoTrack;
    media_format fFormat{};
    uint8* fCachedFrame=nullptr;
    uint8* fFitBuffer=nullptr;
    size_t fCachedFrameSize=0, fFitBufferSize=0;
    int64 fPerformanceTime=0, fCurrentFrame=0;
    explicit MediaTrackVideoSupplier(BMediaTrack* v):fVideoTrack(v){}
    ~MediaTrackVideoSupplier(){ delete[] fCachedFrame; delete[] fFitBuffer; }
    status_t _SetDecodedFormat(uint32,uint32,color_space,uint32);
    status_t _SwitchFormat(color_space,uint32);
    status_t ReadFrame(void*,bigtime_t*,const media_raw_video_format&,bool&);
};
struct AudioReader { status_t InitCheck()const { return B_OK; } };
struct AudioTrackSupplier:AudioReader {
    virtual status_t InitCheck()const=0;
    virtual ~AudioTrackSupplier()=default;
};
constexpr int kBehindBufferCount=10;
static bool cache=true;
static int live=0;
struct MediaTrackAudioSupplier:AudioTrackSupplier {
    BMediaTrack* fMediaTrack;
    media_format fFormat{};
    char* fBuffer=nullptr;
    bool fHasKeyFrames=false;
    int64 fCountFrames=0;
    struct Buffers { int CountItems()const{ return cache?12:0; } } fBuffers;
    MediaTrackAudioSupplier(BMediaTrack* track,int):fMediaTrack(track){++live; _InitFromTrack();}
    ~MediaTrackAudioSupplier() override { delete[] fBuffer; --live; }
    status_t InitCheck()const override;
    void _InitFromTrack();
    void _AllocateBuffers(){}
};
struct MediaFileTrackSupplier {
    struct Tracks { BMediaTrack audio; BMediaTrack* ItemAt(int n){return n==0?&audio:nullptr;} } fAudioTracks;
    AudioTrackSupplier* CreateAudioTrackForIndex(int32);
};
#if PRIVATE
using image_id=int;
constexpr const char* paths[]={"","/boot/system/add-ons/media/plugins/ffmpeg",
    "/boot/system/data/n150-direct/ffmpeg", "/boot/home/add-ons/media/plugins/ffmpeg",
    "/boot/system/add-ons/media/plugins/raw_decoder", "/boot/home/add-ons/media/plugins/raw_decoder"};
struct entry_ref {
    int n;
    bool operator==(const entry_ref& r)const{return n==r.n;}
};
struct image_info { const char* name; };
int get_image_info(int n,image_info* i){
    if(n<1||n>5) return -1;
    i->name=paths[n]; return B_OK;
}
int get_ref_for_path(const char* p, entry_ref* out){
    for(int n=1;n<6;++n) if(!strcmp(p,paths[n])) { out->n=n; return B_OK; }
    return -1;
}
int original=1, loads=0;
int load_add_on(const char* path) {
    ++loads;
    if(!strcmp(path,paths[2])) return -4;
    assert(!strcmp(path,paths[1])); return original;
}
#include "N150PrivatePlugin.h"
enum { B_PHYSICAL_OUTPUT=1, B_BUFFER_CONSUMER=2, B_TIME_SOURCE=4, NODE_KIND_NO_REFCOUNTING=8, TIME_SOURCE=9 };
struct media_node { int node; uint64 kind; };
struct dormant_node_info { int addon; };
struct BPath { const char* path=nullptr; const char* Path()const{return path;} };
static int sequence=0;
struct Database {
    int FindAddOnPath(BPath* p,int n) {
        assert(n==42);
        if(sequence==3) return -1;
        p->path=sequence==1?"/boot/home/add-ons/media/hmulti_audio.media_addon":
            "/boot/system/add-ons/media/hmulti_audio.media_addon";
        return B_OK;
    }
} db, *gDormantNodeManager=&db;
struct BMediaRoster {
    int releases=0;
    bool held=false;
    int GetNode(int type,media_node* n){
        assert(type==TIME_SOURCE&&!held);
        if(sequence==6) return -1;
        *n={27,sequence==5?4u:7u};
        held=true; return B_OK;
    }
    int GetDormantNodeFor(media_node n,dormant_node_info* d){
        assert(held&&n.node==27&&sequence!=5);
        d->addon=42; return sequence==2?-1:B_OK;
    }
    int ReleaseNode(media_node n){ assert(n.node==27&&held); held=false; ++releases; return B_OK; }
    status_t GetTimeSource(media_node*);
};
#define MediaRosterEx(x) (x)
#endif
#include "routes.inc"

int main() {
    BMediaTrack video;
    MediaTrackVideoSupplier v(&video);
    assert(v._SwitchFormat(0,0)==B_OK && video.attempts==1);
    uint8 data[80];
    memset(data,0x55,sizeof(data));
    auto target=v.fFormat.u.raw_video;
    target.display.bytes_per_row=40;
    bool cached=false;
    bigtime_t pts=-1;
    assert(v.ReadFrame(data,&pts,target,cached)==B_OK);
    assert(video.attempts==(PRIVATE?1:2) && pts==(PRIVATE?0:33333));
    for(unsigned i=0;i<80;i++)
        assert(data[i]==(i%40<32?video.attempts:0));
    BMediaTrack failed;
    failed.firstError=B_ERROR;
    MediaTrackVideoSupplier f(&failed);
    assert(f._SwitchFormat(0,0)==(PRIVATE?B_ERROR:B_OK));
    assert(failed.packets==(PRIVATE?1:2));
    BMediaTrack refusal;
    refusal.firstError=B_MEDIA_BAD_FORMAT;
    MediaTrackVideoSupplier r(&refusal);
    assert(r._SwitchFormat(0,0)==B_OK && refusal.attempts==2 && refusal.packets==1);
    MediaFileTrackSupplier tracks;
    auto& a=tracks.fAudioTracks.audio;
    a.audio=true;
    a.firstError=B_NO_INIT;
    auto* absent=tracks.CreateAudioTrackForIndex(0);
    assert((absent==nullptr)==bool(PRIVATE));
    delete absent;
    a.firstError=B_OK;
    auto* valid=tracks.CreateAudioTrackForIndex(0);
    assert(valid && valid->InitCheck()==B_OK);
    delete valid;
    assert(!live);
#if PRIVATE
    BMediaTrack shortRow;
    shortRow.shortRow=true;
    MediaTrackVideoSupplier invalid(&shortRow);
    assert(invalid._SwitchFormat(0,0)==B_MEDIA_BAD_FORMAT && shortRow.attempts==1);
    for(int i=0;i<7;++i) {
        a.pcm={};
        if(i==0) a.pcm.frame_rate=0;
        if(i==1) a.pcm.channel_count=0;
        if(i==2) a.pcm.buffer_size=3;
        if(i==3) a.pcm.format=0;
        if(i==4) a.pcm.frame_rate=numeric_limits<float>::quiet_NaN();
        if(i==5) a.pcm.buffer_size=INT32_MAX;
        cache=i!=6;
        assert(!tracks.CreateAudioTrackForIndex(0) && !live);
    }
    assert(n150MatchesPlugin({1},2)&&n150MatchesPlugin({1},1)&&n150MatchesPlugin({3},3));
    assert(!n150MatchesPlugin({3},2)&&!n150MatchesPlugin({1},3)&&!n150MatchesPlugin({4},5));
    assert(!n150MatchesPlugin({4},-1)&&!strcmp(n150DecoderImage(4),"raw_decoder"));
    assert(!strcmp(n150DecoderImage(5),"other")&&!strcmp(n150DecoderImage(2),"private_ffmpeg"));
    setenv("RENKU_N150_PRIVATE_VA","auto-direct",1);
    unsetenv("RENKU_N150_VAAPI_DEVICE");
    assert(n150LoadRegisteredPlugin({1},paths[1])==1);
    setenv("RENKU_N150_VAAPI_DEVICE","custom",1);
    assert(n150LoadRegisteredPlugin({1},paths[1])==1);
    original=-7;
    assert(n150LoadRegisteredPlugin({1},paths[1])==-7);
    assert(n150_direct_probe_plugin_v1()<0);
    setenv("RENKU_N150_PRIVATE_VA","direct",1);
    assert(n150LoadRegisteredPlugin({1},paths[1])==-4&&loads==8);
    BMediaRoster roster;
    for(sequence=0;sequence<7;++sequence) {
        media_node clock{};
        if(sequence==4) gDormantNodeManager=nullptr;
        assert(roster.GetTimeSource(&clock)==(sequence==6?-1:B_OK));
        assert(!roster.held && roster.releases==min(sequence+1,6));
        if(sequence<6) assert(clock.kind&NODE_KIND_NO_REFCOUNTING);
    }
#endif
    printf("HOST_PLAYER_ROUTE private=%u stride_first_pts=%ld failed_attempts=%d invalid_audio_rejected=%d "
        "registry=MOCK clock=MOCK hardware=NOT_RUN\n", PRIVATE, pts, failed.attempts, PRIVATE?8:0);
}
