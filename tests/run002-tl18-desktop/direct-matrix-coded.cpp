// SPDX-License-Identifier: MIT
// Host-only fixture. The synthetic direct worker can receive the same
// valid decoded allocation as a coded rectangle with explicit crop.
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/hwcontext.h>
int __real_avcodec_receive_frame(AVCodecContext*,AVFrame*);
}
#include <cassert>
extern "C" int __wrap_avcodec_receive_frame(AVCodecContext* c,AVFrame* f)
{
    const int rc=__real_avcodec_receive_frame(c,f);
    if (!rc && f->format==AV_PIX_FMT_VAAPI && f->width==1920 && f->height==1080) {
        const auto* pool=reinterpret_cast<AVHWFramesContext*>(f->hw_frames_ctx->data);
        assert(pool->width==1920 && pool->height==1088);
        assert(!f->crop_top && !f->crop_bottom && !f->crop_left && !f->crop_right);
        f->height=pool->height;
        f->crop_bottom=8;
    }
    return rc;
}
