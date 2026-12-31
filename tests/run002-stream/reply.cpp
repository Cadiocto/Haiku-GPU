// SPDX-License-Identifier: MIT
// Controlled Renku v1 Reply tests. No VA device. Linux host libavutil.
#ifdef N150_STAGED_COPY
#define N150_DIRECT_PRODUCER 1
#include "Run002VideoPump.h"
#endif
#include "Run002StreamClient.h"
#include <cassert>
#include <cstdio>
using namespace n150_stream;

// Read accounting is independent of Client::downloaded(), which only
// increments *after* reading a complete frame. Count buffer allocation too.
static size_t readBytes=0,allocated=0,maxRead=0,readCalls=0;
extern "C" ssize_t __real_read(int,void*,size_t);
extern "C" ssize_t __wrap_read(int fd,void* data,size_t n)
{
    const ssize_t rc=__real_read(fd,data,n);
    if (rc>0) {
        ++readCalls;
        readBytes+=size_t(rc);
        if (n>maxRead) maxRead=n;
    }
    return rc;
}
extern "C" int __real_av_frame_get_buffer(AVFrame*,int);
extern "C" int __wrap_av_frame_get_buffer(AVFrame* frame,int align)
{
    ++allocated;
    return __real_av_frame_get_buffer(frame,align);
}

enum Case : uint8_t { Valid=0, Last, Empty, Invalid, Truncated, Serial, Depth, Valid10, ZeroVA, HD8, HD10, PartialY, PartialUV, Count };

#ifdef N150_STAGED_COPY
enum Late : uint8_t { Grow=Count, Shrink, Flip10, Flip8, OldDone, ShortDone, Closed, ExitError, LateEnd };

// Three good frames, then change one field on an otherwise coherent reply.
// A v3 Close failure may become visible only after a successful wire ACK.
static int lateWorker(Pipe& p,uint8_t sample)
{
    const auto emit=[](int f,const void* ptr,size_t n){return send(f,ptr,n,MSG_NOSIGNAL);};
    for (unsigned seq=2;seq<=5;++seq) {
        Request q{};
        if (!p.start() || !p.receive(&q,sizeof(q))) return 0;
        assert(q.abi==copyVersion && q.serial==seq);
        const bool late=seq==5;
        Reply r{};
        r.abi=copyVersion;
        r.serial=seq;
        if (late && sample>=Closed) {
            assert(q.op==Close);
            r.status=sample==Closed ? Failed:Success;
            assert(p.transmit(&r,sizeof(r),emit));
            return sample==ExitError ? 4:0;
        }
        assert(q.op==Receive);
        r.status=Frame;
        r.width=late && sample==Grow ? 48:32;
        r.height=late && sample==Shrink ? 16:32;
        r.depth=(sample==Flip8 ? !late:sample==Flip10 && late) ? 10:8;
        r.bytes=r.width*r.height*3/2*(r.depth==10 ? 2:1);
        r.stamp=(seq-2)*40000;
        r.surface=1; // legitimate pool reuse
        uint8_t planes[48*32*3];
        memset(planes,int(seq),sizeof(planes));
        CopyDone done{seq-uint64_t(late && sample==OldDone),copyVersion,r.bytes};
        if (!p.transmit(&r,sizeof(r),emit) || !p.transmit(planes,r.bytes,emit)
            || !p.transmit(&done,sizeof(done)-unsigned(late && sample==ShortDone),emit)) return 0;
    }
    return 0;
}

