// SPDX-License-Identifier: MIT
// Actual staged _DrawCursor and _CopyToFrontRotated, host fixtures only.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <new>
#include <vector>
using uint8=uint8_t; using uint32=uint32_t; using int32=int32_t;
static uint8_t poison=0x11;
__attribute__((noinline)) void* operator new[](size_t n,const std::nothrow_t&) noexcept
{
    void* p=malloc(n);
    if(p) memset(p,poison,n);
    return p;
}
__attribute__((noinline)) void operator delete[](void* p) noexcept { free(p); }
__attribute__((noinline)) void operator delete[](void* p,size_t) noexcept { free(p); }
int32 min_c(int32 a,int32 b) { return std::min(a,b); }
struct IntRect {
    int32 left,top,right,bottom;
    bool IsValid() const { return left<=right && top<=bottom; }
    IntRect operator&(IntRect b) const {return {std::max(left,b.left),std::max(top,b.top),std::min(right,b.right),std::min(bottom,b.bottom)};}
    bool Intersects(IntRect b) const {return (*this&b).IsValid();}
};
// Rotation geometry fixture. The test independently verifies final pixels.
void unrotate_point(int32 angle,int32 w,int32 h,int32& x,int32& y) {
    const auto a=x,b=y;
    if(angle==90){x=b; y=w-1-a;}
    else if(angle==270){x=h-1-b; y=a;}
    else {assert(angle==180);x=w-1-a;y=h-1-b;}
}
void rotate_rect(int32 angle,int32 w,int32 h,int32& l,int32& t,int32& r,int32& b) {
    const auto a=l,c=t,d=r,e=b;
    if(angle==90){ l=w-1-e; r=w-1-c; t=a;b=d; }
    else if(angle==270){ l=c;r=e;t=h-1-d;b=h-1-a; }
    else {assert(angle==180);l=w-1-d;r=w-1-a;t=h-1-e;b=h-1-c;}
}
struct RenderingBuffer {
    uint32 w,h,pitch;
    std::vector<uint8> storage;
    IntRect Bounds() const {return {0,0,int32(w)-1,int32(h)-1};}
    uint32 Width() const {return w;} uint32 Height() const {return h;}
    uint32 BytesPerRow() const {return pitch;}
    void* Bits(){return storage.data();}
};
struct Backup { bool cursor_hidden=true; int32 left=0,top=0,right=0,bottom=0; uint8* buffer; uint32 bpr; };
struct BackupRef { Backup* p=nullptr; bool IsSet() const {return p!=nullptr;} Backup* operator->() const {return p;} };
struct HWInterface {
    mutable RenderingBuffer back{1920,1200,7680,std::vector<uint8>(1920*1200*4)};
    mutable RenderingBuffer front{1200,1920,4800,std::vector<uint8>(1200*1920*4,0xcd)};
    mutable RenderingBuffer cursor{11,9,44,std::vector<uint8>(11*9*4)};
    RenderingBuffer* fCursorAndDragBitmap=&cursor;
    BackupRef fCursorAreaBackup{};
    struct Overlay { mutable bool held=false; bool Lock() const {assert(!held);return held=true;} void Unlock() const {assert(held);held=false;} } fFloatingOverlaysLock;
    IntRect frame{};
    int32 fRotation=90;
    RenderingBuffer* DrawingBuffer() const {return &back;}
    RenderingBuffer* FrontBuffer() const {return &front;}
    IntRect _CursorFrame() const {return frame;}
    void _DrawCursor(IntRect) const;
    void _CopyToFrontRotated(const uint8*,uint32,int32,int32,int32,int32) const;
    void _CopyToFront(uint8* src,uint32 pitch,int32 l,int32 t,int32 r,int32 b) const {
        _CopyToFrontRotated(src,pitch,l,t,r,b);
    }
};
#include "cursor-methods.inc"
int main(int argc,char** argv) {
    assert(argc==1 || (argc==2 && !strcmp(argv[1],"--baseline")));
    const bool baseline=argc==2;
    HWInterface h;
    for(size_t i=0;i<h.back.storage.size();++i)h.back.storage[i]=uint8(i*13u+(i>>8));
    // Premultiplied cursor colors, including transparent/opaque/partial alpha.
    for(unsigned i=0;i<11*9;++i){
        auto p=h.cursor.storage.data()+4*i;
        p[3]=uint8(i*47);p[0]=p[3]/3;p[1]=p[3]/2;p[2]=p[3];
    }
    std::vector<uint8> saved(11*9*4,0xcd);
    Backup backup{true,0,0,0,0,saved.data(),44};
    unsigned cases=0,pixels=0,badAlpha=0;
    for(int angle:{90,270})for(bool backed:{false,true})for(uint8 fill:{uint8(0x11),uint8(0x80)})
    for(IntRect cf: {IntRect{15,20,25,28},IntRect{-3,-2,7,6},IntRect{1913,1195,1923,1203}}){
        h.frame=cf; h.fRotation=angle; h.fCursorAreaBackup.p=backed?&backup:nullptr;
        poison=fill;std::fill(h.front.storage.begin(),h.front.storage.end(),0xcd);
        std::fill(saved.begin(),saved.end(),0xcd);backup.cursor_hidden=true;
        // Request includes clipped cursor, plus several surrounding pixels.
        const IntRect area{cf.left-2,cf.top-2,cf.right+3,cf.bottom+3};
        h._DrawCursor(area);
        const auto clip=cf&h.back.Bounds();
        unsigned changed=0;
        for(unsigned v=0;v<h.front.h;++v)for(unsigned u=0;u<h.front.w;++u){
            // Inverse mapping independent of the tiled traversal.
            const int32 x=angle==90?int32(v):int32(h.front.h-1-v);
            const int32 y=angle==90?int32(h.front.w-1-u):int32(u);
            const uint8* out=h.front.storage.data()+size_t(v)*h.front.pitch+u*4;
            if(x<clip.left || x>clip.right || y<clip.top || y>clip.bottom){
                assert(out[0]==0xcd && out[1]==0xcd && out[2]==0xcd && out[3]==0xcd);
                continue;
            }
            const auto* src=h.back.storage.data()+size_t(y)*h.back.pitch+x*4;
            const auto* cur=h.cursor.storage.data()+size_t(y-cf.top)*h.cursor.pitch+(x-cf.left)*4;
            for(unsigned k=0;k<3;++k)assert(out[k]==uint8(((src[k]*(255-cur[3])+255)>>8)+cur[k]));
            if(out[3]!=255){ assert(baseline && out[3]==fill);++badAlpha; }
            if(backed){ const auto* b=saved.data()+size_t(y-clip.top)*backup.bpr+(x-clip.left)*4;assert(!memcmp(b,src,4)); }
            ++changed;
        }
        assert(changed==unsigned(clip.right-clip.left+1)*unsigned(clip.bottom-clip.top+1));
        assert(!h.fFloatingOverlaysLock.held && backup.cursor_hidden!=backed);
        pixels+=changed;++cases;
    }
    assert(baseline ? badAlpha==pixels : badAlpha==0);
    printf("%s actual cursor blend + rotated CPU copy cases=%u pixels=%u undefined_alpha=%u GPU=NOT_RUN PANEL=NOT_RUN\n",
        baseline?"REPRODUCED":"PASS",cases,pixels,badAlpha);
}
