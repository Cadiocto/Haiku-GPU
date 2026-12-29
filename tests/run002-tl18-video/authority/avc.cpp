// SPDX-License-Identifier: MIT
// Full private AVC worker on the host. A test publisher, register model
// and software TileY input replace platform components, never FFmpeg's
// VA parameters, the VA loader, driver, worker or render ioctl handlers.
#include "Run002StreamWorker.h"
#include "RenderMediaVld.h"
extern "C" {
#include <libavformat/avformat.h>
}
#include <cassert>
#include <cerrno>
#include <cstdarg>
#include <vector>

namespace ip {
void query(renku_n150_media_caps&);
void control(renku_vld_control&);
}
void modelRead(renku_vld_control&);

namespace {
int original=-1, duplicate=-1;
unsigned queries=0, limits=0, binds=0, submits=0, waits=0, reads=0, unbinds=0;
constexpr unsigned nFrames=22;
bool deny=true;
unsigned opens=0;
}

// /dev/null supplies only duplicate/close semantics. The model calls the
// real render driver's open hook during its first ip::query.
extern "C" int __real_avpriv_open(const char*,int,...);
extern "C" int __wrap_avpriv_open(const char* path,int flags,...)
{
    if (strcmp(path,"/dev/misc/n150_render")) {
        assert(!(flags&O_CREAT));
        return __real_avpriv_open(path,flags);
    }
    assert(flags==O_RDWR && original<0);
    ++opens;
    if (deny) {
        errno=EACCES;
        return -1;
    }
    original=open("/dev/null",flags);
    assert(original>=0);
    return original;
}

extern "C" int n150MediaCall(int fd,unsigned long op,...) noexcept
{
    assert(original>=0 && fd!=original && fcntl(fd,F_GETFD)==FD_CLOEXEC);
    if (duplicate<0) duplicate=fd;
    assert(duplicate==fd && !unbinds);
    va_list ap;
    va_start(ap,op);
    if (op==RENKU_N150_MEDIA_QUERY) {
        auto* caps=va_arg(ap,renku_n150_media_caps*);
        assert(va_arg(ap,size_t)==sizeof(*caps));
        ip::query(*caps);
        ++queries;
    } else {
        assert(op==RENKU_N150_MEDIA_VLD);
        auto* q=va_arg(ap,renku_vld_control*);
        assert(va_arg(ap,size_t)==sizeof(*q));
        const auto& x=q->in;
        switch (x.op) {
            case RENKU_VLD_LIMITS:
                assert(queries>=2 && !limits++);
                break;
            case RENKU_VLD_BIND:
                assert(limits==1 && !binds++ && x.profile==RENKU_AVC_HIGH_IP);
                break;
            case RENKU_VLD_SUBMIT:
                assert(binds==1 && waits==submits && reads==waits);
                assert(x.profile==RENKU_AVC_HIGH_IP && x.sequence==++submits);
                break;
            case RENKU_VLD_WAIT:
                assert(x.sequence==submits && ++waits==submits && x.timeout_ns>0);
                break;
            case RENKU_VLD_READ:
                assert(x.sequence==waits && ++reads==waits);
                break;
            case RENKU_VLD_UNBIND:
                assert(!unbinds++ && reads==nFrames);
                break;
            default: abort();
        }
        if (x.op==RENKU_VLD_READ) modelRead(*q);
        else ip::control(*q);
    }
    va_end(ap);
    return 0;
}

namespace {
struct Consumer {
    FILE* reference=nullptr;
    unsigned width=0, height=0, frames=0, codedHeight=0;
    int64_t pts=-1;
    VADisplay owner=nullptr;
    VAImage img{};
    const AVFrame* active=nullptr;
    bool released=false;

