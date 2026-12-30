// SPDX-License-Identifier: MIT
/*
* Copyright (c) 2019-2024, Intel Corporation
*
* Permission is hereby granted, free of charge, to any person obtaining a
* copy of this software and associated documentation files (the "Software"),
* to deal in the Software without restriction, including without limitation
* the rights to use, copy, modify, merge, publish, distribute, sublicense,
* and/or sell copies of the Software, and to permit persons to whom the
* Software is furnished to do so, subject to the following conditions:
*
* The above copyright notice and this permission notice shall be included
* in all copies or substantial portions of the Software.
*
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
* OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
* THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR
* OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
* ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
* OTHER DEALINGS IN THE SOFTWARE.
*/
#pragma once
#include "Gen12TileResources.h"

namespace n150_tiles {
// Intel media-driver 24.4.4, commit d3c30f6d, Av1DecodePktG12::InitDummyWL
// and Av1DecodePicPkt_G12_Base::UpdateIndObjAddrForDummyWL. Fixed 16x16
// NV12 initialization, one workload per complete frame. No VA command
// or address comes from the source stream. The pre-sealed backing owns
// five additional guarded spans and the frame's shared row buffers.
struct Gen12Av1Wa {
	using R=Gen12TileResources;
	using L=n150_media::AvcLayout;
	static constexpr uint32_t section1[]={
		0x718a0001,0x00000001,0x00000000,0x68000100,0x71800004,0x00000040,
		0x00000000,0x00000000,0x00000000,0x00000000,0x68000100,0x71810003,
		0x0000007f,0x20000020,0x00000000,0x00000000
	};
	static constexpr uint32_t section2[]={
		0x71b00031,0x000f000f,0x00391601,0x70080053,0x00950000,0x00000000,
		0x00000000,0x00000004,0x00000000,0x00000000,0x00000000,0x00000000,
		0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,
		0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,
		0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,
		0x76543210,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,
		0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,
		0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,
		0x00000000,0x00000000,0x00000000,0x7192000d,0x00000000,0x00000000,
		0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,
		0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,
		0x71b20002,0x00000000,0xfff00000,0x00000000,0x71b3000d,0x022f4cae,
		0x00000001,0x7f7f007f,0x00000000,0xd0000c02,0x00000000,0x000000b0,
		0x00000000,0x0008000f,0x00000110,0x00000000,0x00000000,0x00000000,
		0x00000000,0x71950004,0x00000000,0x00000000,0x00000000,0xbe000000,
		0x00000001,0x71a00001,0x00000050,0x0000003d,0x718a0001,0x00000000,
		0x00000004,0x77800000,0x00100030
	};
	static constexpr uint32_t bsBuffer[]={
		0x3004260a,0x1d95985a,0x8311a32e,0x4957f9a8,0x16000832,0x00000100,
		0x00900000,0x88040000,0x797797f7,0x346907ae,0x00106332,0x00010000,
		0x01c02a07,0x9a165a76,0x13041816,0x92fd0c00,0x02fc1aad,0xf94923f3,
		0x88ce7a1b,0xc440d4fb,0xcf5940bb,0xe3a4fcff,0x6c13cd19,0x8e7b22b1,
		0x83f20193,0x41c12b17,0x7a266ac8,0x9b0b871e,0x956345f8,0x538c1c25,
		0x2302b41f,0x1e0587a8,0x182a0ec1,0x3672822a,0x5003db7b
	};
	static_assert(sizeof(section1)==16*4 && sizeof(section2)==99*4 && sizeof(bsBuffer)==140);
	static constexpr unsigned words=8+16+188+6+99;
	static bool valid(const R& plan)
	{
		if (plan.words!=188 || plan.count<13 || plan.count>R::maxSpans || plan.entropy<10
			|| plan.entropy>=plan.count-2 || plan.pipe[0]!=0x718200ba) return false;
		const auto* wa=plan.spans+plan.entropy-5;
		for (unsigned i=0;i<5;++i) {
			const auto& s=wa[i];
			const unsigned bytes=i==3 ? R::page:(i==1 || i==2) ? 2*R::page:R::round(sizeof(Av1Table));
			if (s.id!=(i<2 ? L::DummyMv:L::Output) || s.write!=(i>=2)
				|| !s.va || ((s.va|s.offset)&4095) || s.bytes!=bytes) return false;
		}
		return true;
	}
	static bool matches(const R& plan,const R::Pool& pool,const Av1Table& table)
	{
		if (!valid(plan)) return false;
		const auto* wa=plan.spans+plan.entropy-5;
		const auto& input=pool.object[L::DummyMv];
		static constexpr uint8_t zero[R::page]{};
		for (unsigned i=0;i<2;++i) {
			const auto& s=wa[i];
			if (!input.cpu || input.writable || s.bytes>input.bytes || s.offset>input.bytes-s.bytes)
				return false;
			const auto* data=input.cpu+s.offset;
			const unsigned size=i ? sizeof(bsBuffer):sizeof(table);
			const void* source=i ? static_cast<const void*>(bsBuffer):static_cast<const void*>(&table);
			if (memcmp(data,source,size)) return false;
			for (unsigned pos=size;pos<s.bytes;) {
				const unsigned n=s.bytes-pos<R::page ? s.bytes-pos:R::page;
				if (memcmp(data+pos,zero,n)) return false;
				pos+=n;
			}
		}
		return true;
	}
	template<class Put>
	static void emit(const R& plan,const Put& put)
	{
		const auto* wa=plan.spans+plan.entropy-5;
		for (unsigned n=0;n<2;++n) { put(0x0e800000); put(0x03000100); }
		put(0x13000082); put(0); put(0); put(0);
		for (const auto w:section1) put(w);
		// Uncompressed Tile Y, no reference, no segmentation or collocated
		// MV input. Reuse only the row, report and streamout scratch.
		// Keep the fixed layout linear. A switch on the position can
		// become a computed jump with a loop-invariant table base.
		put(plan.pipe[0]);
		for (unsigned n=1;n<18;++n) put(0);
		put(wa[2].va); put(0); put(6);  // 18..20
		for (unsigned n=21;n<27;++n) put(0);
		put(wa[0].va); put(0); put(6);  // 27..29
		put(wa[4].va); put(0); put(6);  // 30..32
		for (unsigned n=33;n<56;++n) put(0);
		put(wa[3].va); put(0); put(6);  // 56..58
		for (unsigned n=59;n<62;++n) put(0);
		for (unsigned n=62;n<188;++n) put(plan.pipe[n]);
		put(0x71830004); put(wa[1].va); put(0);
		put(6); put(wa[1].va+R::page); put(0);
		for (const auto w:section2) put(w);
	}
};
}
