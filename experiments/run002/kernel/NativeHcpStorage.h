// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_HCP_STORAGE_H
#define RENKU_RUN002_NATIVE_HCP_STORAGE_H
#include <stdint.h>

namespace n150_media {

// Single-pipe Gen12 HEVC, no compression or internal row-store cache.
// All quantities are bytes except uvRows. Reuse scratch only after idle.
// Keep an independent decoded surface and temporal MV buffer per live target.
struct HevcStorage {
	struct Store { uint32_t line,tileLine,tileColumn; };
	Store deblock,metadata,sao;
	uint32_t pitch,uvRows,surfaceBytes,mvBytes;

	// Match MhwVdboxHcpInterfaceG12::GetHevcBufferSize(), including its
	// 16-pixel grid workaround for every CTB size. Bounds checked before
	// all shifts and products. These are minima, before page rounding.
	static bool plan(unsigned w,unsigned h,unsigned depth,unsigned log2Ctb,HevcStorage& out)
	{
		if (!w || !h || ((w|h)&7) || w>4096 || h>4096
			|| (depth!=8 && depth!=10) || log2Ctb<4 || log2Ctb>6) return false;
		const unsigned x=(w+15)/16,y=(h+15)/16;
		const unsigned bytes=depth==8 ? 1 : 2;
		const unsigned units=1u<<(log2Ctb-2);
		const unsigned row=units*bytes/2,col=((2*units+3)*bytes+3)/4;
		const unsigned meta=log2Ctb==6 ? 2 : 1;
		// In the pinned Gen12 implementation, 8 and 10 bit share the
		// first SAO row. Only the 12-bit mode uses the second row.
		const unsigned saoRow=units/4+1;
		const unsigned saoCol=log2Ctb==4 ? 8 : log2Ctb==5 ? 10 : 18;
		out.deblock={64*row*x,128*row*x,128*col*y};
		out.metadata={64*meta*x,128*meta*x,128*meta*y};
		out.sao={64*saoRow*x,128*saoRow*x,64*saoCol*y};
		out.pitch=(w*bytes+127)&~127u;
		out.uvRows=(h+63)&~63u;
		out.surfaceBytes=out.pitch*out.uvRows*3/2;
		const unsigned a=((w+63)/64)*y,b=((w+31)/32)*((h+31)/32);
		out.mvBytes=64*(((a>b ? a : b)+1)&~1u);
		return true;
	}
};

} // namespace n150_media
#endif
