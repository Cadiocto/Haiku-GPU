// SPDX-License-Identifier: MIT
// No VADisplay or decoder: use real FFmpeg-owned CPU planes, as v1 does
// after its verified transfer, and independently compare sent bytes.
#include "Run002CpuFrame.h"
#include "Run002StreamWire.h"
#include <cassert>
#include <cstdio>
#include <vector>
namespace n150_stream {
#include "visible-crop.inc"
}
struct Crop {
    unsigned w,h,left,top,right,bottom;
};
static unsigned value(unsigned x,unsigned y,unsigned plane) {
    return (x*29+y*17+plane*71)&255;
}
static AVFrame* make(const Crop& c,int format) {
    auto* f=av_frame_alloc();assert(f);
    f->format=format;f->width=c.w;f->height=c.h;
    assert(!av_frame_get_buffer(f,32));
    const unsigned bytes=format==AV_PIX_FMT_P010LE ? 2:1;
    for (unsigned p=0;p<2;++p) {
        for (unsigned y=0;y<c.h>>p;++y)
            for (unsigned x=0;x<c.w*bytes;++x)
                f->data[p][y*f->linesize[p]+x]=value(x,y,p);
    }
    f->crop_left=c.left;f->crop_top=c.top;f->crop_right=c.right;f->crop_bottom=c.bottom;
    f->colorspace=AVCOL_SPC_BT709;f->color_range=AVCOL_RANGE_MPEG;f->pts=123000;
    return f;
}
static void positive(const Crop& c,int format,unsigned& baselineWrong,uint64_t& bytesRead) {
    AVFrame* f=make(c,format);
    AVFrame* old=av_frame_clone(f);assert(old);
    const unsigned width=c.w-c.left-c.right,height=c.h-c.top-c.bottom;
    const unsigned bytes=format==AV_PIX_FMT_P010LE ? 2:1;
    const int legacy=av_frame_apply_cropping(old,0);
    if (legacy<0 || old->width!=int(width) || old->height!=int(height)
        || old->data[0]!=f->data[0]+c.top*f->linesize[0]+c.left*bytes)
        ++baselineWrong;
    av_frame_free(&old);
    assert(n150_stream::visibleCrop(f));
    assert(f->width==int(width) && f->height==int(height));
    assert(f->colorspace==AVCOL_SPC_BT709 && f->color_range==AVCOL_RANGE_MPEG && f->pts==123000);
    for (unsigned p=0;p<2;++p) {
        std::vector<uint8_t> read;
        assert(n150_stream::transferPlane(f->data[p],f->linesize[p],width*bytes,height>>p,
            [&](uint8_t* plane,size_t n){ read.insert(read.end(),plane,plane+n);return true; }));
        assert(read.size()==width*bytes*(height>>p));
        for (unsigned y=0;y<height>>p;++y)
            for (unsigned x=0;x<width*bytes;++x)
                assert(read[y*width*bytes+x]==value(x+c.left*bytes,y+(c.top>>p),p));
        bytesRead+=read.size();
    }
    av_frame_free(&f);
}
int main() {
    unsigned wrong=0,passed=0,rejected=0;uint64_t total=0;
    for (int format : {AV_PIX_FMT_NV12, AV_PIX_FMT_P010LE}) {
        for (const Crop c : {Crop{1920,1088,0,0,0,8},Crop{1920,1088,2,2,6,6},
            Crop{128,80,6,4,10,8},Crop{128,80,32,8,0,0},Crop{128,80,0,0,0,0}}) {
            positive(c,format,wrong,total);++passed;
        }
        for (const Crop c : {Crop{128,80,1,0,1,0},Crop{128,80,0,1,0,1},
            Crop{128,80,128,0,0,0},Crop{128,80,0,0,129,0},Crop{128,80,0,0,1,0},
            Crop{128,80,112,0,2,0},Crop{128,80,0,0,0,80}}) {
            AVFrame* f=make(c,format); auto* first=f->data[0];
            assert(!n150_stream::visibleCrop(f) && first==f->data[0] && f->width==int(c.w));
            av_frame_free(&f);++rejected;
        }
    }
    assert(wrong>=4);
    printf("VISIBLE_CROP=PASS exact=%u baseline_wrong=%u refused=%u compared_bytes=%llu CPU_PLANES=1 GPU=NOT_RUN\n",
        passed,wrong,rejected,(unsigned long long)total);
}
