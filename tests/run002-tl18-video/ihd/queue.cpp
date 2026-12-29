// SPDX-License-Identifier: MIT
// Use libva and the real driver. The ioctl model validates ownership,
// order and sizes. These small VA objects do not represent a coded stream.
#include <va/va_backend.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>
constexpr unsigned w=128,h=80;
#include "../../run002_va_transport.inc"

namespace {
using D=TransportDriver;
struct Pool {
    D model;
    VADisplay d=&model.display;
    VAContextID ctx{};
    VAConfigID config{};
    VASurfaceID ids[4]{};
    explicit Pool(VAProfile profile=VAProfileH264High)
        : model(profile,profile==VAProfileHEVCMain10,profile==VAProfileH264High,
            profile!=VAProfileH264High)
    {
        const unsigned format=model.ten ? VA_RT_FORMAT_YUV420_10:VA_RT_FORMAT_YUV420;
        assert(!vaCreateConfig(d,profile,VAEntrypointVLD,nullptr,0,&config));
        assert(!vaCreateSurfaces(d,format,w,h,ids,4,nullptr,0));
        assert(!vaCreateContext(d,config,w,h,VA_PROGRESSIVE,ids,4,&ctx));
        model.allowDiscard=true;
    }
    ~Pool()
    {
        assert(!vaDestroyContext(d,ctx));
        assert(!vaDestroySurfaces(d,ids,4));
        assert(!vaDestroyConfig(d,config));
    }
    VABufferID buffer(VABufferType type,unsigned bytes,void* value) const
    {
        VABufferID id=0;
        assert(!vaCreateBuffer(d,ctx,type,bytes,1,value,&id));
        return id;
    }
    template<class P,class S>
    VAStatus send(unsigned slot,P& pic,S& slice,unsigned bytes,bool matrix)
    {
        std::vector<uint8_t> data(bytes,0x55);
        slice.slice_data_size=bytes;
        VAIQMatrixBufferH264 iq{};
        memset(&iq,16,sizeof(iq));
        VABufferID a[4]{};
        int count=0;
        a[count++]=buffer(VAPictureParameterBufferType,sizeof(pic),&pic);
        if (matrix) a[count++]=buffer(VAIQMatrixBufferType,sizeof(iq),&iq);
        a[count++]=buffer(VASliceParameterBufferType,sizeof(slice),&slice);
        a[count++]=buffer(VASliceDataBufferType,bytes,data.data());
        assert(!vaBeginPicture(d,ctx,ids[slot]));
        assert(!vaRenderPicture(d,ctx,a,count-2));
        assert(!vaRenderPicture(d,ctx,a+count-2,2));
        const auto rc=vaEndPicture(d,ctx);
        for (int i=0;i<count;++i) assert(!vaDestroyBuffer(d,a[i]));
        return rc;
    }
    VAStatus avc(unsigned slot,VASurfaceID ref=0,unsigned bytes=8,bool matrix=true)
    {
        VAPictureParameterBufferH264 p{};
        VASliceParameterBufferH264 s{};
        p.CurrPic.picture_id=ids[slot];
        p.picture_width_in_mbs_minus1=w/16-1;
        p.picture_height_in_mbs_minus1=h/16-1;
        p.num_ref_frames=1;
        for (auto& r:p.ReferenceFrames) r.flags=VA_PICTURE_H264_INVALID;
        s.slice_type=ref ? 0:2;
        if (ref) {
            p.ReferenceFrames[0].picture_id=ref;
            p.ReferenceFrames[0].flags=VA_PICTURE_H264_SHORT_TERM_REFERENCE;
            s.RefPicList0[0]=p.ReferenceFrames[0];
        }
        return send(slot,p,s,bytes,matrix);
    }
    VAStatus hevc(unsigned slot,VASurfaceID l0=0,VASurfaceID previous=0)
    {
        VAPictureParameterBufferHEVC p{};
        VASliceParameterBufferHEVC s{};
        p.CurrPic.picture_id=ids[slot];
        p.pic_width_in_luma_samples=w;
        p.pic_height_in_luma_samples=h;
        p.pic_fields.bits.chroma_format_idc=1;
        p.bit_depth_luma_minus8=p.bit_depth_chroma_minus8=model.ten ? 2:0;
        auto& flags=p.slice_parsing_fields.bits;
        flags.IdrPicFlag=flags.IntraPicFlag=flags.RapPicFlag=!l0;
        for (auto& r:p.ReferenceFrames) r.flags=VA_PICTURE_HEVC_INVALID;
        s.LongSliceFlags.fields.LastSliceOfPic=1;
        s.LongSliceFlags.fields.slice_type=l0 ? 1:2;
        unsigned n=0;
        for (auto id:{l0,previous}) if (id) {
            auto& ref=p.ReferenceFrames[n++];
            ref.picture_id=id;
            ref.flags=VA_PICTURE_HEVC_RPS_ST_CURR_BEFORE;
        }
        return send(slot,p,s,8,false);
    }
    void read(unsigned slot)
    {
        VAImageFormat fmt{};
        fmt.fourcc=model.ten ? VA_FOURCC_P010:VA_FOURCC_NV12;
        VAImage image{};
        assert(!vaCreateImage(d,&fmt,w,h,&image));
        assert(!vaGetImage(d,ids[slot],0,0,w,h,image.image_id));
        void* data=nullptr;
        assert(!vaMapBuffer(d,image.buf,&data));
        const unsigned pitch=w*(model.ten ? 2:1);
        assert(data && image.pitches[0]==pitch && image.pitches[1]==pitch
            && image.offsets[1]==pitch*h);
        const auto* pixels=static_cast<uint8_t*>(data);
        assert(pixels[image.offsets[1]+model.ten]==128);
        assert(!vaUnmapBuffer(d,image.buf));
        assert(!vaDestroyImage(d,image.image_id));
    }
};

int boundedWait(D& model,renku_vld_control& q)
{
    if (q.in.op==RENKU_VLD_WAIT) assert(q.in.timeout_ns==250000000);
    model.route=nullptr;
    auto rc=model.transport(q);
    model.route=boundedWait;
    return rc;
}

void avcPending()
{
    Pool p;
    auto& m=p.model;
    assert(!p.avc(0));
    m.pending=true;
    m.route=boundedWait;
    assert(vaBeginPicture(p.d,p.ctx,p.ids[1])==VA_STATUS_ERROR_TIMEDOUT);
    assert(m.issued==1 && m.waits==1 && !m.reads);
    m.pending=false;
    assert(!p.avc(1,p.ids[0]) && m.waits==2 && m.issued==2);
    // In contrast to HCP, AVC keeps a retired parent readable.
    assert(!vaSyncSurface2(p.d,p.ids[0],0) && m.waits==2);
    p.read(0);
    assert(p.avc(2,p.ids[0])==VA_STATUS_ERROR_INVALID_PARAMETER);
    assert(m.issued==2 && m.waits==3);
    assert(!p.avc(2,p.ids[1]));
    assert(!p.avc(0,p.ids[2]) && m.waits==4 && m.issued==4);
    m.route=nullptr;
    assert(!vaSyncSurface2(p.d,p.ids[0],0));
    p.read(0);
    assert(m.reuse==1 && m.reads==2 && m.waits==5);
}

// Reusing the same target must receive the private queue's same bounded
// WAIT as reusing a different one; a timeout must not begin a new picture.
void avcSameTarget()
{
    Pool p;
    auto& m=p.model;
    assert(!p.avc(0));
    m.pending=true;
    m.route=boundedWait;
    assert(vaBeginPicture(p.d,p.ctx,p.ids[0])==VA_STATUS_ERROR_TIMEDOUT);
    assert(m.issued==1 && m.waits==1 && !m.reads);
    m.pending=false;
    assert(!p.avc(0) && m.issued==2 && m.waits==2);
    m.route=nullptr;
    assert(!vaSyncSurface(p.d,p.ids[0]) && m.waits==3);
    p.read(0);
}

// Check the precise supported slice-count boundary, without relying on
// the ioctl model to reject the unsupported 33rd slice.
void avcSlices()
{
    Pool p;
    auto submit=[&](unsigned slices) {
        VAPictureParameterBufferH264 pic{};
        pic.CurrPic.picture_id=p.ids[0];
        pic.picture_width_in_mbs_minus1=w/16-1;
        pic.picture_height_in_mbs_minus1=h/16-1;
        for (auto& ref:pic.ReferenceFrames) ref.flags=VA_PICTURE_H264_INVALID;
        VAIQMatrixBufferH264 iq{};
        memset(&iq,16,sizeof(iq));
        VASliceParameterBufferH264 slice{};
        slice.slice_type=2;
        slice.slice_data_size=4;
        uint8_t bytes[4]={1,2,3,4};
        std::vector<VABufferID> buffers;
        buffers.push_back(p.buffer(VAPictureParameterBufferType,sizeof(pic),&pic));
        buffers.push_back(p.buffer(VAIQMatrixBufferType,sizeof(iq),&iq));
        for (unsigned i=0;i<slices;++i) {
            buffers.push_back(p.buffer(VASliceParameterBufferType,sizeof(slice),&slice));
            buffers.push_back(p.buffer(VASliceDataBufferType,sizeof(bytes),bytes));
        }
        assert(!vaBeginPicture(p.d,p.ctx,p.ids[0]));
        assert(!vaRenderPicture(p.d,p.ctx,buffers.data(),int(buffers.size())));
        const auto status=vaEndPicture(p.d,p.ctx);
        for (const auto id:buffers) assert(!vaDestroyBuffer(p.d,id));
        return status;
    };
    assert(submit(33)==VA_STATUS_ERROR_INVALID_PARAMETER && !p.model.issued);
    assert(submit(32)==VA_STATUS_SUCCESS && p.model.issued==1);
    assert(!vaSyncSurface(p.d,p.ids[0]));
}

void avcFailure()
{
    for (auto fault:{D::Late,D::Failure}) {
        Pool p;
        auto& m=p.model;
        assert(!p.avc(0));
        m.fault=fault;
        const auto rc=vaBeginPicture(p.d,p.ctx,p.ids[1]);
        assert(rc==(fault==D::Late ? VA_STATUS_ERROR_OPERATION_FAILED:VA_STATUS_ERROR_DECODING_ERROR));
        assert(vaBeginPicture(p.d,p.ctx,p.ids[1])!=VA_STATUS_SUCCESS);
        assert(vaSyncSurface(p.d,p.ids[0])!=VA_STATUS_SUCCESS);
        assert(m.issued==1 && m.waits==1 && !m.reads);
    }
}

void avcLimits()
{
    Pool p;
    constexpr unsigned max=1024*1024-sizeof(VAPictureParameterBufferH264)
        -sizeof(VAIQMatrixBufferH264)-sizeof(VASliceParameterBufferH264);
    assert(p.avc(0,0,max+1)==VA_STATUS_ERROR_INVALID_PARAMETER);
    assert(p.avc(0,0,8,false)==VA_STATUS_ERROR_INVALID_PARAMETER);
    assert(!p.model.issued);
    assert(!p.avc(0,0,max) && p.model.issued==1);
    assert(!vaSyncSurface(p.d,p.ids[0]));
}

void abortRender()
{
    Pool p;
    VAPictureParameterBufferH264 pic{};
    auto buffer=p.buffer(VAPictureParameterBufferType,sizeof(pic),&pic);
    assert(!vaBeginPicture(p.d,p.ctx,p.ids[0]));
    assert(!vaRenderPicture(p.d,p.ctx,&buffer,1));
    assert(vaDestroyBuffer(p.d,buffer)!=VA_STATUS_SUCCESS);
    assert(vaRenderPicture(p.d,p.ctx,&buffer,1)==VA_STATUS_ERROR_INVALID_BUFFER);
    // FFmpeg calls vaEndPicture on failure before releasing every buffer.
    assert(vaEndPicture(p.d,p.ctx)!=VA_STATUS_SUCCESS);
    assert(!vaDestroyBuffer(p.d,buffer));
    assert(vaBeginPicture(p.d,p.ctx,p.ids[0])!=VA_STATUS_SUCCESS);
    assert(!p.model.issued && !p.model.waits);
    p.model.fault=D::Failure; // vaTerminate still reports the lost channel
}

void hcpReferences(VAProfile profile)
{
    Pool p(profile);
    auto& m=p.model;
    const auto* id=p.ids;
    assert(!p.hevc(0));
    assert(vaBeginPicture(p.d,p.ctx,id[1])==VA_STATUS_ERROR_SURFACE_BUSY);
    assert(!m.waits && !vaSyncSurface(p.d,id[0]));
    assert(!p.hevc(1,id[0]) && !vaSyncSurface(p.d,id[1]));
    assert(p.hevc(2,id[1])==VA_STATUS_ERROR_INVALID_PARAMETER); // missing
    assert(p.hevc(2,id[1],id[1])==VA_STATUS_ERROR_INVALID_PARAMETER); // duplicate
    assert(p.hevc(2,id[0],id[1])==VA_STATUS_ERROR_INVALID_PARAMETER); // stale L0
    assert(!p.hevc(2,id[1],id[0]) && !vaSyncSurface(p.d,id[2]));
    assert(!p.hevc(3) && !vaSyncSurface(p.d,id[3]));
    assert(p.hevc(0,id[3],id[2])==VA_STATUS_ERROR_INVALID_PARAMETER); // across IDR
    assert(!p.hevc(0,id[3]) && !vaSyncSurface(p.d,id[0]));
    p.read(0);
    assert(m.issued==5 && m.waits==5 && m.reads==1);
}
}
int main()
{
    avcPending();
    avcSameTarget();
    avcSlices();
    avcFailure();
    avcLimits();
    abortRender();
    for (auto profile:{VAProfileHEVCMain,VAProfileHEVCMain10}) hcpReferences(profile);
    puts("PASS iHD private AVC single outstanding WAIT, timeout, stale, retired error,"
        " 32/33 slices, same-target WAIT, size bounds, aborted render, reopen. HCP Main/Main10 DPB, IDR reset. VCS=NOT_RUN");
    transportControls(); // Preserve general AVC/HEVC/VP9/AV1 asynchronous semantics.
}
