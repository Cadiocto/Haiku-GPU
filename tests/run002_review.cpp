// SPDX-License-Identifier: MIT
// Host-side regression cases. No kernel module, physical memory, GPU or display needed.
#include "../experiments/run002/BcsDispatch.h"
#include "../experiments/run002/rcs/RcsStage.h"
#include "../experiments/run002/media/Run002CpuFrame.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>

using namespace n150_copy;
static unsigned issues;
static void check(const char* label, bool yes) {
    std::printf("%s %s\n",yes?"PASS":"FAIL",label);
    if (!yes) ++issues;
}
static void pixels() {
    // Triangle corners map to (4,4),(28,4),(28,28),(4,28). No edge pixel
    // ambiguity can explain a missing interior or a coloured exterior.
    const Completion ok{18,18,79,~79u,true,true};
    unsigned empty=0, sparse=0, partial=0, drawn=0, outside=0, late=0;
    for(unsigned v=0; v<4; v++){
        std::array<uint32_t,1024> target;
        auto good=[&](Completion c){return checkRcsPixels(target.data(),target.size(),v,79,c)==RcsCheck::PixelMatch;};
        target.fill(kRcsPoison);
        empty+=good(ok);
        unsigned x=v<2?20:10, y=(v==0||v==3)?10:20;
        target[32*y+x]=kRcsColor;
        sparse+=good(ok);
        // Same wrong half-screen for two successive variants.
        for(unsigned j=0;j<32;j++)for(unsigned i=0;i<32;i++)
            target[32*j+i]=(j!=0 && (v<2 ? i>=16 : i<16))?kRcsColor:kRcsPoison;
        partial+=good(ok);
        target.fill(kRcsPoison);
        for(unsigned j=4;j<28;j++)for(unsigned i=4;i<28;i++){
            // One consistent convention for pixel centers on the shared edge.
            const bool inside[] = {i>=j,i+j>=31,i<j,i+j<31};
            if(inside[v])target[32*j+i]=kRcsColor;
        }
        drawn+=good(ok);
        Completion stale=ok; stale.sequence--;
        late+=good(stale);
        target[32*30+30]=kRcsColor;
        outside+=good(ok);
    }
    std::printf("RCS simulated 4 variants. PixelMatch counts: reference=%u empty=%u stale=%u one_pixel=%u wrong_half=%u out_of_bounds_of_triangle=%u\n",drawn,empty,late,sparse,partial,outside);
    check("RCS reference interior and exterior accepted",drawn==4);
    check("RCS empty and stale result rejected",!empty&&!late);
    check("TL01 reject one coloured pixel",!sparse);
    check("TL01 reject two identical wrong half-screen variants",!partial);
    check("TL01 reject an extra coloured pixel at (30,30)",!outside);
}
struct Fake { uint64_t ticks=0; unsigned writes=0; unsigned stop=0; };
static uint64_t clockOnly(void* p){return ++static_cast<Fake*>(p)->ticks;}
static bool owns(void*,const BcsLease&,const BcsProfile&,const GgttPlan&){return true;}
static bool visible(void*){return true;}
static bool countOnly(void* p,uint32_t,uint32_t){
    auto& x=*static_cast<Fake*>(p);
    return ++x.writes!=x.stop;
}
static void tags() {
    BcsLease lease{0x8086,0x46d4,0x1e50,0x8039,0,42};
    BcsProfile prof{0, UINT64_C(0x600000000000011d),0x22510,0x22514,0x22518,0x2251c,0x22550};
    GgttPlan plan{{0x400000,4096},{0x401000,4096},{0x402000,4096},{0x404000,16384}};
    BcsLifetime s; Fake m;
    const BcsBroker b{&m,clockOnly,owns,visible,countOnly};
    unsigned ready=0, rejected=0, over=0;
    for(unsigned i=0;i<2049;i++){
        BcsLifetime::Ticket t{};
        if(!s.prepare(t)) break; // an explicit end of the lease is acceptable
        ready++;
        unsigned before=m.writes;
        auto r=dispatchBcs(s,t,lease,prof,plan,b,m.ticks+500);
        if(r.state==BcsDispatchState::Published) {
            assert(m.writes==before+5);
            if(t.sequence>2046) ++over;
            assert(s.retire(t,true,true,true,true));
        } else {
            assert(m.writes==before);
            rejected++;
            assert(s.cancelBeforePublish(t));
        }
    }
    std::printf("BCS mock: prepared=%u published=%u rejected_after_prepare=%u\n",ready,ready-rejected,rejected);
    check("BCS initial 2046 tickets work in mock",ready-rejected==2046);
    check("BCS no out-of-range tags published",!over);
    check("TL02 prepare respects bounded dispatch tag space",!rejected);
    bool held=true;
    for(unsigned stop=1;stop<=5;stop++){
        BcsLifetime ls; BcsLifetime::Ticket t{},again{};
        m=Fake{};m.stop=stop;
        assert(ls.prepare(t));
        auto r=dispatchBcs(ls,t,lease,prof,plan,b,500);
        held&=r.state==BcsDispatchState::Quarantined&&ls.state()==BcsLifetime::Quarantined
            &&!ls.retire(t,true,true,true,true)&&!ls.cancelBeforePublish(t)&&!ls.prepare(again);
    }
    check("BCS lifetime stays quarantined at five simulated interruptions",held);
}
static uint8_t yPlane[16],uvPlane[8], token;
static AVBufferRef yBuf{yPlane,sizeof(yPlane)}, uvBuf{uvPlane,sizeof(uvPlane)};
extern "C" AVBufferRef* av_frame_get_plane_buffer(AVFrame* f,int p){return f->buf[p];}
static bool missing;
static unsigned releases;
extern "C" AVFrame* av_frame_alloc(){return new AVFrame{};}
extern "C" void av_frame_free(AVFrame** f){delete *f;*f=nullptr;}
extern "C" void av_frame_unref(AVFrame* f){++releases;*f=AVFrame{};}
extern "C" void av_frame_move_ref(AVFrame* to,AVFrame* from){*to=*from;*from=AVFrame{};}
extern "C" int av_frame_copy_props(AVFrame* to,const AVFrame* from){to->pts=from->pts;return 0;}
extern "C" const AVPixFmtDescriptor* av_pix_fmt_desc_get(AVPixelFormat fmt){
    static const AVPixFmtDescriptor sw{0},hw{AV_PIX_FMT_FLAG_HWACCEL};
    return fmt==AV_PIX_FMT_VAAPI?&hw:(fmt==AV_PIX_FMT_NV12?&sw:nullptr);
}
extern "C" int av_hwframe_transfer_data(AVFrame* to,const AVFrame* from,int){
    to->format=AV_PIX_FMT_NV12;to->width=from->width;to->height=from->height;
    to->data[0]=yPlane;to->data[1]=missing?nullptr:uvPlane;
    to->linesize[0]=to->linesize[1]=4;to->buf[0]=&yBuf;to->buf[1]=&uvBuf;return 0;
}
static void media(){
    for(bool gap: {false,true}){
        missing=gap;releases=0;
        AVFrame a{}; a.width=a.height=4;a.format=AV_PIX_FMT_VAAPI;a.hw_frames_ctx=&token;a.pts=17;
        int ret=Run002EnsureCpuFrame(&a);
        std::printf("FFmpeg mock 4x4 NV12 missingUV=%d return=%d unrefs=%u\n",int(gap),ret,releases);
        if(gap)check("TL03 incomplete NV12 rejected and original kept",ret<0&&a.hw_frames_ctx==&token&&!releases);
        else check("NV12 control retains both planes and PTS",ret==0&&a.data[0]==yPlane&&a.data[1]==uvPlane&&a.pts==17);
    }
}
int main(){
    std::puts("Offline regression targets. Expected failures refer to review criteria; no real GPU, DMA or FFmpeg decoder.");
    pixels(); tags(); media();
    std::printf("Unmet checks=%u\n", issues);
    return issues?1:0;
}
