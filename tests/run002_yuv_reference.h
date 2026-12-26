// SPDX-License-Identifier: MIT
#ifndef RENKU_TEST_YUV_REFERENCE_H
#define RENKU_TEST_YUV_REFERENCE_H

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

// Independent floating-point oracle from the pre-encode planar sample stream.
static void checkBgra(const uint8_t* planar,bool p010,bool hd,unsigned width,
	unsigned height,const uint8_t* pixels,size_t pitch)
{
	const double kr=hd ? .2126 : .299,kb=hd ? .0722 : .114;
	const auto sample=[&](size_t i)->double {
		return p010 ? (planar[i*2]+256*planar[i*2+1])/4.0 : planar[i];
	};
	const size_t cw=(width+1)/2,ch=(height+1)/2;
	for (unsigned y=0;y<height;++y) for (unsigned x=0;x<width;++x) {
		const size_t pair=size_t(width)*height+y/2*cw+x/2;
		const double level=(sample(y*width+x)-16)*255/219;
		const double blue=level+2*(1-kb)*(sample(pair)-128)*255/224;
		const double red=level+2*(1-kr)*(sample(pair+cw*ch)-128)*255/224;
		const double green=(level-kr*red-kb*blue)/(1-kr-kb);
		const double bgr[]={blue,green,red};
		const auto* p=pixels+y*pitch+4*x;
		for (unsigned i=0;i<3;++i) {
			const int expected=bgr[i]<0 ? 0 : bgr[i]>255 ? 255 : int(bgr[i]+0.5);
			assert(p[i]>=expected-1 && p[i]<=expected+1);
		}
		assert(p[3]==255);
	}
}

#endif
