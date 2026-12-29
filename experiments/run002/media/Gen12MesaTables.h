// SPDX-License-Identifier: MIT
// Build in an isolated translation unit with the pinned Mesa ANV headers
// on the include path. Do not copy their preprocessor names into the driver.
#pragma once
#include "Gen12Entropy.h"
#include <stddef.h>
#include <av1_tables.h>
#include <vp9_tables.h>

namespace n150_tiles {
static_assert(sizeof(Av1Table)==av1_cdf_max_num_bytes);
static_assert(sizeof(Vp9Table)==sizeof(vp9_frame_context));
static_assert(offsetof(vp9_frame_context,inter_mode_probs)==Vp9Table::inter);
static_assert(offsetof(vp9_frame_context,seg_tree_probs)==Vp9Table::seg);

// Expand the 16-bit inverse CDF values into 64-byte cache lines, with
// zero padding at the end of each partial line. Setup only, before use.
inline bool loadGen12Defaults(Gen12Defaults& out)
{
	memset(&out,0,sizeof(out));
	for (unsigned i=0;i<4;++i) {
		auto& dst=out.cdf[i];
		const auto fill=[&](const auto& layout) {
			for (const auto& field:layout) {
				const unsigned n=field.entry_count_per_cl;
				if (!n || n>32 || !field.init_data) return false;
				for (unsigned k=0;k<field.entry_count_total;++k) {
					const unsigned line=field.start_cl+k/n;
					if (line>=236) return false;
					dst.entries[line*32+k%n]=field.init_data[k];
				}
			}
			return true;
		};
		if (!fill(av1_cdf_intra_part1) || !fill(av1_cdf_intra_part2) || !fill(av1_cdf_inter)
			|| (i==0 && !fill(av1_cdf_intra_coeffs_0)) || (i==1 && !fill(av1_cdf_intra_coeffs_1))
			|| (i==2 && !fill(av1_cdf_intra_coeffs_2)) || (i==3 && !fill(av1_cdf_intra_coeffs_3)))
			return false;
	}

	// Copy into the byte image at the layout's checked offsets. Avoid
	// allocating a second frame context on the kernel stack.
#define N150_VP9_SET(table,field,source) do { \
	static_assert(sizeof(vp9_frame_context::field)==sizeof(source)); \
	memcpy(table.bytes+offsetof(vp9_frame_context,field),&source,sizeof(source)); \
} while (false)
#define N150_VP9_DEFAULT(field) N150_VP9_SET(out.inter,field,default_##field)
	N150_VP9_DEFAULT(tx_probs);
	N150_VP9_DEFAULT(coef_probs_4x4);
	N150_VP9_DEFAULT(coef_probs_8x8);
	N150_VP9_DEFAULT(coef_probs_16x16);
	N150_VP9_DEFAULT(coef_probs_32x32);
	N150_VP9_DEFAULT(skip_probs);
	N150_VP9_DEFAULT(seg_tree_probs);
	N150_VP9_DEFAULT(seg_pred_probs);
	out.key=out.inter;
	N150_VP9_SET(out.key,partition_probs,vp9_kf_partition_probs);
	N150_VP9_SET(out.key,uv_mode_probs,vp9_kf_uv_mode_probs);
	N150_VP9_DEFAULT(inter_mode_probs);
	N150_VP9_DEFAULT(switchable_interp_prob);
	N150_VP9_DEFAULT(intra_inter_prob);
	N150_VP9_DEFAULT(comp_inter_prob);
	N150_VP9_DEFAULT(single_ref_prob);
	N150_VP9_DEFAULT(comp_ref_prob);
	N150_VP9_DEFAULT(y_mode_prob);
	N150_VP9_DEFAULT(partition_probs);
	N150_VP9_DEFAULT(uv_mode_probs);
	N150_VP9_SET(out.inter,nmvc,default_nmv_context);
#undef N150_VP9_DEFAULT
#undef N150_VP9_SET
	return true;
}
}