static void lateTrials(AVFrame* out)
{
    for (uint8_t sample=Grow;sample<LateEnd;++sample) {
        AVCodecContext ctx{};
        ctx.codec_id=AV_CODEC_ID_HEVC;
        ctx.width=ctx.height=32;
        ctx.pkt_timebase={1,1000000};
        ctx.extradata=&sample;
        ctx.extradata_size=1;
        Client client;
        assert(client.launch(ctx,true,n150_direct::copyHcpIp));
        const int pitch=sample==Flip8 ? 64:32;
        for (int i=0;i<3;++i) {
            assert(client.receive(out)==0 && out->pts==i*40000 && out->width==32 && out->height==32);
            assert(out->format==(sample==Flip8 ? AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12));
        }
        AVFrame* shown=av_frame_clone(out);
        assert(shown);
        readBytes=allocated=0;
        if (sample<Closed) {
            assert(client.receive(out)==AVERROR(EIO) && !out->data[0] && !out->data[1]);
            assert(allocated==unsigned(sample==OldDone || sample==ShortDone));
            if (sample<OldDone) assert(readBytes==sizeof(Reply));
            const auto prior=readBytes;
            assert(client.receive(out)==AVERROR(EIO) && readBytes==prior && !out->data[0]);
        }
        assert(!client.stop() && !client.active() && client.selected());
        assert(!client.stop() && !client.seek(ctx) && !client.launch(ctx,true,n150_direct::copyHcpIp));
        assert(client.frames()==3 && client.downloaded()==3u*unsigned(pitch)*48u);
        assert(!client.pending() && !client.active() && client.selected());
        assert(shown->pts==80000);
        for (int i=0;i<2;++i) for (int y=0;y<(32>>i);++y)
            for (int x=0;x<pitch;++x) assert(shown->data[i][y*shown->linesize[i]+x]==4);
        av_frame_free(&shown);
    }
    puts("PASS v3 3 good then 8 late faults, previous Y+UV intact, no reissue or reopen");
}

// Exercise the real v2 Client against an isolated metadata-only child.
// The real Scope and TrackRead own every successful synchronous claim.
enum DirectCase : uint8_t {
    DirectClean=0, DirectGrow, DirectShrink, DirectFlip10, DirectFlip8,
    DirectCloseFailed, DirectExitError, DirectOpenRefused, DirectCount
};

// EOF is only a codec result, not evidence that the worker released its
// pool. Test the actual Client + VideoPump using the existing child socket.
enum EosCase : uint8_t { EosClean=100, EosFailed, EosExit, EosAbsent, EosStale };
static int eosWorker(Pipe& p,uint32_t abi,uint8_t sample,unsigned depth)
{
    const auto emit=[](int f,const void* ptr,size_t n){return send(f,ptr,n,MSG_NOSIGNAL);};
    const bool direct=abi==n150_direct::version;
    const bool sent=sample>=EosClean+5;
    const unsigned fault=(sample-EosClean)%5;
    unsigned serial=2;
    Request q{};
    auto receive=[&](uint32_t op) {
        return p.start() && p.receive(&q,sizeof(q)) && q.op==op
            && q.serial==serial++ && q.abi==abi;
    };
    auto status=[&](uint32_t code,bool stale=false) {
        Reply r{};
        r.abi=abi;
        r.serial=q.serial-unsigned(stale);
        r.status=code;
        return p.transmit(&r,sizeof(r),emit);
    };
    if (!receive(Receive)) return 4;
    Reply r{};
    r.abi=abi;
    r.serial=q.serial;
    r.status=Frame;
    r.width=r.height=32;
    r.depth=depth;
    r.surface=direct ? 0:1;
    r.bytes=direct ? 0:32*32*3/(depth==10 ? 1:2);
    if (!p.transmit(&r,sizeof(r),emit)) return 4;
    if (direct) {
        if (!receive(n150_direct::present) || !status(Success)) return 4;
    } else {
        uint8_t planes[32*32*3]{};
        memset(planes,0x55,sizeof(planes));
        CopyDone done{r.serial,abi,r.bytes};
        if (!p.transmit(planes,r.bytes,emit) || !p.transmit(&done,sizeof(done),emit)) return 4;
    }
    if (!receive(Receive) || !status(sent ? Again:End)) return 4;
    if (sent && (!receive(Drain) || !status(End))) return 4;
    if (!receive(Close)) return 4;
    if (fault==3) return 0; // missing response
    if (!status(fault==1 ? Failed:Success,fault==4)) return 4;
    return fault==2 ? 4:0;
}

