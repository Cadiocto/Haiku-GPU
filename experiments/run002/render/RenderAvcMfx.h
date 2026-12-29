// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_AVC_MFX_H
#define RENKU_RUN002_RENDER_AVC_MFX_H
#include "RenderAvcIdr.h"

namespace n150_media {

// Gen12 AVC long-format state, with offsets relative to the beginning of
// the private EBSP allocation. This is not a standalone command buffer.
// The VCS owner must provide its own protected context, address commands,
// scratch, destination, status and completion. No GPU addresses are accepted.
// Field layout references and source pins are recorded in evidence/TL17-AR.
struct AvcMfx {
	static constexpr unsigned maxWidth=3840,maxHeight=2160;
	uint32_t image[21];
	uint32_t qm[4][18];
	struct Pair { uint32_t slice[11],bsd[7]; } pairs[AvcIdrQueue::maxSlices];

	// Only the checked queue can produce these fields. Hardware fields for
	// SliceStartMbNum and FrameSize are 15 and 16 bits respectively.
	bool encode(const AvcIdrQueue& q)
	{
		memset(this,0,sizeof(*this));
		const auto* f=q.front();
		if (!f || f->width>maxWidth || f->height>maxHeight) return false;
		const unsigned w=f->width/16,h=f->height/16;
		static_assert((maxWidth/16)*(maxHeight/16)<=32768);
		image[0]=0x71000013; // MFX_AVC_IMG_STATE
		image[1]=w*h;
		image[2]=(w-1)|((h-1)<<16);
		image[3]=(unsigned(f->weightedBipred)<<10)|(unsigned(f->weightedPred)<<12)
			|((unsigned(f->chromaQp[0])&31)<<16)|((unsigned(f->chromaQp[1])&31)<<24);
		image[4]=4u|(unsigned(f->transform8x8)<<3)|(unsigned(f->direct8x8)<<4)
			|(unsigned(f->constrained)<<5)|(unsigned(f->cabac)<<7)|(1u<<10);
		image[5]=1u<<27;
		// One active DPB entry for the negotiated P path. The slice
		// counts are always num_ref_idx_l{0,1}_active_minus1 + 1.
		const bool inter=f->reference!=0;
		image[13]=uint8_t(f->initQpMinus26)|(1u<<8)|(1u<<16)|(unsigned(inter)<<24);
		// POC type 2 has zero parsed POC bits, but the driver still
		// carries the VA log2 field in DW14.
		image[14]=(unsigned(f->pocSizeField)<<24)|(f->pocBits ? 0u : 2u<<2)
			|(unsigned(f->deblockPresent)<<15)|(unsigned(f->frameBits-4)<<16);

		for (unsigned i=0,offset=0;i<4;++i) {
			unsigned n=i<2 ? 48 : 64;
			qm[i][0]=0x70070010; // MFX_QM_STATE
			qm[i][1]=i;
			memcpy(qm[i]+2,f->matrices+offset,n);
			offset+=n;
		}
		for (unsigned i=0;i<f->count;++i) {
			const auto& s=f->slices[i];
			const unsigned first=s.firstMb,next=first+s.mbCount;
			const bool last=i+1==f->count;
			auto* slice=pairs[i].slice;
			slice[0]=0x71030009; // MFX_AVC_SLICE_STATE
			slice[1]=inter ? 0:2; // P or I
			slice[2]=s.lumaDenom|(unsigned(s.chromaDenom)<<8)|(unsigned(inter)<<16);
			slice[3]=(unsigned(s.alpha)&15)|((unsigned(s.beta)&15)<<8)
				|(unsigned(s.qp)<<16)|(unsigned(s.cabacInit)<<24)|(unsigned(s.deblock)<<27)
				|(unsigned(inter && f->weightedPred)<<30);
			slice[4]=first|((first%w)<<16)|((first/w)<<24);
			slice[5]=(next%w)|((next/w)<<16);
			slice[6]=unsigned(last)<<19;
			slice[9]=0x2d000000; // intra rounding enabled, intra=5, inter=2

			// VA counts the NAL byte in the RBSP bit offset. CABAC
			// alignment has already been checked by the parser. Keep
			// the original NAL byte and all emulation prevention bytes.
			const unsigned bits=f->cabac ? (s.headerBits+7u)&~7u : s.headerBits;
			auto* bsd=pairs[i].bsd;
			bsd[0]=0x71280005; // MFD_AVC_BSD_OBJECT
			bsd[1]=s.bytes;
			bsd[2]=s.offset;
			bsd[3]=1u<<29;
			bsd[4]=(bits&7u)|(unsigned(last)<<3)|(1u<<7)|((bits>>3)<<16);
			bsd[5]=0x80000003;
		}
		return true;
	}
};
static_assert(sizeof(AvcMfx)==(21+4*18+18*AvcIdrQueue::maxSlices)*4);
}
#endif
