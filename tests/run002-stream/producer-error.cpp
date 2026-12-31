// SPDX-License-Identifier: MIT
// Test-only endpoints for actual staged Decode, MediaTrack::ReadFrames,
// and producer block. The real Client uses the existing socket subprocess.
#include <initializer_list>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main reply_main
#include "reply.cpp"
#undef main
#pragma GCC diagnostic pop
#define ERROR(...) ((void)0)
using status_t=int32_t;
using int64=int64_t;
using bigtime_t=int64_t;
enum { B_OK=0, B_ERROR=-1, B_NO_INIT=-2, B_BAD_VALUE=-3,
    B_TIMED_OUT=-4, B_LAST_BUFFER_ERROR=-5 };
struct media_decode_info {};
struct media_header { int64_t start_time; size_t size_used; };
struct media_raw_video_format {};
struct AVCodecDecoder {
    Client fRun002Stream;
    bool fCodecInitDone=true,fIsAudio=false;
    Run002VideoPump pump;
    AVFrame* picture=av_frame_alloc();
    bool cpu=true;
    status_t cpuStatus=B_OK;
    unsigned loads=0,frames=0;
    ~AVCodecDecoder() { av_frame_free(&picture); }
    status_t _DecodeAudio(void*,int64*,media_header*,media_decode_info*) { return cpuStatus; }
    status_t _DecodeVideo(void* data,int64* count,media_header* h,media_decode_info*)
    {
        if (cpu) {
            if (cpuStatus==B_OK) { memset(data,0x55,h->size_used=64); *count=1; }
            return cpuStatus;
        }
        auto rc=pump.Pull([&] { return fRun002Stream.receive(picture); },
            [&] { ++loads; return Run002Chunk::End; },
            [&](bool end) { assert(end); return fRun002Stream.sendPacket(nullptr); },
            [] { assert(false); });
        if (rc==Run002PumpResult::End) return B_LAST_BUFFER_ERROR;
        if (rc!=Run002PumpResult::Frame) return B_ERROR;
        h->start_time=picture->pts;
        if (fRun002Stream.pending()) {
            if (!fRun002Stream.present(data,h->start_time)) return B_ERROR;
            h->size_used=0;
        } else {
            assert(picture->data[0] && picture->data[1] && picture->data[0][0]==0x55);
            memset(data,0x55,h->size_used=64);
        }
        *count=1;
        ++frames;
        return B_OK;
    }
    status_t Decode(void*,int64*,media_header*,media_decode_info*);
};
struct BMediaTrack {
    AVCodecDecoder* fDecoder;
    AVCodecDecoder* fRawDecoder=nullptr;
    int64 fCurrentFrame=0;
    bigtime_t fCurrentTime=0;
    int _FrameRate() { return 25; }
    status_t ReadFrames(void*,int64*,media_header*,media_decode_info*);
};
#include "decoder-method.inc"
#include "track-method.inc"

struct Supplier {
    BMediaTrack* track;
    unsigned deletes=0;
    int64 count=-1;
    status_t reported=0;
    status_t FillBuffer(int64,void* data,media_raw_video_format&,bool,bool&)
    {
        n150_direct::TrackRead read(data,data);
        media_header h{};
        count=1;
        return reported=track->ReadFrames(data,&count,&h,nullptr);
    }
    void DeleteCaches() { ++deletes; }
};
struct Buffer {
    uint8_t bytes[64];
    unsigned recycled=0,sent=0;
    Buffer() { memset(bytes,0xa5,sizeof(bytes)); }
    void* Data() { return bytes; }
    void Recycle() { ++recycled; }
};
struct Clock {
    bigtime_t RealTimeFor(bigtime_t,int) { return 0; }
};
static int64_t system_time() { return 0; }
static status_t SendBuffer(Buffer* b,int,int) { ++b->sent; return B_OK; }
struct Produced { status_t err,result,read; bool running; unsigned advanced,recycled,sent; };
static Produced produce(Supplier* fSupplier,Buffer* buffer)
{
    status_t err=B_ERROR,result=B_OK;
    [[maybe_unused]] int32_t fPrivateFailure=B_OK;
    bool running=true;
    unsigned advanced=0;
    int64 playlistFrame=0;
    media_raw_video_format fConnectedFormat;
    struct { int source=0,destination=0; } fOutput;
    media_header header{0,sizeof(buffer->bytes)},*h=&header;
    bool forceSendingBuffer=true,previousDirect=false;
    int playingDirection=1;
    unsigned droppedFrames=0;
    Clock c,*clock=&c;
    do {
#include "producer-body.inc"
        ++advanced;
    } while (false);
    (void)previousDirect;
    return {err,result,fSupplier->reported,running,advanced,buffer->recycled,buffer->sent};
}