static void eosTrial(AVFrame* out,unsigned route,uint8_t sample)
{
    const uint32_t modes[]={0,n150_direct::copyHighIp,n150_direct::copyHcpIp,
        n150_direct::copyVp9_8,n150_direct::copyVp9_10};
    const auto codec=route==1 ? AV_CODEC_ID_H264:route>=3 ? AV_CODEC_ID_VP9:AV_CODEC_ID_HEVC;
    const int depth=route==4 ? 10:8;
    const auto profile=route==4 ? AV_PROFILE_VP9_2:route==3 ? AV_PROFILE_VP9_0:
        route==1 ? AV_PROFILE_H264_HIGH:AV_PROFILE_HEVC_MAIN;
    AVCodecContext ctx{};
    ctx.codec_id=codec;
    ctx.profile=profile;
    ctx.width=ctx.height=32;
    ctx.pkt_timebase={1,1000000};
    ctx.extradata=&sample;
    ctx.extradata_size=1;
    Client client;
    assert(route<5 && client.launch(ctx,true,modes[route]));
    Run002VideoPump pump;
    unsigned loads=0,accepted=0;
    auto pull=[&] {
        return pump.Pull([&] { return client.receive(out); },
            [&] { ++loads; return Run002Chunk::End; },
            [&](bool end) { assert(end); return client.sendPacket(nullptr); },
            [&] { ++accepted; });
    };
    auto first=[&] {
        assert(pull()==Run002PumpResult::Frame && !loads && !accepted && client.frames()==1);
        assert(out->width==32 && out->height==32);
        if (!route) {
            assert(client.pending() && !out->data[0] && !out->data[1]);
            int storage=0;
            auto clock=[](void*) -> int64_t { return 80000; };
            n150_direct::Scope owner(&storage,&storage,80000,clock);
            n150_direct::TrackRead read(&storage,&storage);
            assert(client.present(&storage,out->pts) && read.claimed() && !client.pending());
        } else {
            assert(out->format==(depth==10 ? AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12)
                && out->data[0][0]==0x55 && out->data[1][0]==0x55);
        }
    };
    first();
    const unsigned original=sample;
    const bool success=(sample-EosClean)%5==0;
    const bool sent=sample>=EosClean+5;
    const auto ended=pull();
    fprintf(stderr,"EOS route=%u sample=%u ended=%d active=%d selected=%d frames=%llu\n",
        route,original,int(ended),client.active(),client.selected(),(unsigned long long)client.frames());
    assert(ended==(success ? Run002PumpResult::End:Run002PumpResult::CodecError));
    assert(!client.active() && client.selected() && !client.pending() && !out->data[0]
        && client.frames()==1 && client.downloaded()==(route ? 32u*32*3/(depth==10 ? 1:2):0)
        && loads==unsigned(sent) && !accepted);
    int status=0;
    assert(waitpid(-1,&status,WNOHANG)==-1 && errno==ECHILD); // child actually reaped
    const auto prior=readBytes;
    assert(pull()==ended && client.sendPacket(nullptr)==(success ? AVERROR_EOF:AVERROR(EIO))
        && readBytes==prior && loads==unsigned(sent));
    if (success) {
        // EOF remains selected (no CPU replay), but a real seek may
        // negotiate a new pool once the old PID was reaped.
        assert(!client.launch(ctx,true,modes[route]));
        sample=EosClean;
        assert(client.seek(ctx) && client.active() && client.frames()==0);
        pump={};
        loads=accepted=0;
        first();
        assert(pull()==Run002PumpResult::End && client.stop() && !client.selected());
    } else {
        assert(!client.stop() && !client.stop() && !client.seek(ctx)
            && !client.launch(ctx,true,modes[route]) && client.selected());
    }
}

