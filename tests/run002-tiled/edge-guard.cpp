// SPDX-License-Identifier: MIT
// Actual ordinary CPU presentation on guarded host RAM. No DMA or device.
#include "N150TiledRenderer.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>
using namespace n150_render;
namespace {
constexpr unsigned W=1920,H=1200,FP=H*4;
constexpr size_t FB=size_t(W)*H*4;
struct Guard {
    size_t bytes, mapped, page;
    uint8_t *mapping,*storage,*data;
    Guard(size_t length,bool end):bytes(length),page(size_t(sysconf(_SC_PAGESIZE))) {
        assert(page && !(page&(page-1)));
        mapped=((bytes+page-1)/page)*page;
        mapping=static_cast<uint8_t*>(mmap(nullptr,mapped+2*page,PROT_NONE,
            MAP_PRIVATE|MAP_ANONYMOUS,-1,0));
        assert(mapping!=MAP_FAILED);
        storage=mapping+page;
        assert(mprotect(storage,mapped,PROT_READ|PROT_WRITE)==0);
        memset(storage,0xcd,mapped);
        data=storage+(end?mapped-bytes:0);
    }
    ~Guard(){ assert(munmap(mapping,mapped+2*page)==0); }
    void readOnly(){ assert(mprotect(storage,mapped,PROT_READ)==0); }
    bool guards() const {
        for (auto p=storage;p!=data;++p) if (*p!=0xcd) return false;
        for (auto p=data+bytes;p!=storage+mapped;++p) if (*p!=0xcd) return false;
        return true;
    }
};
void verify(unsigned pitch,bool atEnd,unsigned angle) {
    const size_t span=size_t(H-1)*pitch+W*4;
    Guard input(span,atEnd),front(FB+(atEnd?1:2),atEnd);
    // The front can be nonpixel-aligned. Keep only the legal range in
    // Surface.bytes; the one byte outside remains a tested sentinel.
    auto* out=front.data+1;
    std::vector<uint8_t> expected(FB,0xcd);
    for (unsigned y=0;y<H;++y) for(unsigned x=0;x<W;++x){
        const uint32_t v=0x9a000000u+y*W+x;
        memcpy(input.data+size_t(y)*pitch+x*4,&v,4);
    }
    input.readOnly();
    const Surface src{input.data,span,W,H,pitch},dst{out,FB,H,W,FP};
    DesktopQueue q;
    unsigned tested=0;
    for(unsigned w:{1u,2u,3u,4u,5u,7u,8u,9u,15u,16u,17u})
    for(unsigned h:{1u,2u,3u,4u,15u,16u,17u,127u,128u,129u,255u,256u,257u,1199u,1200u})
    for(unsigned corner=0;corner<4;++corner){
        const unsigned x=corner&1?W-w:0,y=corner&2?H-h:0;
        const Rect r{int32_t(x),int32_t(y),w,h};
        memset(out,0xcd,FB);
        memset(expected.data(),0xcd,FB);
        DesktopQueue::Receipt outReceipt{Present::Invalid,721};
        assert(q.presentCompleted(src,dst,angle,1,{1,false},&r,1,outReceipt)==DesktopQueue::Transfer::Held);
        assert(outReceipt.pixels==721);
        assert(!memcmp(out,expected.data(),FB));
        assert(q.presentCompleted(src,dst,angle,1,{1,true},&r,1,outReceipt)==DesktopQueue::Transfer::Published);
        assert(outReceipt.generation==1 && outReceipt.pixels==uint64_t(w)*h);
        for (unsigned j=y;j<y+h;++j) for(unsigned i=x;i<x+w;++i){
            const unsigned u=angle==90?H-1-j:j,v=angle==90?i:W-1-i;
            memcpy(expected.data()+size_t(v)*FP+u*4,input.data+size_t(j)*pitch+i*4,4);
        }
        assert(!memcmp(out,expected.data(),FB));
        assert(front.data[0]==0xcd && (atEnd || front.data[FB+1]==0xcd)
            && front.guards() && input.guards());
        ++tested;
    }
    assert(q.close());
    printf("PASS guard-page ordinary host RAM angle=%u pitch=%u at_end=%u clips=%u (no device/panel)\n",angle,pitch,atEnd,tested);
}
}
int main(){for(unsigned a:{90u,270u})for(unsigned p:{7680u,7687u})for(bool e:{false,true})verify(p,e,a);}
