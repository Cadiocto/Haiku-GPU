// SPDX-License-Identifier: MIT
// Controlled Renku v1 Reply tests. No VA device. Linux host libavutil.
#include "Run002StreamClient.h"
#include <cassert>
#include <cstdio>
using namespace n150_stream;

// Read accounting is independent of Client::downloaded(), which only
// increments *after* reading a complete frame. Count buffer allocation too.
static size_t readBytes=0,allocated=0;
extern "C" ssize_t __real_read(int,void*,size_t);
extern "C" ssize_t __wrap_read(int fd,void* data,size_t n)
{
    const ssize_t rc=__real_read(fd,data,n);
    if (rc>0) readBytes+=size_t(rc);
    return rc;
}
extern "C" int __real_av_frame_get_buffer(AVFrame*,int);
extern "C" int __wrap_av_frame_get_buffer(AVFrame* frame,int align)
{
    ++allocated;
    return __real_av_frame_get_buffer(frame,align);
}

enum Case : uint8_t { Valid=0, Last, Empty, Invalid, Truncated, Serial, Depth, Valid10, ZeroVA, Count };

static int worker()
{
    Pipe p(0);
    Request request{};
    uint8_t sample=0;
    for (unsigned i=1;i<=3;++i) {
        if (!p.start() || !p.receive(&request,sizeof(request))) return 0;
        assert(request.serial==i && request.abi==version);
        Reply reply{};
        reply.abi=version;
        reply.serial=i;
        reply.status=Success;
        if (i==1) {
            assert(request.op==Open && request.bytes==1 && p.receive(&sample,1));
        } else if (i==2) {
            assert(request.op==Receive);
            reply.status=Frame;
            reply.width=reply.height=16;
            reply.depth=sample==Valid10 ? 10 : 8;
            reply.bytes=16*16*3/2*(reply.depth==10 ? 2 : 1);
            reply.surface=sample==Last ? UINT32_MAX-1 :
                sample==Empty ? 0 : sample==Invalid ? UINT32_MAX : 1;
            if (sample==ZeroVA) {
                const uint32_t ids[]={23,0,UINT32_MAX-1};
                reply.surface=surfaceToken(0,ids,3);
                assert(reply.surface==2 && surfaceToken(UINT32_MAX-1,ids,3)==3);
            }
            if (sample==Truncated) --reply.bytes;
            if (sample==Serial) ++reply.serial;
            if (sample==Depth) reply.depth=12;
        } else assert(request.op==Close);
        const auto emit=[](int f,const void* ptr,size_t n){return send(f,ptr,n,MSG_NOSIGNAL);};
        if (!p.transmit(&reply,sizeof(reply),emit)) return 0;
        if (i==2) {
            uint8_t planes[16*16*3];
            memset(planes,sample+37,sizeof(planes));
            if (!p.transmit(planes,reply.bytes,emit)) return 0;
        }
    }
    return 0;
}

int main(int argc,char** argv)
{
    if (argc==2 && !strcmp(argv[1],"--decode")) return worker();
    assert(argc==1);
    const uint32_t ids[]={1,0,0,UINT32_MAX};
    assert(!surfaceToken(UINT32_MAX,ids,4) && !surfaceToken(UINTPTR_MAX,ids,1));
    assert(!surfaceToken(0,ids,3) && !surfaceToken(2,ids,2) && !surfaceToken(1,ids,4));
    assert(!surfaceToken(1,nullptr,1) && !surfaceToken(1,ids,0) && !surfaceToken(1,ids,65));
    AVFrame* frame=av_frame_alloc();
    assert(frame);
    for (uint8_t c=0;c<Count;++c) {
        AVCodecContext ctx{};
        ctx.codec_id=AV_CODEC_ID_H264;
        ctx.width=ctx.height=16;
        ctx.pkt_timebase={1,1000000};
        ctx.extradata=&c;
        ctx.extradata_size=1;
        Client client;
        assert(client.launch(ctx));
        readBytes=allocated=0;
        const int ret=client.receive(frame);
        const bool ok=c==Valid || c==Last || c==Valid10 || c==ZeroVA;
        assert((ret==0)==ok && client.frames()==(ok ? 1u : 0u));
        const unsigned payload=ok ? (c==Valid10 ? 768 : 384) : 0;
        assert(readBytes==sizeof(Reply)+payload && client.downloaded()==payload);
        assert(allocated==unsigned(ok));
        if (ok) {
            assert(frame->format==(c==Valid10 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12));
            for (int p=0;p<2;++p) for (int y=0;y<(16>>p);++y)
                for (int x=0;x<(c==Valid10 ? 32 : 16);++x)
                    assert(frame->data[p][y*frame->linesize[p]+x]==c+37);
        }
        else assert(ret==AVERROR(EIO) && !frame->data[0] && !client.downloaded());
        assert(client.stop()==ok);
        if (c==Invalid)
            std::printf("v1 UINT32_MAX %s, client CPU bytes=%llu\n",
                        ret==0?"ACCEPTED":"REFUSED",(unsigned long long)client.downloaded());
    }
    av_frame_free(&frame);
    std::puts("PASS v1 payload and allocation checks, 7 controls, invalid ID, VA zero to token 2");
}

// posix_spawn clears the child's environment. As in client.cpp, this
// sandbox cannot perform the process inspection required by LeakSanitizer.
extern "C" const char* __asan_default_options() { return "detect_leaks=0"; }