static int directWorker()
{
    Pipe p(0);
    const auto emit=[](int f,const void* ptr,size_t n){return send(f,ptr,n,MSG_NOSIGNAL);};
    Request q{};
    uint8_t sample=0;
    n150_direct::Track track{};
    assert(p.start() && p.receive(&q,sizeof(q)));
    assert(q.serial==1 && q.abi==n150_direct::version && q.op==Open
        && q.width==32 && q.height==32 && q.codec==2 && q.bytes==1);
    assert(p.receive(&track,sizeof(track)) && track.valid() && p.receive(&sample,1));
    Reply opened{};
    opened.abi=q.abi;
    opened.serial=q.serial;
    opened.status=sample==DirectOpenRefused ? Failed:Success;
    assert(p.transmit(&opened,sizeof(opened),emit));
    if (sample>=EosClean) return eosWorker(p,q.abi,sample,8);
    if (sample==DirectOpenRefused) return 1;

    for (unsigned seq=2;seq<=9;++seq) {
        if (!p.start() || !p.receive(&q,sizeof(q))) return 0;
        assert(q.abi==n150_direct::version && q.serial==seq);
        Reply r{};
        r.abi=q.abi;
        r.serial=seq;
        bool late=seq==8;
        if (q.op==Close) {
            assert(seq==8 && (sample==DirectClean || sample==DirectCloseFailed || sample==DirectExitError));
            r.status=sample==DirectCloseFailed ? Failed:Success;
            assert(p.transmit(&r,sizeof(r),emit));
            return sample==DirectExitError ? 4:0;
        }
        if (seq%2==0) {
            assert(q.op==Receive);
            r.status=Frame;
            r.width=late && sample==DirectGrow ? 48:32;
            r.height=late && sample==DirectShrink ? 16:32;
            r.depth=(sample==DirectFlip8 ? !late:sample==DirectFlip10 && late) ? 10:8;
            r.stamp=(seq/2-1)*40000;
        } else {
            assert(q.op==n150_direct::present && q.pts==int64_t(seq/2-1)*40000 && !q.duration);
            r.status=Success;
        }
        if (!p.transmit(&r,sizeof(r),emit)) return 0;
    }
    return 0;
}

static void directTrial(AVFrame* out,uint8_t sample)
{
    AVCodecContext ctx{};
    ctx.codec_id=AV_CODEC_ID_HEVC;
    ctx.width=ctx.height=32;
    ctx.pkt_timebase={1,1000000};
    ctx.extradata=&sample;
    ctx.extradata_size=1;
    Client client;
    if (sample==DirectOpenRefused) {
        assert(!client.launch(ctx,true) && !client.active() && !client.selected());
        assert(client.stop());
        sample=DirectClean;
    }
    assert(client.launch(ctx,true) && client.selected());
    int storage=0;
    auto clock=[](void*) -> int64_t { return 80000; };
    for (int i=0;i<3;++i) {
        readBytes=allocated=0;
        assert(client.receive(out)==0 && out->pts==i*40000 && out->width==32 && out->height==32);
        assert(client.pending() && !out->data[0] && !out->data[1] && !allocated
            && readBytes==sizeof(Reply));
        n150_direct::Scope owner(&storage,&storage,80000,clock);
        n150_direct::TrackRead read(&storage,&storage);
        assert(client.present(&storage,out->pts) && read.claimed()
            && owner.presented() && !client.pending());
    }
    if (sample>=DirectGrow && sample<=DirectFlip8) {
        readBytes=allocated=0;
        const int rc=client.receive(out);
        fprintf(stderr,"DIRECT_LATE sample=%u rc=%d width=%d height=%d pending=%d frames=%llu\n",
            unsigned(sample),rc,out->width,out->height,client.pending(),(unsigned long long)client.frames());
        assert(rc==AVERROR(EIO) && !client.pending() && !out->data[0] && !out->data[1]
            && !out->width && !out->height && !allocated && readBytes==sizeof(Reply));
        const auto prior=readBytes;
        assert(client.receive(out)==AVERROR(EIO) && readBytes==prior);
    }
    const bool success=sample==DirectClean;
    assert(client.stop()==success);
    const bool selected=client.selected();
    const bool repeat=client.stop();
    fprintf(stderr,"DIRECT_STOP sample=%u selected=%d repeated_stop=%d\n",unsigned(sample),selected,repeat);
    assert(!client.active() && selected==!success && repeat==success);
    assert(client.frames()==3 && !client.downloaded() && !client.pending());
    if (!success) {
        assert(!client.seek(ctx) && !client.launch(ctx,true) && client.selected());
    } else {
        assert(client.launch(ctx,true));
        // A clean reopen has a new pool; stop before any received frame.
        // Our test child expects the three good frames, so drain them.
        for (int i=0;i<3;++i) {
            assert(client.receive(out)==0);
            n150_direct::Scope owner(&storage,&storage,80000,clock);
            n150_direct::TrackRead read(&storage,&storage);
            assert(client.present(&storage,out->pts));
        }
        assert(client.stop() && !client.selected());
    }
}

