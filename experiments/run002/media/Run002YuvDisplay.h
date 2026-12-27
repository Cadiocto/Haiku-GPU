// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_YUV_DISPLAY_H
#define RENKU_RUN002_YUV_DISPLAY_H

#include "gmmlib/LinearSurface.h"
#include <stddef.h>

namespace n150_media {

// The decoder supplies the matrix and range. Unsupported colorimetry must
// be handed to the application's converter. No HDR transfer or tone mapping.
enum class SdrMatrix { Limited601, Limited709 };

// Clockwise orientation of the output bitmap, independent of desktop
// rotation. Leave this at None when the compositor already applies the turn.
enum class VideoRotation { None=0, Right=90, Half=180, Left=270 };

namespace detail {
// Called with already validated, disjoint mapped planes and B_RGB32 rows.
// Fixed-point coefficients derive from Kr/Kb = .299/.114 or .2126/.0722,
// 219 luma and 224 chroma code intervals. Keep ten bits through rounding.
template<VideoRotation Rotation>
inline void writeBgra(const uint8_t* src,const LinearSurface& layout,
	SdrMatrix matrix,uint8_t* dst,uint32_t pitch)
{
	const bool hd=matrix==SdrMatrix::Limited709;
	const int rv=hd ? 117489 : 104597, bu=hd ? 138438 : 132201;
	const int gu=hd ? 13975 : 25675, gv=hd ? 34925 : 53279;
	const int scale=layout.p010 ? 4 : 1;
	const unsigned stride=layout.p010 ? 2 : 1;
	const auto sample=[&](const uint8_t* p) {
		return layout.p010 ? ((int(p[1])<<2)|(p[0]>>6)) : int(*p);
	};
	const auto channel=[&](int v) {
		const int divisor=65536*scale;
		if (v<=0) return uint8_t(0);
		const int rounded=(v+divisor/2)/divisor;
		return uint8_t(rounded>255 ? 255 : rounded);
	};
	// Write directly into the target. For quarter turns, work on a small
	// band of output rows at a time instead of striding over a whole frame.
	constexpr bool quarter=Rotation==VideoRotation::Right || Rotation==VideoRotation::Left;
	const unsigned band=quarter ? 32 : layout.width;
	for (unsigned left=0;left<layout.width;left+=band) {
		const unsigned end=left+band<layout.width ? left+band : layout.width;
		for (unsigned y=0;y<layout.height;++y) {
			const auto* luma=src+layout.yOffset+size_t(y)*layout.yPitch;
			const auto* uv=src+layout.uvOffset+size_t(y/2)*layout.uvPitch;
			const unsigned v=Rotation==VideoRotation::Right || Rotation==VideoRotation::Half
				? layout.height-1-y : y;
			for (unsigned x=left;x<end;x+=2) {
				const auto* pair=uv+x*stride;
				const int cb=sample(pair)-128*scale, cr=sample(pair+stride)-128*scale;
				const int red=rv*cr, blue=bu*cb, green=-gu*cb-gv*cr;
				for (unsigned i=x;i<x+2 && i<end;++i) {
					const int level=76309*(sample(luma+i*stride)-16*scale);
					const unsigned u=Rotation==VideoRotation::Left || Rotation==VideoRotation::Half
						? layout.width-1-i : i;
					auto* pixel=dst+size_t(quarter ? u : v)*pitch+4*(quarter ? v : u);
					pixel[0]=channel(level+blue);
					pixel[1]=channel(level+green);
					pixel[2]=channel(level+red);
					pixel[3]=255;
				}
			}
		}
	}
}
}
}
#endif
