// SPDX-License-Identifier: MIT
// Test the *actual* client readback predicates without a GPU, kernel
// admission, or a simulated physical completion.
#define main irisClientMain
#include "../../experiments/run002/rcs/iris-client.cpp"
#undef main
#include <cassert>
#include <vector>

using namespace n150_gl;
using Pixels=std::vector<uint8_t>;

static unsigned rotateIndex(unsigned x,unsigned y,unsigned w)
{
    return 1024*((y/32)*(w/32)+x/32)+128*((x%32)/4)+4*(y%32)+x%4;
}

// Generate each input as an independent plane, as the client uploads it.
// Independently rotate texel coordinates by quarter turns. Unlike the old
// client comparison, the production oracle does not inspect these arrays.
static Pixels texture(unsigned seq,bool badUpload)
{
    uint8_t input[2][64][64][4]={};
    for (unsigned plane=0;plane<2;++plane) {
        const unsigned n=plane?32:64;
        for (unsigned y=0;y<n;++y) for (unsigned x=0;x<n;++x) {
            auto* p=input[plane][y][x];
            p[0]=uint8_t(7*seq+3*x+plane*51);
            p[1]=uint8_t(13*y+5*seq+plane*73);
            p[2]=uint8_t(11*x+17*y+19*seq+plane*97);
            p[3]=plane?uint8_t(85*((x+y+seq)%4)):255;
        }
    }
    // A corrupted host upload is self-consistent with an oracle that
    // compares against that same upload. Pick an always-visible pixel.
    if (badUpload) input[0][0][0][0]^=0x40;
    Pixels result(128*128*4);
    for (unsigned y=0;y<128;++y) for (unsigned x=0;x<128;++x) {
        unsigned u=x/4,v=y/4;
        for (unsigned i=0;i<seq%4;++i) {
            const unsigned next=31-u; u=v; v=next;
        }
        const auto* fg=input[1][v][u];
        const auto* bg=input[0][y/2][x/2];
        auto* p=&result[4*(128*y+x)];
        for (unsigned c=0;c<3;++c) p[c]=(bg[c]*(255-fg[3])+fg[c]*fg[3]+127)/255;
        p[3]=255;
    }
    return result;
}

static Pixels triangle(unsigned seq,int w,int h)
{
    Pixels result(w*h*4);
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
        const int px=4*x+2,py=4*y+2;
        bool inside=false;
        switch(seq%4) {
            case 0: inside=py>16 && px<113 && py<px-1; break;
            case 1: inside=px<113 && py<112 && px+py>129; break;
            case 2: inside=py<112 && px>17 && py>px-1; break;
            case 3: inside=px>17 && py>16 && px+py<129; break;
        }
        auto* p=&result[4*(w*y+x)];
        p[0]=inside?255:0; p[1]=inside?seq:0; p[2]=inside?0:255; p[3]=255;
    }
    return result;
}

static Pixels tileRoundtrip(const Pixels& source,unsigned w,unsigned h)
{
    // Test-only untile; padded tile extent is not evidence that the kernel
    // accepts the layout or that a native memory binding was created.
    const unsigned stride=(w+31)&~31u,rows=(h+31)&~31u;
    Pixels tiled(stride*rows*4,0xa7),linear(w*h*4);
    for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x)
        std::memcpy(&tiled[4*rotateIndex(x,y,stride)],&source[4*(w*y+x)],4);
    // Independent inverse: enumerate the byte walk in each Y tile rather
    // than using the same index calculation in both directions.
    unsigned at=0;
    for (unsigned ty=0;ty<rows;ty+=32)
        for (unsigned tx=0;tx<stride;tx+=32)
            for (unsigned sx=0;sx<32;sx+=4)
                for (unsigned y=0;y<32;++y)
                    for (unsigned x=0;x<4;++x,at++)
                        if (tx+sx+x<w && ty+y<h)
                            std::memcpy(&linear[4*((ty+y)*w+tx+sx+x)],&tiled[4*at],4);
    return linear;
}

