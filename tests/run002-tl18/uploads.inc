// SPDX-License-Identifier: MIT
// Test the production transfer loop with an independent, whole-image
// reference. Unread bytes in the CPU snapshot must be deterministic.
#include "RenderFrameAbi.h"
namespace uploads {
using status_t=int;
constexpr status_t B_OK=0;
unsigned calls=0,stopAt=0;
status_t user_memcpy(void* dst,const void* src,size_t size)
{
	if (++calls==stopAt) {
		memcpy(dst,src,size/2);
		return -1;
	}
	memcpy(dst,src,size);
	return B_OK;
}
#include "regions.inc"

void check()
{
	constexpr unsigned w=N150_FRAME_WIDTH,h=N150_FRAME_HEIGHT;
	std::vector<uint32_t> input(w*h),expected(w*h),scratch(w*h,0xdeadbeef);
	for (unsigned i=0;i<w*h;++i) input[i]=0xf0000000+i;
	unsigned tested=0;
	const auto run=[&](FrameList list) {
		FramePackets valid{};
		assert(packFrame(list,valid));
		n150_frame_command q{};
		q.count=list.count;
		q.input=uintptr_t(input.data());
		std::fill(expected.begin(),expected.end(),0);
		unsigned copies=0;
		for (unsigned i=0;i<list.count;++i) {
			const auto& r=list.rect[i];
			q.rect[i]={r.x,r.y,r.w,r.h,r.fromX,r.fromY,r.color,uint32_t(r.op)};
			if (r.op==BltOperation::Fill) continue;
			copies+=r.w==w ? 1:r.h;
			for (unsigned y=r.fromY;y<r.fromY+r.h;++y)
				for (unsigned x=r.fromX;x<r.fromX+r.w;++x)
					expected[y*w+x]=input[y*w+x];
		}
		if (copies) {
			calls=0;
			stopAt=1+copies/2;
			assert(transferRegions(q,scratch.data(),true)<0 && calls==stopAt);
		}
		calls=stopAt=0;
		assert(transferRegions(q,scratch.data(),true)==B_OK && calls==copies);
		assert(scratch==expected);
		++tested;
	};
	const auto copy=[&](unsigned x,unsigned y,unsigned width,unsigned height) {
		run({1,w,h,1,{{0,0,width,height,x,y,0,BltOperation::Copy}}});
	};
	copy(0,0,w,h);
	copy(0,0,w,h/2-1);
	copy(0,0,w,h/2);
	copy(0,h/2,w,h/2);
	copy(0,57,w,h/2+1);
	copy(0,0,w-1,h-1);
	copy(1,1,w-1,h-1);
	copy(311,15,1510,1111);
	copy(960,0,960,h);
	copy(961,0,959,h);
	run({1,w,h,2,{{0,0,960,h,710,0,0,BltOperation::Copy},
		{960,0,960,h,470,0,0,BltOperation::Copy}}});
	run({1,w,h,1,{{0,0,w,h,0,0,0xff123456,BltOperation::Fill}}});
	// Ordered, separated bands, plus reversed order and a shifted source.
	// Every fault injected into the download must abort immediately.
	for (const unsigned n:{2u,7u,16u}) {
		FrameList band{1,w,h,n,{}};
		for (unsigned i=0;i<n;++i) {
			const auto x=7+107*i;
			band.rect[i]={x,73,93,9,x,73,0,BltOperation::Copy};
		}
		run(band);
		n150_frame_command q{};
		q.count=n;
		q.output=uintptr_t(scratch.data());
		std::fill(expected.begin(),expected.end(),0xfeedface);
		for (unsigned i=0;i<n;++i) {
			const auto& r=band.rect[i];
			q.rect[i]={r.x,r.y,r.w,r.h,r.fromX,r.fromY,r.color,uint32_t(r.op)};
			for (unsigned y=r.y;y<r.y+r.h;++y)
				for (unsigned x=r.x;x<r.x+r.w;++x) expected[y*w+x]=input[y*w+x];
		}
		for (unsigned fail=1;fail<=n*9;++fail) {
			stopAt=fail;
			calls=0;
			assert(transferRegions(q,input.data(),false)<0 && calls==fail);
		}
		calls=stopAt=0;
		std::fill(scratch.begin(),scratch.end(),0xfeedface);
		assert(transferRegions(q,input.data(),false)==B_OK && calls==n*9 && scratch==expected);
		std::swap(band.rect[0],band.rect[n-1]);
		run(band);
		std::swap(band.rect[0],band.rect[n-1]);
		band.rect[n-1].fromX=band.rect[0].x;
		run(band);
	}
	printf("PASS regional uploads=%u partial=%u dense, offset, overlapping, zero gaps GPU=NOT_RUN\n",
		tested,tested-1);
}
}