    bool offer(VADisplay d,const AVFrame& f,int64_t stamp)
    {
        assert(d && !active && stamp==pts && f.format==AV_PIX_FMT_VAAPI);
        assert(unsigned(f.width)==width && unsigned(f.height)==height);
        assert(f.pict_type==((frames==0 || frames==19) ? AV_PICTURE_TYPE_I:AV_PICTURE_TYPE_P));
        auto& pool=*reinterpret_cast<const AVHWFramesContext*>(f.hw_frames_ctx->data);
        assert(pool.sw_format==AV_PIX_FMT_NV12 && pool.width==int(width)
            && pool.height==int((height+15)&~15u));
        assert(waits==frames+1 && reads==frames);
        const auto id=VASurfaceID(uintptr_t(f.data[3]));
        if (!owner) {
            owner=d;
            codedHeight=pool.height;
            VAImageFormat fmt{};
            fmt.fourcc=VA_FOURCC_NV12;
            fmt.byte_order=VA_LSB_FIRST;
            fmt.bits_per_pixel=12;
            assert(!vaCreateImage(d,&fmt,pool.width,pool.height,&img));
        }
        assert(d==owner && img.num_planes==2 && img.format.fourcc==VA_FOURCC_NV12);
        assert(!vaGetImage(d,id,0,0,pool.width,pool.height,img.image_id));
        void* data=nullptr;
        assert(!vaMapBuffer(d,img.buf,&data) && data);
        std::vector<uint8_t> line(width);
        for (unsigned plane=0;plane<2;++plane) {
            assert(img.pitches[plane]>=width);
            for (unsigned y=0;y<(height>>plane);++y) {
                const size_t offset=img.offsets[plane]+size_t(y)*img.pitches[plane];
                assert(offset+width<=img.data_size);
                assert(fread(line.data(),1,width,reference)==width);
                assert(!memcmp(static_cast<uint8_t*>(data)+offset,line.data(),width));
            }
        }
        assert(!vaUnmapBuffer(d,img.buf));
        ++frames;
        active=&f;
        released=false;
        return true;
    }
    bool retired(const AVFrame& f)
    {
        assert(active==&f);
        if (!released) return false;
        active=nullptr;
        return true;
    }
};
}

int main()
{
    AVFormatContext* format=nullptr;
    assert(!avformat_open_input(&format,"ip.mkv",nullptr,nullptr) && format->nb_streams==1);
    auto* src=avcodec_alloc_context3(nullptr);
    auto* stream=format->streams[0];
    assert(src && !avcodec_parameters_to_context(src,stream->codecpar));
    src->pkt_timebase={1,1000000};
    auto* pkt=av_packet_alloc();
    assert(pkt && src->codec_id==AV_CODEC_ID_H264);
    using namespace n150_stream;
    const auto mode=Connection::TrustedHighIp;
    {
        // Model the denied open seen in denied.sh, then retry with a fresh
        // worker. The failure must consume neither a packet nor a VA grant.
        Decoder denied;
        assert(denied.openSurfaces(*src,mode)==AVERROR(ENODEV));
        assert(opens==1 && !queries && !limits && !binds && !submits);
    }
    deny=false;
    Decoder decoder;
    assert(!decoder.openSurfaces(*src,mode));
    Consumer sink;
    sink.width=src->width;
    sink.height=src->height;
    sink.reference=fopen("visible.nv12","rb");
    assert(sink.reference && opens==2);
    int rc;
    while ((rc=av_read_frame(format,pkt))==0) {
        av_packet_rescale_ts(pkt,stream->time_base,src->pkt_timebase);
        sink.pts=pkt->pts;
        assert(!decoder.sendSurfacePacket(pkt));
        assert(!decoder.receiveSurface(sink));
        assert(!decoder.retireSurface(sink));
        assert(decoder.sendSurfacePacket(pkt)<0 && !decoder.closeSurfaces());
        sink.released=true;
        assert(decoder.retireSurface(sink) && !decoder.retireSurface(sink));
        av_packet_unref(pkt);
    }
    assert(rc==AVERROR_EOF && sink.frames==nFrames);
    assert(fgetc(sink.reference)==EOF && !ferror(sink.reference) && !fclose(sink.reference));
    assert(!decoder.sendSurfacePacket(nullptr) && decoder.receiveSurface(sink)==AVERROR_EOF);
    assert(!vaDestroyImage(sink.owner,sink.img.image_id));
    assert(decoder.closeSurfaces() && unbinds==1);
    assert(fcntl(original,F_GETFD)==-1 && errno==EBADF);
    assert(fcntl(duplicate,F_GETFD)==-1 && errno==EBADF);
    av_packet_free(&pkt);
    avcodec_free_context(&src);
    avformat_close_input(&format);
    printf("PASS AVC renku-ip %ux%u coded_h=%u query=%u bind=%u submit=%u wait=%u "
           "read=%u unbind=%u Y=%u UV=%u CPU_fixture=NV12 deferred_release=%u VCS=NOT_RUN\n",
           sink.width,sink.height,sink.codedHeight,queries,binds,submits,waits,reads,unbinds,
           sink.width*sink.height*nFrames,sink.width*sink.height*nFrames/2,sink.frames);
}
