// SPDX-License-Identifier: MIT
// Controlled Renku v1 Reply tests. No VA device. Linux host libavutil.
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

static int worker(bool copy=false)
{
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
    if (argc==2 && !strcmp(argv[1],"--copy-hevc")) return worker(true);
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
    puts("PASS v3 NV12/P010, stale serial, wrong ABI, wrong length and truncated completion refused");
#endif
    av_frame_free(&frame);
    std::puts("PASS v1 payload and allocation checks, NV12/P010, row padding, truncated Y/UV, VA zero to token 2");
}

// posix_spawn clears the child's environment. As in client.cpp, this
// sandbox cannot perform the process inspection required by LeakSanitizer.
extern "C" const char* __asan_default_options() { return "detect_leaks=0"; }
