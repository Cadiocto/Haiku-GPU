// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_FRAME_SCENE_H
#define RENKU_RUN002_CANDIDATE_FRAME_SCENE_H

#include <stdlib.h>
#include <string.h>
#include "LargeBlt.h"

// Read-only report client, after the hardware ledger proves a clean return.
// No display, device mappings, ioctls, new owners, or device submissions.
// Decode a scroll and two exposed strips in ordinary process memory only.
inline bool n150_frame_ram()
{
	using namespace n150_copy;
	constexpr unsigned w=1920,h=1200,n=w*h;
	constexpr uint32_t top=0xff4b73a2,left=0xff301587,guard=0x5ca7ac81;
	const FrameList list{1,w,h,3,{
		{1,1,w-1,h-1,0,0,0,BltOperation::Copy},
		{0,0,w,1,0,0,top,BltOperation::Fill},
		{0,1,1,h-1,0,0,left,BltOperation::Fill}}};
	FramePackets code{};
	if (!packFrame(list,code) || code.count!=3) return false;
	const auto& c=code.data[0];
	const auto& a=code.data[1];
	const auto& b=code.data[2];
	if (c[0]!=0x50800008 || c[1]!=(0x03000000|w*4) || c[2]!=0x10001
		|| c[3]!=((h<<16)|w) || c[4]!=0x03000000 || c[5] || c[6] || c[7]!=w*4
		|| c[8]!=0x02000000 || c[9] || a[2] || a[3]!=(65536+w)
		|| b[2]!=65536 || b[3]!=((h<<16)|1) || a[6]!=top || b[6]!=left) return false;
	for (unsigned i=1;i<3;++i) {
		const auto& p=code.data[i];
		if (p[0]!=0x54300005 || p[1]!=(0x03f00000|w*4) || p[4]!=0x03000000
			|| p[5] || p[7] || p[8] || p[9]) return false;
	}
	auto* storage=static_cast<uint32_t*>(malloc(2*(n+2)*sizeof(uint32_t)));
	if (!storage) return false;
	auto* src=storage+1;
	auto* dst=src+n+2;
	const auto pixel=[](unsigned i){return (i+37u)*0x9e3779b1u;};
	src[-1]=src[n]=dst[-1]=dst[n]=guard;
	for (unsigned i=0;i<n;++i) src[i]=pixel(i);
	memset(dst,0xcc,n*sizeof(uint32_t));
	for (unsigned i=0;i<code.count;++i) {
		const auto& p=code.data[i];
		const unsigned x0=p[2]&0xffff,y0=p[2]>>16,x1=p[3]&0xffff,y1=p[3]>>16;
		for (unsigned y=y0;y<y1;++y) {
			auto* row=dst+y*w;
			if (i==0) memcpy(row+x0,src+(y-y0)*w,(x1-x0)*sizeof(uint32_t));
			else for (unsigned x=x0;x<x1;++x) row[x]=p[6];
		}
	}
	bool ok=src[-1]==guard && src[n]==guard && dst[-1]==guard && dst[n]==guard;
	for (unsigned y=0;y<h && ok;++y) for (unsigned x=0;x<w;++x) {
		const unsigned at=y*w+x;
		if (src[at]!=pixel(at) || dst[at]!=(y==0 ? top:x==0 ? left:pixel(at-w-1))) {
			ok=false;
			break;
		}
	}
	free(storage);
	return ok;
}
#endif