#endif

static int worker(bool copy=false,unsigned depth=8)
{
    (void)depth;
    Pipe p(0);
    Request request{};
    uint8_t sample=0;
    for (unsigned i=1;i<=3;++i) {
        if (!p.start() || !p.receive(&request,sizeof(request))) return 0;
        assert(request.serial==i && request.abi==(copy ? copyVersion:version));
        Reply reply{};
        reply.abi=request.abi;
        reply.serial=i;
        reply.status=Success;
        if (i==1) {
            assert(request.op==Open && request.bytes==1 && p.receive(&sample,1));
        } else if (i==2) {
            assert(request.op==Receive);
            reply.status=Frame;
            reply.width=sample>=HD8 ? 1920:16;
            reply.height=sample>=HD8 ? 1080:16;
            reply.depth=(sample==Valid10 || sample==HD10) ? 10 : 8;
            reply.bytes=reply.width*reply.height*3/2*(reply.depth==10 ? 2 : 1);
            reply.surface=sample==Last ? UINT32_MAX-1 :
                sample==Empty ? 0 : sample==Invalid ? UINT32_MAX : 1;
            if (sample==ZeroVA) {
                const uint32_t ids[]={23,0,UINT32_MAX-1};
                reply.surface=surfaceToken(0,ids,3);
                assert(reply.surface==2 && surfaceToken(UINT32_MAX-1,ids,3)==3);
            }
            if (!copy) {
                if (sample==Truncated) --reply.bytes;
                if (sample==Serial) ++reply.serial;
                if (sample==Depth) reply.depth=12;
            }
        } else assert(request.op==Close);
        const auto emit=[](int f,const void* ptr,size_t n){return send(f,ptr,n,MSG_NOSIGNAL);};
        if (!p.transmit(&reply,sizeof(reply),emit)) return 0;
#ifdef N150_STAGED_COPY
        if (i==1 && copy && sample>=EosClean) return eosWorker(p,request.abi,sample,depth);
        if (i==1 && copy && sample>=Grow) return lateWorker(p,sample);
#endif
        if (i==2) {
            static uint8_t planes[1920*1080*3];
            const unsigned payload=sample==PartialY ? 1920*1080-1 :
                sample==PartialUV ? reply.bytes-1 : reply.bytes;
            for (unsigned j=0;j<payload;++j) planes[j]=uint8_t(sample+37+j);
            if (!p.transmit(planes,payload,emit) || sample>=PartialY) return 0;
            if (copy) {
                CopyDone done{reply.serial,reply.abi,reply.bytes};
                if (sample==Serial) --done.serial;
                if (sample==Depth) done.abi=version;
                if (sample==Truncated) --done.bytes;
                const auto n=sizeof(done)-unsigned(sample==Last);
                if (!p.transmit(&done,n,emit) || sample==Last) return 0;
            }
        }
    }
    return 0;
}

