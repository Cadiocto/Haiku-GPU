// SPDX-License-Identifier: MIT
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace n150_direct {
// A direct Media Kit session has one negotiated visible format. FFmpeg may
// return a coded-sized hardware AVFrame with a crop, or an already cropped
// AVFrame. In both cases the compositor and the decoded buffer metadata
// must describe the same visible image; a format change requires reopening.
class Geometry {
public:
    bool begin(uint32_t w,uint32_t h)
    {
        if (fWidth || !size(w,h)) return false;
        fWidth=w;
        fHeight=h;
        return true;
    }

    // Validate before borrowing the frame. Use ordered subtractions instead
    // of adding the untrusted size_t crop fields (which can overflow).
    bool accepts(int w,int h,size_t left,size_t top,size_t right,size_t bottom,
        unsigned depth) const
    {
        return fWidth && (depth==8 || depth==10) && (!fDepth || depth==fDepth)
            && w>0 && h>0 && size(uint32_t(w),uint32_t(h))
            && left<size_t(w) && right<size_t(w)-left
            && top<size_t(h) && bottom<size_t(h)-top
            && size_t(w)-left-right==fWidth && size_t(h)-top-bottom==fHeight;
    }

    // Gate the actual importer call, and pin depth only on successful
    // acceptance. An invalid frame must have no importer side effects.
    template<class Offer>
    bool offer(int w,int h,size_t left,size_t top,size_t right,size_t bottom,
        unsigned depth,Offer accept)
    {
        if (!accepts(w,h,left,top,right,bottom,depth) || !accept()) return false;
        fDepth=depth;
        return true;
    }
    uint32_t width() const { return fWidth; }
    uint32_t height() const { return fHeight; }
private:
    static bool size(uint32_t w,uint32_t h) {
        return w>=16 && h>=16 && w<=4096 && h<=4096 && !((w|h)&1);
    }
    uint32_t fWidth=0,fHeight=0;
    unsigned fDepth=0;
};
}
