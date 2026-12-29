// SPDX-License-Identifier: MIT
// Gen12 bitstream command fragments for private, copied picture parameters.
// Offsets are relative to one bounded indirect data object, never user VAs.
// A complete batch also needs the owner's address, picture, CDF/probability,
// synchronization and context state. Do not execute fragments alone.
#pragma once
#include "libva/Run002VldTiles.h"
#include "Gen12Filters.h"

namespace n150_tiles {
struct Gen12TileBatch {
	uint32_t words[maxTiles*9];
	unsigned used=0;
	// Publish both fragments together only after complete validation.
	Gen12Filters filter;

	bool hcp(const VADecPictureParameterBufferVP9& p,bool ten,unsigned frameBytes,
		const VASliceParameterBufferVP9& slice,const uint8_t* frame)
	{
		used=filter.used=0;
		if (slice.slice_data_size!=frameBytes || slice.slice_data_offset
			|| slice.slice_data_flag!=VA_SLICE_DATA_FLAG_ALL || !vp9Tiles(p,ten,frame,frameBytes)
			|| !filter.hcp(p,slice,ten)) return false;
		const unsigned start=p.frame_header_length_in_bytes;
		// HCP_BSD_OBJECT includes the compressed header and all tiles.
		words[0]=0x73a00001;
		words[1]=frameBytes-start;
		words[2]=start;
		used=3;
		return true;
	}

	bool avp(const VADecPictureParameterBufferAV1& p,bool ten,
		const VASliceParameterBufferAV1* tiles,unsigned count,unsigned packedBytes)
	{
		used=filter.used=0;
		Grid grid;
		if (!tiles || !packedBytes || packedBytes>RENKU_VLD_MAX_BYTES
			|| !grid.init(p,ten) || count!=grid.cols*grid.rows) return false;
		unsigned offset=0,begin=0,end=0,group=0;
		for (unsigned i=0;i<count;++i) {
			const auto& t=tiles[i];
			const unsigned col=i%grid.cols,row=i/grid.cols;
			if (t.tile_column!=col || t.tile_row!=row || t.slice_data_offset
				|| t.slice_data_flag!=VA_SLICE_DATA_FLAG_ALL || !t.slice_data_size
				|| t.slice_data_size>packedBytes-offset) return false;
			if (!i || i>end) {
				if (i) ++group;
				begin=i;
				end=last(t);
				if (end<i || end>=count) return false;
			}
			if (first(t)!=begin || last(t)!=end) return false;
			const unsigned x=grid.x[col],y=grid.y[row];
			const unsigned width=grid.x[col+1]-x,height=grid.y[row+1]-y;
			if (x>=1024 || y>=1024 || width>64 || height>1024) return false;
			const auto& flags=p.pic_info_fields.bits;
			// Single-pipe AVP_TILE_CODING. The context-update tile is
			// the only tile that can write the frame-end CDF.
			uint32_t* cmd=words+i*9;
			cmd[0]=0x71950004;
			cmd[1]=i|((i-begin)<<12)|(group<<24);
			cmd[2]=x|(y<<16);
			cmd[3]=(width-1)|((height-1)<<16);
			cmd[4]=(uint32_t(row+1==grid.rows)<<25)|(uint32_t(col+1==grid.cols)<<26)
				|(uint32_t(i==begin)<<27)|(uint32_t(i==end)<<28)|(uint32_t(i+1==count)<<29)
				|(uint32_t(flags.disable_cdf_update)<<30)
				|(uint32_t(flags.disable_frame_end_update_cdf || i!=p.context_update_tile_id)<<31);
			cmd[5]=1|((grid.cols-1)<<12)|((grid.rows-1)<<22);
			// AVP_BSD_OBJECT follows each tile's coding state. The private
			// bitstream is the ordered concatenation of the exact VA spans.
			cmd[6]=0x71a00001;
			cmd[7]=t.slice_data_size;
			cmd[8]=offset;
			offset+=t.slice_data_size;
		}
		if (offset!=packedBytes || !filter.avp(p)) return false;
		used=count*9;
		return true;
	}
};
}