static void planes()
{
    uint8_t bytes[64]{};
    unsigned at=0,calls=0;
    auto visit=[&](uint8_t* p,size_t size) {
        ++calls;
        for (size_t i=0;i<size;++i) p[i]=uint8_t(++at);
        return true;
    };
    assert(!transferPlane(nullptr,8,8,4,visit));
    assert(!transferPlane(bytes,-1,8,4,visit));
    assert(!transferPlane(bytes,7,8,4,visit));
    assert(!transferPlane(bytes,8,0,4,visit));
    assert(!transferPlane(bytes,8,8,0,visit));
    assert(!transferPlane(bytes,8,8,4097,visit));
    assert(!transferPlane(bytes,8193,8193,1,visit));
    assert(!calls && transferPlane(bytes,8,8,4,visit) && calls==1 && at==32);
    memset(bytes,0xa5,sizeof(bytes));
    at=calls=0;
    assert(transferPlane(bytes,16,8,4,visit) && calls==4 && at==32);
    for (unsigned i=0;i<64;++i)
        assert(bytes[i]==(i%16<8 ? (i/16)*8+i%16+1 : 0xa5));
    calls=0;
    assert(!transferPlane(bytes,16,8,4,[&](uint8_t*,size_t) { return ++calls!=2; }));
    assert(calls==2);
}

