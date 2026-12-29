// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_N150_AVC_IDR_PROBE_H
#define RENKU_RUN002_N150_AVC_IDR_PROBE_H
#include "RenderMediaVld.h"
#include <string.h>

namespace n150_media {

// Single authored color pattern encoded with libx264. No file parsing,
// arbitrary input, command words or addresses other than synchronous copyin.
// See test-avc-idr.sh for the independent FFmpeg software reference.
struct AvcIdrProbe {
	static constexpr unsigned width=144,height=48,yBytes=width*height,size=yBytes*3/2;
	static constexpr uint8_t nal[]={
		0x65,0x88,0x84,0x00,0xeb,0xfe,0xe6,0xc0,0xf9,0x96,0x55,0x0d,0x57,0x7f,0xfd,0x69,
		0x3d,0x2b,0xf8,0xcd,0x22,0xe5,0x25,0xe2,0x8f,0x4f,0xae,0xd8,0x70,0x97,0x68,0x19,
		0xfa,0x9c,0xd5,0xbf,0x35,0xc2,0xb7,0xc0,0x45,0x6b,0x21,0xe0,0x9f,0x8c,0x37,0xc8,
		0xe5,0x89,0xf7,0xee,0x3b,0x2b,0x97,0xd4,0x9e,0x5c,0xb7,0xe5,0x7e,0xf3,0xde,0x4a,
		0xf7,0x28,0xa3,0x81
	};
	uint32_t target=22;
	uint8_t picture[672]{},iq[240]{},slice[3128]{},pixels[size]{};
	renku_vld_part parts[4]{};
	unsigned errorsY=0,errorsUv=0;
	AvcIdrProbe(const AvcIdrProbe&)=delete;
	AvcIdrProbe& operator=(const AvcIdrProbe&)=delete;
	AvcIdrProbe()
	{
		auto emptyRefs=[](uint8_t* p,unsigned n) {
			for (unsigned i=0;i<n;++i,p+=36) {
				memset(p,0xff,4);
				p[8]=1;
			}
		};
		// Defined fields of VA 1.22 only. Never copy padding from a capture.
		picture[0]=uint8_t(target);
		picture[8]=8;
		picture[14]=picture[18]=1;
		emptyRefs(picture+36,16);
		picture[612]=8;
		picture[614]=2;
		picture[618]=4;
		picture[620]=81;
		picture[621]=128;
		picture[628]=240;
		picture[630]=picture[631]=254;
		picture[632]=27;
		picture[633]=5;
		memset(iq,16,224);
		slice[0]=sizeof(nal);
		slice[12]=38;
		slice[16]=2;
		slice[21]=253;
		slice[22]=1;
		emptyRefs(slice+28,64);
		parts[0]={uintptr_t(picture),0,sizeof(picture)};
		parts[1]={uintptr_t(iq),1,sizeof(iq)};
		parts[2]={uintptr_t(slice),4,sizeof(slice)};
		parts[3]={uintptr_t(nal),5,sizeof(nal)};
	}
	bool compare()
	{
		errorsY=errorsUv=0;
		for (unsigned y=0;y<height;++y) for (unsigned x=0;x<width;++x) {
			const bool blue=y>=32 && x>=32 && x<128;
			errorsY+=pixels[y*width+x]!=(blue ? 41:81);
			if (!(y&1)) {
				const bool green=y<32 && x>=64;
				const unsigned expected=(x&1) ? (blue ? 110:green ? 81:240)
					: (blue ? 240:green ? 91:90);
				errorsUv+=pixels[yBytes+(y/2)*width+x]!=expected;
			}
		}
		return !errorsY && !errorsUv;
	}

	// No retry after ambiguous submit or wait. In all failure cases the
	// caller must still close the fd, which retains the kernel context.
	enum Result { Passed,Unavailable,Bind,Submit,Wait,Read,Release,Pixels };
	template<class Control>
	Result run(Control control)
	{
		uint64_t owner=0,context=0;
		renku_vld_control q{};
		const auto issue=[&](unsigned op) {
			q.in.abi=RENKU_VLD_ABI;
			q.in.size=sizeof(q);
			q.in.op=op;
			q.in.owner=owner;
			q.in.context=context;
			const auto in=q.in;
			if (!control(q) || memcmp(&q.in,&in,sizeof(in))) return false;
			const auto& out=q.out;
			return out.owner && (op==RENKU_VLD_LIMITS || out.owner==owner)
				&& (op==RENKU_VLD_BIND ? out.context!=0:out.context==context)
				&& out.sequence==in.sequence && out.target==in.target
				&& out.bytes==(op==RENKU_VLD_READ ? size:0)
				&& (op==RENKU_VLD_LIMITS || (!out.profiles && !out.max_width && !out.max_height))
				&& (op==RENKU_VLD_WAIT ? out.result==RENKU_VLD_VISIBLE:out.result==RENKU_VLD_OK);
		};
		if (!issue(RENKU_VLD_LIMITS) || (q.out.profiles&~unsigned(RENKU_AVC_HIGH_IP))!=RENKU_AVC_HIGH_IDR
			|| q.out.max_width<width || q.out.max_height<height) return Unavailable;
		owner=q.out.owner;
		q={};
		q.in.profile=RENKU_AVC_HIGH_IDR;
		q.in.width=width;
		q.in.height=height;
		q.in.count=1;
		q.in.address=uintptr_t(&target);
		q.in.bytes=sizeof(target);
		if (!issue(RENKU_VLD_BIND)) return Bind;
		context=q.out.context;
		q={};
		q.in.profile=RENKU_AVC_HIGH_IDR;
		q.in.count=4;
		q.in.sequence=1;
		q.in.target=target;
		q.in.address=uintptr_t(parts);
		for (const auto& part:parts) q.in.bytes+=part.bytes;
		if (!issue(RENKU_VLD_SUBMIT)) return Submit;
		q={};
		q.in.sequence=1;
		q.in.target=target;
		q.in.timeout_ns=250000000;
		if (!issue(RENKU_VLD_WAIT)) return Wait;
		memset(pixels,0xc3,sizeof(pixels));
		q={};
		q.in.sequence=1;
		q.in.target=target;
		q.in.address=uintptr_t(pixels);
		q.in.bytes=sizeof(pixels);
		if (!issue(RENKU_VLD_READ)) return Read;
		q={};
		if (!issue(RENKU_VLD_UNBIND)) return Release;
		return compare() ? Passed:Pixels;
	}
};
}
#endif
