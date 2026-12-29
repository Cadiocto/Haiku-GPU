// SPDX-License-Identifier: MIT
// Private libva 1.22 VLD transport. Interpret driver-owned copies only.
// The kernel must repeat its own validation of every submitted snapshot.
#pragma once
#include "RenderMediaVld.h"
#include <va/va.h>
#include <string.h>

namespace n150_tiles {
constexpr unsigned maxTiles=(RENKU_VLD_MAX_PARTS-1)/2;
constexpr unsigned maxAxis=64;

struct Grid {
	unsigned cols,rows;
	uint16_t x[maxAxis+1],y[maxAxis+1];

	static bool axis(unsigned blocks,unsigned count,bool uniform,const uint16_t* minus1,
		uint16_t* starts)
	{
		if (!count || count>maxAxis || count>blocks) return false;
		unsigned power=1;
		while (power<count) power*=2;
		const unsigned step=(blocks+power-1)/power;
		unsigned position=0;
		for (unsigned i=0;i<count;++i) {
			starts[i]=uint16_t(position);
			const unsigned remaining=blocks-position;
			// The last span is implicit. Each array has only 63 entries.
			const unsigned span=uniform ? (step<remaining ? step:remaining)
				: i+1==count ? remaining:minus1[i]+1u;
			if (!span || span>remaining) return false;
			position+=span;
		}
		starts[count]=uint16_t(position);
		return position==blocks;
	}

	bool init(const VADecPictureParameterBufferAV1& p,bool ten)
	{
		const auto& seq=p.seq_info_fields.fields;
		const auto& flags=p.pic_info_fields.bits;
		cols=p.tile_cols;
		rows=p.tile_rows;
		if (p.profile || p.bit_depth_idx!=unsigned(ten) || seq.mono_chrome
			|| !seq.subsampling_x || !seq.subsampling_y || flags.large_scale_tile
			|| p.anchor_frames_num || p.anchor_frames_list
			|| p.film_grain_info.film_grain_info_fields.bits.apply_grain
			|| cols*rows>maxTiles || p.context_update_tile_id>=cols*rows)
			return false;
		unsigned width=p.frame_width_minus1+1u;
		const unsigned height=p.frame_height_minus1+1u;
		if (width<16 || width>8192 || height<16 || height>8192) return false;
		if (flags.use_superres) {
			const unsigned denom=p.superres_scale_denominator;
			if (denom<9 || denom>16) return false;
			width=(width*8+denom/2)/denom;
			if (width<16) width=16;
		}
		const unsigned sb=seq.use_128x128_superblock ? 128:64;
		const bool uniform=flags.uniform_tile_spacing_flag;
		if (!axis((width+sb-1)/sb,cols,uniform,p.width_in_sbs_minus_1,x)
			|| !axis((height+sb-1)/sb,rows,uniform,p.height_in_sbs_minus_1,y)) return false;
		for (unsigned col=0;col<cols;++col)
			if ((x[col+1]-x[col])*sb>4096) return false;
		return true;
	}
};

// Both pinned FFmpeg versions set inclusive group bounds in VA 1.22.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
inline unsigned first(const VASliceParameterBufferAV1& tile) { return tile.tg_start; }
inline unsigned last(const VASliceParameterBufferAV1& tile) { return tile.tg_end; }
#pragma GCC diagnostic pop

// Unpatched FFmpeg 6.1 repeats the whole group for each tile.
// Patched Renku 6.1 and FFmpeg 7.1 pass one array and payload per group.
// Normalize to one parameter/data pair per tile. The borrowed spans are
// valid only during the synchronous ioctl, including for repeated groups.
struct Av1Parts {
	renku_vld_part parts[RENKU_VLD_MAX_PARTS];
	VASliceParameterBufferAV1 parameters[maxTiles];