static Pixels panel(unsigned first,bool ten)
{
    constexpr int width=1200,height=1920,samples=256*144;
    const bool right=first==1;
    const int scale=ten?4:1,opacity=ten?149:255;
    std::vector<int> source(samples*3/2);
    for (int i=0;i<int(source.size());++i)
        source[i]=(i*17+i/7+i/239+13*first+ten)%(256*scale);
    Pixels result(width*height*4,0);
    for (int y=0;y<width;++y) for (int x=0;x<height;++x) {
        const int row=right?height-1-x:x,col=right?width-1-y:y;
        auto* out=&result[4*(width*row+col)];
        const int rgb[3]={uint8_t(7*x+y),uint8_t(13*y),uint8_t(x+3*y)};
        for (unsigned c=0;c<3;c++) out[c]=rgb[c];
        out[3]=255;
        if (y<168 || y>=1032 || x<192 || x>=1728 || (x>=789 && x<1043)) continue;
        const int u=(x-192)/6,v=(y-168)/6;
        const int l=76309*(source[v*256+u]-16*scale);
        const int offset=samples+(v/2)*256+(u&~1);
        const int cb=source[offset]-128*scale,cr=source[offset+1]-128*scale;
        const int value[3]={l+cr*(right?117489:104597),
            l-cb*(right?13975:25675)-cr*(right?34925:53279),
            l+cb*(right?138438:132201)};
        for (unsigned c=0;c<3;++c) {
            int clipped=(value[c]+32768*scale)/(65536*scale);
            if (clipped<0) clipped=0;
            if (clipped>255) clipped=255;
            out[c]=(clipped*opacity+rgb[c]*(255-opacity)+127)/255;
        }
    }
    return result;
}

int main()
{
    unsigned linear=0,tiled=0,stale=0,corrupt=0;
    for (unsigned seq=1;seq<=32;++seq) {
        const unsigned offset=(seq-1)%16;
        const int w=offset>=4 && offset<8?40:32,h=offset>=8 && offset<12?36:32;
        auto draw=triangle(seq,w,h);
        auto tex=texture(seq,false);
        assert(match(draw.data(),seq,w,h) && matchTexture(tex.data(),seq)); linear+=2;
        auto d2=tileRoundtrip(draw,w,h),t2=tileRoundtrip(tex,128,128);
        assert(d2==draw && t2==tex && match(d2.data(),seq,w,h) && matchTexture(t2.data(),seq)); tiled+=2;
        const unsigned old=seq==1?32:seq-1;
        assert(!match(draw.data(),old,w,h) && !matchTexture(tex.data(),old)); stale+=2;
        draw.back()^=1; tex[4*(65*128+73)+2]^=1;
        assert(!match(draw.data(),seq,w,h) && !matchTexture(tex.data(),seq)); corrupt+=2;
    }
    for (unsigned first: {1u,17u}) for (bool ten:{false,true}) {
        auto image=panel(first,ten);
        assert(matchPanel(image.data(),first,ten)); linear++;
        assert(!matchPanel(image.data(),first,!ten)
            && !matchPanel(image.data(),first==1?17:1,ten)); stale+=2;
        image.back()^=1;
        assert(!matchPanel(image.data(),first,ten)); corrupt++;
    }
    // Apply the bad upload to the second frame of each open: both are
    // guaranteed to mix a non-opaque texel at (0,0).
    for (unsigned seq:{2u,18u}) {
        auto bad=texture(seq,true);
        assert(!matchTexture(bad.data(),seq)); corrupt++;
    }
    const RcsReceipt before{1,sizeof(RcsReceipt),11,9,9,0,0};
    RcsReceipt after{1,sizeof(RcsReceipt),11,10,10,0,0};
    assert(freshFrameReceipt(before,after));
    assert(!freshFrameReceipt(before,before)); // setup-only
    auto v=after; v.completed=9; assert(!freshFrameReceipt(before,v)); // queued
    v=after; v.openGeneration++; assert(!freshFrameReceipt(before,v));
    v=after; v.resets++; assert(!freshFrameReceipt(before,v));
    v=after; v.faults++; assert(!freshFrameReceipt(before,v));
    v=after; v.version=0; assert(!freshFrameReceipt(v,after));
    std::printf("PASS independent client oracle linear=%u tiled_roundtrip=%u stale_refused=%u corrupt_refused=%u receipts=1/6 GPU=NOT_RUN\n",
        linear,tiled,stale,corrupt);
}
