// SPDX-License-Identifier: MIT
// Both VA buffer layouts must produce the same borrowed VLD tile spans.
#include "Run002VldTiles.h"
#include <cassert>
#include <cstdio>

using namespace n150_tiles;
using Picture=VADecPictureParameterBufferAV1;
using Tile=VASliceParameterBufferAV1;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
static void av1(bool ten,bool repeated)
{
    Picture p{};
    p.seq_info_fields.fields.subsampling_x=p.seq_info_fields.fields.subsampling_y=1;
    p.frame_width_minus1=383;
    p.frame_height_minus1=191;
    p.bit_depth_idx=ten;
    p.tile_cols=3;
    p.tile_rows=2;
    p.width_in_sbs_minus_1[0]=0;
    p.width_in_sbs_minus_1[1]=2;
    p.height_in_sbs_minus_1[0]=1;
    p.context_update_tile_id=4;
    p.primary_ref_frame=7;
    Tile t[6]{};
    // Three groups with 2, 1 and 3 tiles, and local offsets after size prefixes.
    const unsigned start[]={0,2,3,6};
    uint8_t bytes[6][8]{};
    renku_vld_part in[13]={{uintptr_t(&p),VAPictureParameterBufferType,sizeof(p)}};
    unsigned n=1;
    for (unsigned g=0;g<3;++g) {
        const auto first=start[g],end=start[g+1];
        const unsigned length=3*(end-first)-1;
        for (unsigned i=first;i<end;++i) {
            t[i].tg_start=first;
            t[i].tg_end=end-1;
            t[i].tile_row=i/3;
            t[i].tile_column=i%3;
            t[i].slice_data_size=2;
            t[i].slice_data_offset=3*(i-first)+(i+1<end);
            if (i+1<end) bytes[first][3*(i-first)]=1;
            bytes[first][t[i].slice_data_offset]=i+10;
            bytes[first][t[i].slice_data_offset+1]=i+100;
        }
        const unsigned step=repeated ? 1:end-first;
        for (unsigned i=first;i<end;i+=step) {
            if (i!=first) memcpy(bytes[i],bytes[first],length);
            in[n++]={uintptr_t(&t[i]),VASliceParameterBufferType,unsigned(sizeof(Tile)*step)};
            in[n++]={uintptr_t(bytes[i]),VASliceDataBufferType,length};
        }
    }
    Grid grid;
    assert(grid.init(p,ten) && grid.x[1]==1 && grid.x[2]==4 && grid.x[3]==6
        && grid.y[1]==2 && grid.y[2]==3);
    Av1Parts result;
    unsigned count=0;
    auto accept=[&] { return result.unpack(in,n,ten,count); };
    assert(accept() && count==13 && !result.unpack(in,n,!ten,count));
    for (unsigned i=0;i<6;++i) {
        const auto& d=result.parts[2+2*i];
        const auto* payload=reinterpret_cast<const uint8_t*>(d.address);
        assert(d.bytes==2 && payload[0]==i+10 && payload[1]==i+100);
        assert(!result.parameters[i].slice_data_offset && result.parameters[i].slice_data_size==2);
    }
    if (repeated) {
        bytes[5][0]^=1;
        assert(!accept());
        bytes[5][0]^=1;
    }
    auto reject=[&](auto& field,auto bad) {
        const auto saved=field;
        field=bad;
        assert(!accept());
        field=saved;
    };
    reject(t[4].slice_data_offset,1);
    reject(t[3].tg_start,2);
    reject(t[1].slice_data_size,UINT32_MAX);
    reject(t[5].anchor_frame_idx,1);
    reject(t[4].tile_idx_in_tile_list,2);
    reject(t[0].va_reserved[0],1);
    reject(p.va_reserved[0],1);
    reject(p.primary_ref_frame,8);
    assert(accept() && count==13);
}
#pragma GCC diagnostic pop

static void vp9(bool ten)
{
    VADecPictureParameterBufferVP9 p{};
    p.frame_width=640;
    p.frame_height=384;
    p.pic_fields.bits.subsampling_x=p.pic_fields.bits.subsampling_y=1;
    p.log2_tile_columns=p.log2_tile_rows=1;
    p.frame_header_length_in_bytes=4;
    p.first_partition_size=2;
    p.bit_depth=ten ? 10:8;
    p.profile=ten ? 2:0;
    uint8_t frame[]={0,0,0,0,0,0, 0,0,0,1,11, 0,0,0,2,22,23, 0,0,0,1,33, 44};
    auto accept=[&] { return vp9Tiles(p,ten,frame,sizeof(frame)); };
    assert(accept() && !vp9Tiles(p,!ten,frame,sizeof(frame)));
    for (unsigned i=0;i<sizeof(frame);++i) assert(!vp9Tiles(p,ten,frame,i));
    p.pic_fields.bits.frame_type=1;
    p.pic_fields.bits.mcomp_filter_type=4;
    assert(accept());
    p.pic_fields.bits.mcomp_filter_type=5;
    assert(!accept());
    p.pic_fields.bits.mcomp_filter_type=4;
    p.va_reserved[0]=1;
    assert(!accept());
    p.va_reserved[0]=0;
    assert(accept());
}

int main()
{
    for (unsigned ten=0;ten<2;++ten) {
        av1(ten,true);
        av1(ten,false);
        vp9(ten);
    }
    puts("PASS 8/10-bit AV1 mixed-size groups repeated/array, VP9 2x2 bounds and reserved fields VCS=NOT_RUN");
}