int main(int argc,char** argv)
{
    if (argc==2 && !strcmp(argv[1],"--decode")) return worker();
#ifdef N150_STAGED_COPY
    if (argc==2 && (!strcmp(argv[1],"--copy-hevc") || !strcmp(argv[1],"--copy-avc")
        || !strcmp(argv[1],"--copy-vp9-8"))) return worker(true);
    if (argc==2 && !strcmp(argv[1],"--copy-vp9-10")) return worker(true,10);
    if (argc==4 && !strcmp(argv[1],"--eos-case")) {
        const unsigned route=unsigned(atoi(argv[2]));
        const unsigned sample=unsigned(atoi(argv[3]));
        assert(route<5 && sample>=EosClean && sample<EosClean+10);
        AVFrame* out=av_frame_alloc();
        assert(out);
        eosTrial(out,route,uint8_t(sample));
        av_frame_free(&out);
        return 0;
    }
    if (argc==2 && !strcmp(argv[1],"--direct")) return directWorker();
    if (argc==3 && !strcmp(argv[1],"--direct-case")) {
        const unsigned sample=unsigned(atoi(argv[2]));
        assert(sample<DirectCount);
        AVFrame* out=av_frame_alloc();
        assert(out);
        directTrial(out,uint8_t(sample));
        av_frame_free(&out);
        return 0;
    }
#endif
    assert(argc==1);
    planes();
    const uint32_t ids[]={1,0,0,UINT32_MAX};
    assert(!surfaceToken(UINT32_MAX,ids,4) && !surfaceToken(UINTPTR_MAX,ids,1));
    assert(!surfaceToken(0,ids,3) && !surfaceToken(2,ids,2) && !surfaceToken(1,ids,4));
    assert(!surfaceToken(1,nullptr,1) && !surfaceToken(1,ids,0) && !surfaceToken(1,ids,65));
    AVFrame* frame=av_frame_alloc();
    assert(frame);
    for (uint8_t c=0;c<Count;++c) {
        AVCodecContext ctx{};
        ctx.codec_id=AV_CODEC_ID_H264;
        ctx.width=c>=HD8 ? 1920:16;
        ctx.height=c>=HD8 ? 1080:16;
        ctx.pkt_timebase={1,1000000};
        ctx.extradata=&c;
        ctx.extradata_size=1;
        Client client;
        assert(client.launch(ctx));
        readBytes=allocated=maxRead=readCalls=0;
        const int ret=client.receive(frame);
        const bool ok=c==Valid || c==Last || c==Valid10 || c==ZeroVA || c==HD8 || c==HD10;
        assert((ret==0)==ok && client.frames()==(ok ? 1u : 0u));
        const bool ten=c==Valid10 || c==HD10;
        const int pitch=ctx.width*(ten ? 2:1);
        const size_t payload=ok ? pitch*ctx.height*3/2:0;
        const size_t partial=c==PartialY ? 1920*1080-1:c==PartialUV ? 1920*1080*3/2-1:0;
        assert(readBytes==sizeof(Reply)+payload+partial && client.downloaded()==payload);
        assert(allocated==unsigned(ok || partial));
        if (ok) {
            assert(frame->format==(ten ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12));
            unsigned offset=0;
            for (int p=0;p<2;++p) for (int y=0;y<(ctx.height>>p);++y)
                for (int x=0;x<pitch;++x)
                    assert(frame->data[p][y*frame->linesize[p]+x]==uint8_t(c+37+offset++));
            if (c==HD8 || c==HD10) {
                assert(maxRead==size_t(pitch)*ctx.height);
                std::printf("COPYBACK bits=%d bytes=%zu read_calls=%zu largest_request=%zu GPU=NOT_RUN\n",
                            ten ? 10:8,payload,readCalls,maxRead);
            }
        }
        else assert(ret==AVERROR(EIO) && !frame->data[0] && !client.downloaded());
        assert(client.stop()==ok);
        if (c==Invalid)
            std::printf("v1 UINT32_MAX %s, client CPU bytes=%llu\n",
                        ret==0?"ACCEPTED":"REFUSED",(unsigned long long)client.downloaded());
    }
#ifdef N150_STAGED_COPY
    // A worker can lose ownership after sending a complete image. The
    // client may not count it, present it or silently continue to Close.
    const uint8_t trials[]={Valid,Valid10,Serial,Depth,Truncated,Last};
    for (uint8_t sample:trials) {
        AVCodecContext ctx{};
        ctx.codec_id=AV_CODEC_ID_HEVC;
        ctx.width=ctx.height=16;
        ctx.pkt_timebase={1,1000000};
        ctx.extradata=&sample;
        ctx.extradata_size=1;
        Client client;
        assert(client.launch(ctx,true,n150_direct::copyHcpIp));
        const bool ok=sample==Valid || sample==Valid10;
        const unsigned payload=16*16*3/(sample==Valid10?1:2);
        readBytes=allocated=0;
        const auto rc=client.receive(frame);
        assert(rc==(ok ? 0:AVERROR(EIO)) && allocated==1);
        assert(readBytes==sizeof(Reply)+payload+sizeof(CopyDone)-unsigned(sample==Last));
        assert(client.frames()==unsigned(ok) && client.downloaded()==(ok?payload:0));
        assert(ok ? frame->data[0] && frame->data[1]:!frame->data[0] && !frame->data[1]);
        assert(client.stop()==ok);
    }
    lateTrials(frame);
    for (unsigned route=0;route<5;++route)
        for (uint8_t sample=EosClean;sample<EosClean+10;++sample) eosTrial(frame,route,sample);
    puts("PASS private EOF 5 routes x 10 close/receive/drain scenarios; clean EOF no CPU replay, failed teardown not EOS");
    for (uint8_t sample=DirectClean;sample<DirectCount;++sample) directTrial(frame,sample);
    puts("PASS v2 3 good then metadata/Close/exit faults, no false frame or reopen; pre-Open refusal and clean reopen allowed");
    puts("PASS v3 NV12/P010, stale serial, wrong ABI, wrong length and truncated completion refused");
#endif
    av_frame_free(&frame);
    std::puts("PASS v1 payload and allocation checks, NV12/P010, row padding, truncated Y/UV, VA zero to token 2");
}

// posix_spawn clears the child's environment. As in client.cpp, this
// sandbox cannot perform the process inspection required by LeakSanitizer.
extern "C" const char* __asan_default_options() { return "detect_leaks=0"; }
