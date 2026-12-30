// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_HEVC_PROBE_H
#define RENKU_RUN002_NATIVE_HEVC_PROBE_H
#include "NativeHevcDesktop.h"

namespace n150_media {

// Kernel-owned 128x80 IDR -> P -> P, two separate bitstreams. Each has
// a 32-pixel red stripe moving over blue. CPU reference and VPS/SPS/PPS
// in tests/run002-vcs-owner/hevc-sequence.py. No caller-supplied payload,
// address, reference, command, status or expected pixel. The parent must
// independently approve HCP before start and retain this object off-stack
// until close and the return to the display owner have both succeeded.
class NativeHevcProbe {
	static constexpr unsigned width=128,height=80;
	static constexpr uint8_t sample8_0[]={
		0x28,0x01,0xac,0x1a,0xe0,0xa5,0x1c,0x73,0xff,0x49,0x48,0xff,0xff,0xfb,0x6e,0x8f,
		0xa1,0xfe,0xd2,0xce,0xab,0x31,0x3f,0x9d,0x1d,0x74,0xbf,0xe6,0xa4,0xbf,0xff,0xf9,
		0xcd,0xb3,0x8f,0xf0,0x20,0x10,0xff,0x3a,0x5c,0x86,0x33,0x6d,0x1e,0xea,0x5b,0xfa,
		0xc0,0x88,0x8a,0x61,0x15,0xe9,0xcc,0x4a,0x5e,0xc5,0x04,0x4a,0x7e,0x15,0x69,0x0c,
		0x96,0x9c,0x2f,0x17,0xeb,0xcf,0xda,0x6c,0x49,0x57,0x5b,0xb3,0xf4,0x84,0xb6,0x17,
		0xab,0x52,0xd0,0x2f,0xd3,0x1a,0xab,0x4c,0x90,0x43,0x39,0x26,0xb5,0x45,0x66,0x7d,
		0x8b,0x48,0xbf,0xe7,0x24,0xad,0x05,0x40,0xf3,0xe6,0x3b,0x83,0xc0,0x29,0xa0
	};
	static constexpr uint8_t sample8_1[]={
		0x02,0x01,0xd0,0x09,0x79,0x83,0x1c,0x84,0xdf,0xce,0x12,0xa4,0x9c,0xfc,0x3f,0xf5,
		0xf3,0x7f,0xcb,0x7f,0x73,0xd8,0x84,0x9f,0xee,0x4a,0xeb,0x20,0x93,0x51,0x73,0x49,
		0x33,0xe6,0x27,0xab,0x60
	};
	static constexpr uint8_t sample8_2[]={
		0x02,0x01,0xd0,0x11,0xfe,0x60,0xc5,0xd2,0x37,0xaa,0x4b,0xf3,0xa9,0x35,0xb6,0x3c
	};
	static constexpr uint8_t sample10_0[]={
		0x28,0x01,0xac,0x15,0xe0,0x98,0x94,0x69,0xfe,0x4d,0x3f,0xff,0xff,0x94,0x93,0xf7,
		0xff,0xd1,0xa7,0x0e,0xca,0xbf,0x9d,0x95,0xf7,0xdf,0xe0,0x24,0x87,0xff,0xf3,0x91,
		0x2a,0x8f,0xda,0xf5,0x51,0x73,0xcc,0x26,0xfc,0x81,0x5f,0x3f,0xc8,0xa6,0x00,0x1f,
		0xe0
	};
	static constexpr uint8_t sample10_1[]={
		0x02,0x01,0xd0,0x09,0x79,0x82,0x5c,0x61,0x6b,0x9c,0x23,0x55,0x6c,0x4b,0xff,0x19,
		0xaf,0xdf,0xff,0x9d,0xdf,0xdf,0x8f,0xaf,0xfc,0xda,0x3d,0x3c,0xb1,0xc8,0x90,0xf0,
		0xd6
	};
	static constexpr uint8_t sample10_2[]={
		0x02,0x01,0xd0,0x11,0xfe,0x60,0x95,0xb7,0x17,0x38,0xa9,0x65,0x61,0xbc,0xac
	};

