// SPDX-License-Identifier: MIT
// Compare every byte, including unused holes and both ends of each row.
// Compute the expected image in input order without consulting stage().
#include "DesktopFrames.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace n150_copy;
int main()
{
	constexpr size_t pixels=kFrameBytes/4,words=kFrameBytes/8;
	std::vector<uint64_t> src(words),dst(words),pt(kFrameTables*512);
	std::vector<uint32_t> input(pixels),after(pixels),before(pixels);
	std::vector<uint8_t> shadow(DesktopFrames::storage);
	DesktopFrames images{{{pt.data(),{}},{src.data(),{}},{dst.data(),{}}},shadow.data()};
	unsigned tested=0;
	uint64_t skipped=0;
	for (unsigned w:{1920u,1200u}) for (unsigned which=0;which<16;++which) {
		const unsigned h=pixels/w;
		for (unsigned i=0;i<pixels;++i) input[i]=i*0x846ca68bu+which;
		FrameList list{1,w,h,1,{}};
		if (which==0) list.rect[0]={0,0,w,h,0,0,0x19531u,BltOperation::Fill};
		else if (which<=2) {
			const auto o=which-1;
			list.rect[0]={o,o,w-1,h-1,1-o,1-o,0,BltOperation::Copy};
		} else {
			list.count=16;
			for (unsigned i=0;i<16;++i) {
				const unsigned p=(i*11+which)%16;
				const unsigned x=(p%4)*w/4,y=(p/4)*h/4;
				const unsigned rw=w/4-((i+which)%7),rh=h/4-((2*i+which)%9);
				list.rect[i]=(i&1) ? FrameRect{x,y,rw,rh,0,0,~i,BltOperation::Fill}
					: FrameRect{x,y,rw,rh,w-x-rw,h-y-rh,0,BltOperation::Copy};
			}
		}
		FramePackets valid{};
		assert(packFrame(list,valid));
		before=after=input;
		for (unsigned i=0;i<list.count;++i) {
			const auto& r=list.rect[i];
			skipped+=8ull*r.w*r.h;
			for (unsigned y=0;y<r.h;++y) for (unsigned x=0;x<r.w;++x) {
				const unsigned pos=(r.y+y)*w+r.x+x;
				after[pos]=r.op==BltOperation::Fill ? r.color:input[(r.fromY+y)*w+r.fromX+x];
				before[pos]=~after[pos];
			}
		}
		memcpy(images.spare(),input.data(),kFrameBytes);
		assert(images.stage(list,images.spare()) && images.match(true) && !images.match(false));
		assert(!memcmp(src.data(),input.data(),kFrameBytes));
		assert(!memcmp(dst.data(),before.data(),kFrameBytes));
		memcpy(dst.data(),after.data(),kFrameBytes);
		assert(!images.match(true) && images.match(false));
		for (size_t j:{size_t(0),words/2,words-1}) {
			dst[j]^=1;
			assert(!images.match(false));
			dst[j]^=1;
		}
		++tested;
	}
	printf("PASS verification surfaces=%u corruptions=%u redundant_copy_B=%llu GPU=NOT_RUN\n",
		tested,3*tested,(unsigned long long)skipped);
}
