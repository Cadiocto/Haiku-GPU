// SPDX-License-Identifier: MIT
#pragma once
#include "Run002YuvDisplay.h"

namespace n150_ipc {
constexpr uint32_t version=1, nv12=0x3231564e, p010=0x30313050;
struct Tag {
    uint64_t generation,serial,ptsUs;
    bool equals(const Tag& t) const {
        return generation==t.generation && serial==t.serial && ptsUs==t.ptsUs;
    }
};
struct Frame {
    Tag tag;
    uint32_t abi,format,matrix,bytes;
    uint32_t width,height,yPitch,uvPitch;
    uint32_t left,top,right,bottom;
    uint32_t reserved[6];
    bool layout(n150_media::LinearSurface& s) const {
        for (auto v:reserved) if (v) return false;
        if (abi!=version || !tag.generation || !tag.serial || tag.ptsUs>INT64_MAX
            || (format!=nv12 && format!=p010) || (matrix!=601 && matrix!=709)
            || !width || !height || width>4096 || height>4096 || width%2 || height%2
            || left>=width || right>=width-left || top>=height || bottom>=height-top
            || yPitch>16384 || uvPitch>16384) return false;
        const uint64_t uv=sizeof(Frame)+uint64_t(yPitch)*height;
        if (uv+uint64_t(uvPitch)*(height/2)!=bytes) return false;
        s={bytes,sizeof(Frame),uv,width,height,yPitch,uvPitch,format==p010};
        return n150_media::validLinearSurface(s);
    }
};
static_assert(sizeof(Tag)==24 && sizeof(Frame)==96,"unexpected plane protocol ABI");

// Both ends own independent copies. A channel failure or an uncertain
// return leaves the slot busy. Generation changes require explicit drain.
class Order {
    Tag last{};
    bool held=false;
public:
    bool begin(uint64_t generation) {
        if (held || !generation || generation!=last.generation+1) return false;
        last={generation,0,0};
        return true;
    }
    bool take(const Tag& t) {
        if (held || !last.generation || t.generation!=last.generation
            || !t.serial || t.serial!=last.serial+1 || t.ptsUs>INT64_MAX
            || (last.serial && t.ptsUs<=last.ptsUs)) return false;
        last=t;
        held=true;
        return true;
    }
    bool release(const Tag& t) {
        if (!held || !last.equals(t)) return false;
        held=false;
        return true;
    }
    bool busy() const { return held; }
    bool owns(const Tag& t) const { return held && t.equals(last); }
};

// Kept independent of EGL for the native media component. Upload and View
// are instantiated with PlaneUpload and VideoView by the compositor.
template<class Object,class Upload,class View>
bool stageFrame(const Object& object,const Order& order,Upload& upload,View& view)
{
    const auto& head=object.frame();
    view.planes={};
    view.picture={};
    if (!object.pixels() || !order.owns(head.tag) || view.generation!=head.tag.generation)
        return false;
    const auto matrix=head.matrix==709 ? n150_media::SdrMatrix::Limited709 :
        n150_media::SdrMatrix::Limited601;
    if (!upload.stage(object.pixels(),head.bytes,object.layout(),matrix,view.planes))
        return false;
    view.picture={int(head.left),int(head.top),int(head.width-head.left-head.right),
                  int(head.height-head.top-head.bottom)};
    return true;
}
}