	bool unpack(const renku_vld_part* input,unsigned count,bool ten,unsigned& output)
	{
		if (!input || count<3 || count>RENKU_VLD_MAX_PARTS || !(count&1)
			|| input[0].type!=VAPictureParameterBufferType
			|| input[0].bytes!=sizeof(VADecPictureParameterBufferAV1)) return false;
		VADecPictureParameterBufferAV1 p;
		memcpy(&p,reinterpret_cast<const void*>(input[0].address),sizeof(p));
		Grid grid;
		// Match the owner's copied-object checks before SUBMIT. In particular,
		// no large-scale tile metadata is meaningful in this transport.
		if (!grid.init(p,ten) || p.primary_ref_frame>7) return false;
		for (auto r:p.va_reserved) if (r) return false;
		parts[0]=input[0];
		const unsigned total=grid.cols*grid.rows;
		unsigned index=0,begin=0,end=0,previousEnd=0;
		const renku_vld_part* group=nullptr;
		for (unsigned i=1;i<count;i+=2) {
			const auto& parameter=input[i];
			const auto& data=input[i+1];
			const unsigned size=sizeof(parameters[0]);
			if (parameter.type!=VASliceParameterBufferType || !parameter.bytes
				|| parameter.bytes%size || data.type!=VASliceDataBufferType
				|| !data.bytes || data.bytes>RENKU_VLD_MAX_BYTES) return false;
			const unsigned n=parameter.bytes/size;
			if (n>total-index) return false;
			for (unsigned j=0;j<n;++j,++index) {
				auto& tile=parameters[index];
				memcpy(&tile,reinterpret_cast<const void*>(parameter.address+j*size),size);
				for (auto r:tile.va_reserved) if (r) return false;
				if (tile.anchor_frame_idx || tile.tile_idx_in_tile_list
					|| tile.tile_row!=index/grid.cols || tile.tile_column!=index%grid.cols
					|| tile.slice_data_flag!=VA_SLICE_DATA_FLAG_ALL || !tile.slice_data_size
					|| tile.slice_data_offset>=data.bytes
					|| tile.slice_data_size>data.bytes-tile.slice_data_offset) return false;
				if (!index || index>end) {
					begin=first(tile);
					end=last(tile);
					if (begin!=index || end<begin || end>=total
						|| (n>1 && end-begin+1!=n)) return false;
					group=&data;
					previousEnd=0;
				}
				if (first(tile)!=begin || last(tile)!=end || tile.slice_data_offset<previousEnd)
					return false;
				if (group!=&data) {
					if (!group || n!=1 || group->bytes!=data.bytes) return false;
					if (group->address!=data.address && memcmp(reinterpret_cast<const void*>(group->address),
						reinterpret_cast<const void*>(data.address),data.bytes)) return false;
				}
				previousEnd=tile.slice_data_offset+tile.slice_data_size;
				parts[1+2*index]={uintptr_t(&tile),VASliceParameterBufferType,size};
				parts[2+2*index]={data.address+tile.slice_data_offset,VASliceDataBufferType,tile.slice_data_size};
				tile.slice_data_offset=0;
			}
		}
		if (index!=total) return false;
		output=1+2*index;
		return true;
	}
};

inline bool vp9(const VADecPictureParameterBufferVP9& p,bool ten,unsigned frameBytes)
{
	// Gen12 HCP starts at the compressed header and consumes the rest
	// of the frame. Leave at least one byte after the first partition.
	const unsigned start=p.frame_header_length_in_bytes;
	const unsigned blocks=(p.frame_width+63u)/64;
	const unsigned log=p.log2_tile_columns;
	const auto& f=p.pic_fields.bits;
	for (auto r:p.va_reserved) if (r) return false;
	if (f.frame_type && !f.intra_only && f.mcomp_filter_type>4) return false;
	// Each VP9 tile column is at most 64 superblocks, and a split
	// requires at least four superblocks per column.
	if (log>6 || blocks>(64u<<log) || (log && (blocks>>log)<4)) return false;
	return p.frame_width>=16 && p.frame_width<=8192 && p.frame_height>=16 && p.frame_height<=8192
		&& p.profile==(ten ? 2:0) && p.bit_depth==(ten ? 10:8)
		&& p.pic_fields.bits.subsampling_x && p.pic_fields.bits.subsampling_y
		&& p.log2_tile_rows<=2
		&& p.filter_level<=63 && p.sharpness_level<=7
		&& start && p.first_partition_size && start+p.first_partition_size<frameBytes;
}

// Validate the full raster before forwarding a frame to HCP. VP9 uses
// big-endian byte lengths for all but the final tile. These prefixes
// remain in the indirect buffer along with the compressed header.
inline bool vp9Tiles(const VADecPictureParameterBufferVP9& p,bool ten,
	const uint8_t* frame,unsigned bytes)
{
	if (!frame || bytes>RENKU_VLD_MAX_BYTES || !vp9(p,ten,bytes)) return false;
	const unsigned count=1u<<(p.log2_tile_columns+p.log2_tile_rows);
	unsigned offset=p.frame_header_length_in_bytes+p.first_partition_size;
	for (unsigned i=1;i<count;++i) {
		if (bytes-offset<4) return false;
		const auto* b=frame+offset;
		const uint32_t length=(uint32_t(b[0])<<24)|(uint32_t(b[1])<<16)|(b[2]<<8)|b[3];
		offset+=4;
		if (!length || length>=bytes-offset) return false;
		offset+=length;
	}
	return offset<bytes;
}

}