	uint8_t picture[604]{},slice[264]{},arena[128]{},pixels[width*height*3]{};
	HevcHcp parser;
	NativeHevcDesktop desktop;
	VcsContinuation* chain=nullptr;
	uint64_t first=0;
	uint32_t verified=0,y=0,uv=0;
	bool failed=false,closed=false;
	bool ten() const { return parser.binding().profile==RENKU_HEVC_MAIN10; }
	bool prepare(unsigned i)
	{
		const auto& b=parser.binding();
		const bool high=ten();
		const uint8_t* const nals[]={sample8_0,sample8_1,sample8_2,sample10_0,sample10_1,sample10_2};
		constexpr unsigned sizes[]={sizeof(sample8_0),sizeof(sample8_1),sizeof(sample8_2),
			sizeof(sample10_0),sizeof(sample10_1),sizeof(sample10_2)};
		const unsigned index=(high ? 3:0)+i;
		const auto bytes=sizes[index];
		// VA 1.22 VAPictureParameterBufferHEVC and VASliceParameterBufferHEVC.
		memset(picture,0,sizeof(picture));
		memset(slice,0,sizeof(slice));
		picture[0]=b.targets[i];
		picture[4]=i;
		for (unsigned j=0;j<15;++j) {
			auto* ref=picture+28*(j+1);
			if (j<i) {
				ref[0]=b.targets[j];
				ref[4]=j;
				ref[8]=16;
			} else {
				memset(ref,255,4);
				ref[8]=1;
			}
		}
		picture[448]=width;
		picture[450]=height;
		picture[452]=0x81;
		picture[453]=1;
		picture[454]=3;
		picture[456]=2;
		picture[457]=picture[458]=high ? 2:0;
		picture[459]=picture[460]=255;
		picture[462]=picture[464]=3;
		picture[465]=253;
		picture[556]=picture[560]=4;
		picture[557]=i ? 0:56;
		picture[568]=i ? i==1 ? 6:8:0;
		slice[0]=bytes;
		slice[12]=i ? 7:5;
		memset(slice+20,255,30);
		if (i) slice[20]=i-1;
		slice[52]=i ? 5:9;
		slice[53]=i ? i==1 ? 52:20:48;
		slice[56]=i ? 0:255;
		slice[59]=high ? (i ? 238:235):(i ? 232:230);
		slice[246]=i ? 2:0;
		const renku_vld_part parts[]={{uintptr_t(picture),0,sizeof(picture)},
			{uintptr_t(slice),4,sizeof(slice)},{uintptr_t(nals[index]),5,bytes}};
		const renku_vld_control q{{RENKU_VLD_ABI,sizeof(q),RENKU_VLD_SUBMIT,0,
			b.owner,b.context,i+1,0,b.profile,0,0,b.targets[i],uintptr_t(parts),3,
			uint32_t(sizeof(picture)+sizeof(slice)+bytes)},{}};
		return parser.stage(q,b.generation,[](void* dst,uint64_t src,size_t size){
			memcpy(dst,reinterpret_cast<const void*>(src),size);
			return true;
		})==HevcHcp::Result::Staged;
	}
	bool compare(const VideoTag& t,unsigned i)
	{
		const unsigned step=ten() ? 2:1, row=width*step, size=row*height*3/2;
		const LinearSurface out{size,0,row*height,width,height,row,row,ten()};
		memset(pixels,0xff,size);
		if (!desktop.read(t,out,pixels,size)) return false;
		for (unsigned at=0;at<width*height*3/2;++at) {
			const auto x=at%width;
			const bool red=x/32==i,chroma=at>=width*height;
			const unsigned sample=chroma ? (x%2 ? (red ? 240:110):(red ? 90:240)):(red ? 81:41);
			const auto* p=pixels+at*step;
			// Compare every byte, including the low byte of P010 words.
			if (p[step-1]!=sample || (step==2 && p[0])) ++(chroma ? uv:y);
		}
		return !y && !uv;
	}
public:
	NativeHevcProbe(uint64_t epoch,uint32_t client,uint32_t profile,
			const NativeHevcDesktop::Policy& policy)
		: parser({uint64_t(client)<<32,(uint64_t(client)<<32)|1,epoch,0,
			profile,width,height,3,{22,21,20}},arena,sizeof(arena)), desktop(parser,policy) {}
	status_t start(NativeVcsBacking& b,const VcsParkLease& lease)
	{
		auto* c=lease.continuation;
		if (chain || closed || !c || !c->ready(lease.epoch) || c->last()>2043)
			return B_NOT_ALLOWED;
		first=c->last()+1;
		const auto rc=desktop.start(b,lease);
		if (rc==B_OK) chain=c;
		return rc;
	}
	// A failed, late or partially observed submission must never be retried.
	status_t step()
	{
		if (!chain || closed || failed || verified>=3) return B_NOT_ALLOWED;
		failed=true;
		const auto serial=first+verified;
		const auto& b=parser.binding();
		const VideoTag t{b.owner,b.context,verified+1,b.targets[verified]};
		if (!chain->expects(serial) || !prepare(verified)) return B_BAD_DATA;
		auto rc=desktop.submit(serial);
		if (rc!=B_OK) return rc;
		VideoCompletion result{};
		rc=desktop.wait(t,250000000,result);
		if (rc!=B_OK) return rc;
		if (!result.tag.equals(t) || result.result!=RENKU_VLD_VISIBLE || !compare(t,verified))
			return B_BAD_DATA;
		++verified;
		failed=false;
		return B_OK;
	}
	status_t close(VcsParkReturn& proof)
	{
		proof={};
		// Even if WAIT succeeded, a mismatching pixel or a short probe
		// cannot donate the most recent STOP to another codec.
		if (!closed && chain && (failed || verified!=3))
			chain->state=VcsContinuation::Failed;
		const auto rc=desktop.close();
		if (rc==B_OK) {
			closed=true;
			desktop.receipt(proof);
		}
		return rc;
	}
	// The display owner must have accepted the matching STOP first.
	bool acknowledge(const VcsParkReturn& proof)
	{
		return closed && !failed && verified==3 && !y && !uv && chain
			&& proof.valid(parser.binding().generation) && proof.id==first+2
			&& proof.serial==proof.id && chain->returned(proof);
	}
	uint32_t frames() const { return verified; }
	uint32_t yErrors() const { return y; }
	uint32_t uvErrors() const { return uv; }
};
}
#endif
