// SPDX-License-Identifier: MIT
// Compare every byte, including unused holes and both ends of each row.
// Compute the expected image in input order without consulting stage().
#include "DesktopFrames.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <vector>
using namespace n150_copy;
#include "uploads.inc"

// Check the complete staged image, then scramble the now-disposable CPU
// poison. A regional return must refresh exactly the requested pixels from
// DMA. The expected image is never a substitute for the captured bytes.
static void captureCases()
{
	constexpr size_t pixels=kFrameBytes/4,words=kFrameBytes/8;
	std::vector<uint64_t> src(words),dst(words),pt(kFrameTables*512);
	std::vector<uint32_t> input(pixels),after(pixels),output(pixels);
	std::vector<uint8_t> shadow(DesktopFrames::storage);
	DesktopFrames images{{{pt.data(),{}},{src.data(),{}},{dst.data(),{}}},shadow.data()};
	unsigned tested=0,bad=0;
	size_t total=0,saved=0;
	for (unsigned w:{1920u,1200u}) for (unsigned which=0;which<8;++which) {
		const unsigned h=pixels/w;
		for (unsigned i=0;i<pixels;++i) input[i]=i*0x846ca68bu+which;
		FrameList list{1,w,h,1,{},which!=5};
		switch (which) {
			case 0:
				list.rect[0]={w-1,h-1,1,1,0,0,0xff556677,BltOperation::Fill};
				break;
			case 1:
			case 5: // Legacy EXEC still returns a whole image.
				list.rect[0]={13,92,155,278,9,83,0,BltOperation::Copy};
				break;
			case 2:
			case 3: // Exactly one third of the image vs. one row more.
				list.rect[0]={0,8,w,h/3+which-2,0,1,0,BltOperation::Copy};
				break;
			case 4: // 16 disjoint strided destinations in scrambled order.
				list.count=16;
				for (unsigned i=0;i<list.count;++i) {
					const auto n=(11*i+5)%16;
					const auto x=n%4*(w/4)+3,y=n/4*(h/4)+2;
					list.rect[i]=(i&1) ? FrameRect{x,y,w/8,h/8,5,7,0,BltOperation::Copy}
						:FrameRect{x,y,w/8,h/8,0,0,~i,BltOperation::Fill};
				}
				break;
			case 6:
				list.rect[0]={0,0,w,h,0,0,0x331122,BltOperation::Fill};
				break;
			default:
				list.count=3;
				list.rect[0]={0,h-2,w,2,0,0,0x384712u,BltOperation::Fill};
				list.rect[1]={0,0,11,7,w-11,h-7,0,BltOperation::Copy};
				list.rect[2]={w-5,0,5,h-2,0,0,0x103044u,BltOperation::Fill};
		}
		FramePackets valid{};
		assert(packFrame(list,valid));
		size_t bytes=0;
		constexpr uint32_t guard=0xdededeu;
		after=input;
		std::fill(output.begin(),output.end(),guard);
		for (unsigned i=0;i<list.count;++i) {
			const auto& r=list.rect[i];
			bytes+=4*r.w*r.h;
			for (unsigned y=0;y<r.h;++y) for (unsigned x=0;x<r.w;++x) {
				const auto dst=(r.y+y)*w+r.x+x;
				after[dst]=output[dst]=r.op==BltOperation::Fill ? r.color
					:input[(r.fromY+y)*w+r.fromX+x];
			}
		}
		const bool sparse=list.regionOutput && bytes<=kFrameBytes/3;
		if (list.regionOutput) assert(!images.stage(list,input.data()));
		auto* result=images.reference();
		memcpy(images.spare(),input.data(),kFrameBytes);
		assert(images.stage(list,images.spare()) && images.match(true) && result==images.spare());
		memcpy(dst.data(),after.data(),kFrameBytes);
		assert(images.match(false));
		// Check the full pre-copy proof even for a one-pixel result.
		for (auto* p:{pt.data(),src.data(),dst.data()}) {
			p[0]^=1;
			assert(!images.match(false));
			p[0]^=1;
			++bad;
		}
		for (size_t i=0;i<pixels;++i) memcpy(result+4*i,&guard,4);
		assert(!images.capture(nullptr));
		if (sparse) {
			assert(!images.capture(images.reference()));
			const auto& r=list.rect[list.count-1];
			const auto end=4*((r.y+r.h-1)*w+r.x+r.w)-1;
			// A byte changed *after* full match must fail the copy.
			auto* data=reinterpret_cast<uint8_t*>(dst.data());
			data[end]^=1;
			assert(!images.capture(result) && !images.match(false));
			data[end]^=1;
			++bad;
		}
		const auto got=images.capture(result);
		assert(got==(sparse ? bytes:kFrameBytes) && images.match(false));
		assert(!memcmp(result,sparse ? output.data():after.data(),kFrameBytes));
		assert(!memcmp(input.data(),images.reference(),kFrameBytes));
		// Reloading the spare on the next request must leave the entire
		// retained reference and verification tables available.
		memset(result,0x87,kFrameBytes);
		assert(images.match(false));
		total+=got;
		saved+=kFrameBytes-got;
		++tested;
	}
	printf("PASS STOP capture surfaces=%u corruptions=%u returned_B=%zu avoided_B=%zu GPU=NOT_RUN\n",
		tested,bad,total,saved);
}

int main()
{
	uploads::check();
	captureCases();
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