static void trial(bool copy,uint8_t sample)
{
    AVCodecDecoder d;
    d.cpu=false;
    AVCodecContext ctx{};
    ctx.codec_id=AV_CODEC_ID_HEVC;
    ctx.width=ctx.height=32;
    ctx.profile=AV_PROFILE_HEVC_MAIN;
    ctx.pkt_timebase={1,1000000};
    ctx.extradata=&sample;
    ctx.extradata_size=1;
    assert(d.fRun002Stream.launch(ctx,true,copy?n150_direct::copyHcpIp:0));
    BMediaTrack track{&d};
    Supplier supplier{&track};
    Buffer first;
    const auto normal=produce(&supplier,&first);
    assert(normal.err==B_OK && normal.advanced==1 && normal.sent==unsigned(copy)
        && normal.recycled==unsigned(!copy) && track.fCurrentFrame==1);
    Buffer final;
    const auto ended=produce(&supplier,&final);
    const bool success=(sample-EosClean)%5==0;
    bool black=true;
    for (auto v:final.bytes) black&=v==0;
    fprintf(stderr,"PRODUCER route=%s sample=%u read=%d err=%d result=%d sent=%u recycled=%u advanced=%u running=%d black=%d\n",
        copy?"copy-v3":"direct-v2",sample,ended.read,ended.err,ended.result,ended.sent,ended.recycled,ended.advanced,ended.running,black);
    assert(!ended.sent && ended.recycled==1 && track.fCurrentFrame==1 && supplier.count==0);
    for (auto v:final.bytes) assert(v==0xa5);
    if (success) {
        assert(ended.read==B_LAST_BUFFER_ERROR && ended.err==B_OK && ended.result==B_OK
            && ended.running && ended.advanced==1 && !supplier.deletes);
        assert(d.fRun002Stream.stop());
    } else {
        assert(ended.read==n150_direct::streamFailure && ended.err==n150_direct::streamFailure
            && ended.result==n150_direct::streamFailure && !ended.running && !ended.advanced
            && supplier.deletes==1 && !d.fRun002Stream.stop());
        d.fCodecInitDone=false;
        assert(d.Decode(nullptr,nullptr,nullptr,nullptr)==n150_direct::streamFailure);
    }
}
static void cpuTrial(status_t status)
{
    AVCodecDecoder d;
    d.cpuStatus=status;
    BMediaTrack track{&d};
    Supplier supplier{&track};
    Buffer b;
    const auto out=produce(&supplier,&b);
    assert(out.read==status && out.err==B_OK && out.result==B_OK && out.running && out.advanced==1);
    const bool skip=status==B_LAST_BUFFER_ERROR || status==B_TIMED_OUT;
    assert(out.sent==unsigned(!skip) && out.recycled==unsigned(skip));
    for (auto v:b.bytes) assert(v==(skip?0xa5:status==B_OK?0x55:0));
    assert(!supplier.deletes);
    assert(track.fCurrentFrame==(status==B_OK?1:0));
}
// Destroy a real Client with a v2 lease still pending. The child models
// the Close protocol only: no VA/GL cancellation or native MediaTrack
// destructor is claimed by this host fixture.
static int producerWorker()
{
    Pipe p(0);
    const auto emit=[](int f,const void* ptr,size_t n){return send(f,ptr,n,MSG_NOSIGNAL);};
    Request q{};
    uint8_t sample=0;
    n150_direct::Track t{};
    assert(p.start() && p.receive(&q,sizeof(q)) && q.op==Open && q.serial==1
        && q.abi==n150_direct::version && q.codec==2 && q.width==32 && q.height==32 && q.bytes==1);
    assert(p.receive(&t,sizeof(t)) && t.valid() && p.receive(&sample,1));
    Reply opened{};
    opened.abi=q.abi; opened.serial=q.serial; opened.status=Success;
    assert(p.transmit(&opened,sizeof(opened),emit));
    if (sample<110) return eosWorker(p,q.abi,sample,8);
    assert(sample<=114 && p.start() && p.receive(&q,sizeof(q))
        && q.op==Receive && q.serial==2);
    Reply frame{};
    frame.abi=q.abi; frame.serial=q.serial; frame.status=Frame;
    frame.width=frame.height=32; frame.depth=8;
    assert(p.transmit(&frame,sizeof(frame),emit));
    assert(p.start() && p.receive(&q,sizeof(q)) && q.op==Close && q.serial==3);
    if (sample==113) return 0;
    Reply closed{};
    closed.abi=q.abi; closed.serial=q.serial-unsigned(sample==114);
    closed.status=sample==111?Failed:Success;
    assert(p.transmit(&closed,sizeof(closed),emit));
    return sample==112?4:0;
}
static void earlyHeld(uint8_t sample)
{
    AVCodecContext ctx{};
    ctx.codec_id=AV_CODEC_ID_HEVC;
    ctx.width=ctx.height=32;
    ctx.pkt_timebase={1,1000000};
    ctx.extradata=&sample;
    ctx.extradata_size=1;
    AVFrame* frame=av_frame_alloc();
    assert(frame);
    fprintf(stderr,"HELD_RELEASE_BEGIN sample=%u\n",sample);
    {
        Client client;
        assert(client.launch(ctx,true) && client.receive(frame)==0 && client.pending()
            && !frame->data[0] && client.frames()==1);
        // Client's destructor invokes Close while the frame is held.
    }
    int status=0;
    assert(waitpid(-1,&status,WNOHANG)==-1 && errno==ECHILD);
    av_frame_free(&frame);
    fprintf(stderr,"HELD_RELEASE_END sample=%u reaped=1 destructor_status=UNOBSERVABLE GPU=NOT_RUN\n",sample);
}
int main(int argc,char** argv)
{
    if (argc==2 && !strcmp(argv[1],"--direct")) return producerWorker();
    if (argc==2) return reply_main(argc,argv);
    if (argc==4 && !strcmp(argv[1],"--case")) {
        trial(atoi(argv[2])!=0,uint8_t(atoi(argv[3])));
        return 0;
    }
    assert(argc==1);
    for (auto status:{B_OK,B_ERROR,B_LAST_BUFFER_ERROR,B_TIMED_OUT}) cpuTrial(status);
    for (bool copy:{false,true})
        for (uint8_t sample=EosClean;sample<EosClean+10;++sample) trial(copy,sample);
    for (uint8_t sample=110;sample<=114;++sample) earlyHeld(sample);
    puts("PASS producer: 20 private terminal scenarios + 4 CPU controls; no fake RGB, failed close preserves status, no frame advance, no GPU");
    puts("PASS held destructor: 5 protocol cases reaped; native ReleaseTrack result NOT_OBSERVED");
}
