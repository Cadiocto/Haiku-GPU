// SPDX-License-Identifier: MIT
// Experimental CPU-side batching for a single exclusively borrowed surface.
// Synchronous boundary at the entire list. No observer between operations.
#pragma once
#include "N150TiledRenderer.h"
#include "RenderAbi.h"
#include <algorithm>
#include <array>
#include <cstring>

namespace n150_batch {
using n150_render::Surface;
using n150_render::Rect;
using n150_render::TiledRenderer;
struct Op {
    bool copy;
    int32_t x,y;
    Rect from;  // Fill requires from.x==x and from.y==y
    uint32_t color;
};

class Packed2D {
    static constexpr unsigned W=N150_RENDER_MAX_WIDTH,H=N150_RENDER_MAX_HEIGHT,N=W*H;
    static_assert(N*4==N150_RENDER_SURFACE_BYTES && W*4==N150_RENDER_MAX_PITCH);
    struct Piece {
        uint32_t x,y,sx,sy,w,h;
    };
    static bool axis(int32_t x,int32_t src,uint32_t n,uint32_t limit,
        uint32_t& dst,uint32_t& from,uint32_t& length) {
        const auto lo=std::max<int64_t>({0,-int64_t(x),-int64_t(src)});
        const auto hi=std::min<int64_t>({n,int64_t(limit)-x,int64_t(limit)-src});
        if (hi<=lo) return false;
        dst=x+lo; from=src+lo; length=hi-lo;
        return true;
    }
    static bool overlap(const Piece& a,bool srcA,const Piece& b,bool srcB) {
        uint64_t ax=srcA?a.sx:a.x,ay=srcA?a.sy:a.y;
        uint64_t bx=srcB?b.sx:b.x,by=srcB?b.sy:b.y;
        return ax<bx+b.w && bx<ax+a.w && ay<by+b.h && by<ay+a.h;
    }
    bool barrier(const Piece& next) const {
        for (size_t i=0;i<count;++i) {
            const auto& p=pieces[i];
            if (overlap(p,false,next,false)) return true;
            if (copy && (overlap(p,false,next,true)||overlap(p,true,next,false))) return true;
        }
        return false;
    }
    using Tile=std::array<uint32_t,N>;
    static Surface view(Tile& t) {
        return {reinterpret_cast<uint8_t*>(t.data()),N*4,W,H,W*4};
    }
    bool flush(TiledRenderer& r, Surface s) {
        if (!count) return true;
        const auto pixel=[s](size_t x,size_t y){return s.pixels+y*s.pitch+x*4;};
        size_t pos=0;
        if (copy) {
            // Capture the complete source of each scroll before touching output.
            src.fill(0);
            for (size_t i=0;i<count;++i) {
                const auto& p=pieces[i];
                for (uint32_t j=0;j<p.h;++j) {
                    memcpy(src.data()+pos,pixel(p.sx,p.sy+j),4*p.w);
                    pos+=p.w;
                }
            }
        }
        Rect tile{0,0,std::min(W,used),(used+W-1)/W};
        // The normal renderer can complete via CPU. Do not retry on failure.
        if (copy ? !r.copy(view(dst),0,0,view(src),tile)
                 : !r.fill(view(dst),tile,color)) return false;
        pos=0;
        for (size_t i=0;i<count;++i) {
            const auto& p=pieces[i];
            for (uint32_t j=0;j<p.h;++j) {
                memcpy(pixel(p.x,p.y+j),dst.data()+pos,4*p.w);
                pos+=p.w;
            }
        }
        count=used=0;
        return true;
    }
    Tile src{},dst{};
    std::array<Piece,64> pieces{};
    unsigned count=0,used=0;
    uint32_t color=0;
    bool copy=false;
public:
    // Keep this object on the heap. Ops and canvas must not alias each other.
    // On false discard this frame. Never replay a possibly completed prefix.
    bool draw(TiledRenderer& r,Surface s,const Op* list,size_t length) {
        count=used=0;
        if (!s.valid() || (length && !list)) return false;
        for (size_t i=0;i<length;++i) {
            const auto& op=list[i];
            if (!op.copy && (op.from.x!=op.x || op.from.y!=op.y)) return false;
        }
        for (size_t i=0;i<length;++i) {
            const auto& op=list[i];
            Piece p{};
            if (!axis(op.x,op.from.x,op.from.width,s.width,p.x,p.sx,p.w)
                || !axis(op.y,op.from.y,op.from.height,s.height,p.y,p.sy,p.h)) continue;
            const auto n=uint64_t(p.w)*p.h;
            if (n>N) {
                if (!flush(r,s)) return false;
                if (op.copy ? !r.copy(s,op.x,op.y,s,op.from)
                            : !r.fill(s,op.from,op.color)) return false;
                continue;
            }
            if (count && (copy!=op.copy || (!copy && color!=op.color)
                || count==pieces.size() || used+n>N || barrier(p))) {
                if (!flush(r,s)) return false;
            }
            color=op.color; copy=op.copy;
            pieces[count++]=p; used+=n;
        }
        return flush(r,s);
    }
};
}
