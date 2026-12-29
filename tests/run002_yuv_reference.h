// SPDX-License-Identifier: MIT
#ifndef RENKU_TEST_YUV_REFERENCE_H
#define RENKU_TEST_YUV_REFERENCE_H

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

// Independent floating-point oracle from the pre-encode planar sample stream.
static void checkBgra(const uint8_t* planar,bool p010,bool hd,unsigned width,
	unsigned height,const uint8_t* pixels,size_t pitch,unsigned clockwise=0,bool full=false)
{
	const double kr=hd ? .2126 : .299,kb=hd ? .0722 : .114;
	const auto sample=[&](size_t i)->double {
		return p010 ? (planar[i*2]+256*planar[i*2+1])/4.0 : planar[i];
	};
	const size_t cw=(width+1)/2,ch=(height+1)/2;
	// Walk destination pixels and invert the rotation before sampling YUV.
	const bool quarter=clockwise==90 || clockwise==270;
	const unsigned rows=quarter ? width : height,cols=quarter ? height : width;
	for (unsigned row=0;row<rows;++row) for (unsigned col=0;col<cols;++col) {
		unsigned x=col,y=row;
		switch (clockwise) {
			case 0: break;
			case 90: x=row; y=height-1-col; break;
			case 180: x=width-1-col; y=height-1-row; break;
			case 270: x=width-1-row; y=col; break;
			default: assert(false);
		}
		const size_t pair=size_t(width)*height+y/2*cw+x/2;
		// 10-bit samples above have been divided by four, including
		// the full-range peak of 1023 and neutral chroma at 512.
		const double peak=p010 ? 1023./4 : 255;
		const double level=(sample(y*width+x)-(full ? 0:16))*255/(full ? peak:219);
		const double blue=level+2*(1-kb)*(sample(pair)-128)*255/(full ? peak:224);
		const double red=level+2*(1-kr)*(sample(pair+cw*ch)-128)*255/(full ? peak:224);
		const double green=(level-kr*red-kb*blue)/(1-kr-kb);
		const double bgr[]={blue,green,red};
		const auto* p=pixels+row*pitch+4*col;
		for (unsigned i=0;i<3;++i) {
			const int expected=bgr[i]<0 ? 0 : bgr[i]>255 ? 255 : int(bgr[i]+0.5);
			assert(p[i]>=expected-1 && p[i]<=expected+1);
		}
		assert(p[3]==255);
	}
}

#endif
