// SPDX-License-Identifier: MIT
// Controlled Renku v1 Reply tests. No VA device. Linux host libavutil.
#include "Run002StreamClient.h"
#include <cassert>
#include <cstdio>
using namespace n150_stream;

enum Case : uint8_t { Valid=0, Last, Empty, Invalid, Truncated, Serial, Depth, Valid10, Count };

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
            if (sample==Truncated) --reply.bytes;
            if (sample==Serial) ++reply.serial;
            if (sample==Depth) reply.depth=12;
        } else assert(request.op==Close);
        const auto emit=[](int f,const void* ptr,size_t n){return send(f,ptr,n,MSG_NOSIGNAL);};
        if (!p.transmit(&reply,sizeof(reply),emit)) return 0;
        if (i==2) {
            const uint8_t planes[16*16*3]={};
            if (!p.transmit(planes,reply.bytes,emit)) return 0;
        }
    }
    return 0;
}

int main(int argc,char** argv)
{
    if (argc==2 && !strcmp(argv[1],"--decode")) return worker();
    assert(argc==1);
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
        const int ret=client.receive(frame);
        const bool ok=c==Valid || c==Last || c==Valid10 || (c==Invalid && EXPECT_PRIOR);
        assert((ret==0)==ok && client.frames()==(ok ? 1u : 0u));
        if (ok) assert(frame->data[0] && frame->data[1]);
        else assert(ret==AVERROR(EIO) && !frame->data[0] && !client.downloaded());
        assert(client.stop()==ok);
        if (c==Invalid)
            std::printf("v1 UINT32_MAX %s, client CPU bytes=%llu\n",
                        ret==0?"ACCEPTED":"REFUSED",(unsigned long long)client.downloaded());
    }
    av_frame_free(&frame);
    std::puts("controls PASS 1, UINT32_MAX-1, reserved zero, short size, serial, depth, P010");
}
