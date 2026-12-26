// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_YUV_DISPLAY_H
#define RENKU_RUN002_YUV_DISPLAY_H

#include "gmmlib/LinearSurface.h"
#include <stddef.h>

namespace n150_media {

// The decoder supplies the matrix and range. Unsupported colorimetry must
// be handed to the application's converter. No HDR transfer or tone mapping.
enum class SdrMatrix { Limited601, Limited709 };

namespace detail {
// Called with already validated, disjoint mapped planes and B_RGB32 rows.
// Fixed-point coefficients derive from Kr/Kb = .299/.114 or .2126/.0722,
// 219 luma and 224 chroma code intervals. Keep ten bits through rounding.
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
	for (unsigned y=0;y<layout.height;++y) {
		const auto* luma=src+layout.yOffset+size_t(y)*layout.yPitch;
		const auto* uv=src+layout.uvOffset+size_t(y/2)*layout.uvPitch;
		auto* row=dst+size_t(y)*pitch;
		for (unsigned x=0;x<layout.width;x+=2) {
			const auto* pair=uv+x*stride;
			const int u=sample(pair)-128*scale, v=sample(pair+stride)-128*scale;
			const int red=rv*v, blue=bu*u, green=-gu*u-gv*v;
			for (unsigned i=x;i<x+2 && i<layout.width;++i) {
				const int level=76309*(sample(luma+i*stride)-16*scale);
				row[4*i]=channel(level+blue);
				row[4*i+1]=channel(level+green);
				row[4*i+2]=channel(level+red);
				row[4*i+3]=255;
			}
		}
	}
}
}
}
#endif
