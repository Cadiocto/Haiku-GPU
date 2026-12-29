// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_AVC_IDR_H
#define RENKU_RUN002_RENDER_AVC_IDR_H
#include "RenderMediaVld.h"
#include <stddef.h>
#include <string.h>

namespace n150_media {

// Single pending progressive 8-bit 4:2:0 AVC High IDR or a separately
// negotiated low-delay frame with one short-term L0 reference. Allocate on the
// kernel heap, separately from its private NAL arena. All calls serialized.
// This validates the *input* to a future protected video owner. It does
// not warrant a decoded picture or publish an engine or surface capability.
class AvcIdrQueue {
public:
	static constexpr unsigned maxSlices=32;
	struct Binding {
		uint64_t owner,context,previous;
		uint32_t width,height,count;
		uint32_t targets[RENKU_VLD_MAX_TARGETS];
		bool lowDelay=false;
	};
	struct Slice {
		uint32_t offset,bytes,firstMb,mbCount;
		uint16_t headerBits;
		uint8_t qp,deblock,cabacInit;
		int8_t alpha,beta;
		uint8_t lumaDenom,chromaDenom;
		uint32_t weight[3]; // low signed 16 bits weight, high signed 16 bits offset
	};
	struct Frame {
		uint64_t owner,context,sequence;
		uint32_t target,width,height,count,bytes,displayPoc;
		// reference==0 denotes an IDR. Never use a VA id as a DMA index.
		uint32_t reference,referencePoc;
		uint16_t frameNum,referenceNum;
		uint16_t idr,pps,poc;
		uint8_t maxRefs,frameBits,pocBits;
		int8_t chromaQp[2],initQpMinus26;
		uint8_t weightedBipred,pocSizeField;
		bool weightedPred,deblockPresent;
		bool cabac,transform8x8,constrained,noPrior,direct8x8;
		uint8_t matrices[224]; // six raster 4x4 and two raster 8x8 lists
		Slice slices[maxSlices];
	};
	enum class Result {
		Staged,Busy,BindingError,Sequence,Layout,Copy,Capacity,
		Picture,Reference,Matrix,SliceFields,Bitstream
	};

	// b is the trusted result of the caller's independent context and
	// target lookup. arena must be exclusively owned until destruction.
	AvcIdrQueue(const Binding& b,uint8_t* arena,size_t capacity)
		: fBinding(b),fArena(arena),fCapacity(capacity)
	{
		if (!arena || !capacity || capacity>RENKU_VLD_MAX_BYTES
			|| uintptr_t(arena)>UINTPTR_MAX-capacity || !b.owner || !b.context
			|| !b.width || !b.height || b.width%16 || b.height%16
			|| (b.lowDelay && b.count<2) || b.width>4096 || b.height>4096 || !b.count || b.count>RENKU_VLD_MAX_TARGETS)
			return;
		for (unsigned i=0;i<b.count;++i) {
			if (!b.targets[i] || b.targets[i]==UINT32_MAX) return;
			for (unsigned j=0;j<i;++j) if (b.targets[i]==b.targets[j]) return;
		}
		fBound=true;
	}
	AvcIdrQueue(const AvcIdrQueue&)=delete;
	AvcIdrQueue& operator=(const AvcIdrQueue&)=delete;

	// System call has already copied control by value and checked the team.
	// copyIn must only accept readable user ranges, never a kernel address.
	// Snapshot descriptors once, then each payload once. No user address is
	// part of Frame. Nothing is readable through front() on a failed stage.
	template<class CopyIn>
	Result stage(const renku_vld_control& control,CopyIn copyIn)
	{
		if (fReady) return Result::Busy;
		const auto& x=control.in;
		const renku_vld_reply empty{};
		if (!fBound || x.owner!=fBinding.owner || x.context!=fBinding.context
			|| !owns(x.target)) return Result::BindingError;
		if (fBinding.previous==UINT64_MAX || x.sequence!=fBinding.previous+1)
			return Result::Sequence;
		if (x.abi!=RENKU_VLD_ABI || x.size!=sizeof(control) || x.reserved
			|| x.op!=RENKU_VLD_SUBMIT || x.profile!=RENKU_AVC_HIGH
			|| x.timeout_ns || x.width || x.height || x.count<4 || (x.count&1)
			|| x.count>2+2*maxSlices || x.bytes>RENKU_VLD_MAX_BYTES
			|| memcmp(&control.out,&empty,sizeof(empty))
			|| !span(x.address,x.count*sizeof(renku_vld_part)))
			return Result::Layout;
		struct Clear {
			AvcIdrQueue& q;
			~Clear()
			{
				memset(q.fParts,0,sizeof(q.fParts));
				memset(q.fScratch,0,sizeof(q.fScratch));
				if (!q.fReady) q.clear();
			}
		} clearScratch{*this};
		if (!copyIn(fParts,x.address,x.count*sizeof(renku_vld_part))) return Result::Copy;
		unsigned sum=0;
		for (unsigned i=0;i<x.count;++i) {
			const auto& p=fParts[i];
			const unsigned type=i<2 ? i : 4+(i&1);
			if (p.type!=type || p.bytes>x.bytes-sum || !span(p.address,p.bytes)
				|| (type==0 && p.bytes!=672) || (type==1 && p.bytes!=240)
				|| (type==4 && p.bytes!=3128)) return Result::Layout;
			sum+=p.bytes;
		}
		if (sum!=x.bytes) return Result::Layout;
		fFrame.owner=x.owner;
		fFrame.context=x.context;
		fFrame.sequence=x.sequence;
		fFrame.target=x.target;
		fFrame.width=fBinding.width;
		fFrame.height=fBinding.height;
		fFrame.count=(x.count-2)/2;
		const unsigned size=sum-672-240-fFrame.count*3128;
		if (size>fCapacity) return Result::Capacity;
		const auto read=[&](unsigned i) {
			return copyIn(fScratch,fParts[i].address,fParts[i].bytes);
		};
		if (!read(0)) return Result::Copy;
		const Result picture=parsePicture();
		if (picture!=Result::Staged) return picture;
		if (!read(1)) return Result::Copy;
		// FFmpeg 6.1 initializes the scaling lists, not the IQ padding.
		// Consume only defined fields, never propagate the reserved bytes.
		for (unsigned i=0;i<sizeof(fFrame.matrices);++i)
			if (!fScratch[i]) return Result::Matrix;
		memcpy(fFrame.matrices,fScratch,sizeof(fFrame.matrices));
		const unsigned limit=fFrame.width/16*(fFrame.height/16);
		for (unsigned i=0;i<fFrame.count;++i) {
			const unsigned index=2+i*2;
			const auto& data=fParts[index+1];
			auto& s=fFrame.slices[i];
			s.offset=fFrame.bytes;
			s.bytes=data.bytes;
			fFrame.bytes+=s.bytes;
			if (!read(index) || !copyIn(fArena+s.offset,data.address,s.bytes))
				return Result::Copy;
			const auto result=parseSlice(i,s);
			if (result!=Result::Staged) return result;
			if (s.firstMb>=limit || (!i && s.firstMb)
				|| (i && fFrame.slices[i-1].firstMb>=s.firstMb)) return Result::SliceFields;
			if (i) fFrame.slices[i-1].mbCount=s.firstMb-fFrame.slices[i-1].firstMb;
			s.mbCount=limit-s.firstMb;
		}
		fBinding.previous=x.sequence;
		fReady=true;
		return Result::Staged;
	}

	const Frame* front() const { return fReady ? &fFrame : nullptr; }
	const uint8_t* nal(unsigned i) const
	{
		return fReady && i<fFrame.count ? fArena+fFrame.slices[i].offset : nullptr;
	}
	// Release the CPU staging copy only. A future backend must make its own
	// protected copy and keep independent target, VM and retirement leases.
	bool discard(uint64_t owner,uint64_t context,uint64_t sequence,uint32_t target)
	{
		if (!fReady || owner!=fFrame.owner || context!=fFrame.context
			|| sequence!=fFrame.sequence || target!=fFrame.target) return false;
		clear();
		return true;
	}

private:
	static bool span(uint64_t addr,size_t n)
	{
		return addr && n && addr<=UINTPTR_MAX-n;
	}
	bool owns(unsigned id) const
	{
		for (unsigned i=0;i<fBinding.count;++i) if (id==fBinding.targets[i]) return true;
		return false;
	}
	void clear()
	{
		if (fFrame.bytes) memset(fArena,0,fFrame.bytes);
		fFrame={};
		fReady=false;
	}
	// VA 1.22 fixed little-endian wire offsets, pinned against va.h in
	// the host test. Do not include a userspace VA SDK in the kernel.
	unsigned u16(unsigned i) const { return fScratch[i]|unsigned(fScratch[i+1])<<8; }
	unsigned u32(unsigned i) const { return u16(i)|(u16(i+2)<<16); }
	int s8(unsigned i) const { return (int(fScratch[i])^128)-128; }
	static bool between(int x,int a,int b) { return x>=a && x<=b; }
	bool emptyRefs(unsigned at,unsigned count) const
	{
		for (unsigned i=0;i<count;++i,at+=36)
			if (u32(at)!=UINT32_MAX || u32(at+8)!=1) return false;
		return true;
	}

	bool oneReference(unsigned at,unsigned count) const
	{
		return u32(at)==fFrame.reference && u32(at+4)==fFrame.referenceNum
			&& u32(at+8)==8 && u32(at+12)==fFrame.referencePoc
			&& u32(at+16)==fFrame.referencePoc && emptyRefs(at+36,count-1);
	}

	Result parsePicture()
	{
		const unsigned seq=u32(620),pic=u32(632),pocType=(seq>>12)&3;
		fFrame.frameBits=4+((seq>>8)&15);
		fFrame.pocSizeField=(seq>>14)&15;
		fFrame.pocBits=pocType==2 ? 0 : 4+fFrame.pocSizeField;
		fFrame.maxRefs=fScratch[618];
		const bool inter=fBinding.lowDelay && u32(36)!=UINT32_MAX;
		fFrame.frameNum=u16(636);
		if (u32(0)!=fFrame.target || u32(4)!=fFrame.frameNum || (u32(8)&~8u) || u32(12)!=u32(16)
			|| (u16(612)+1)*16!=fFrame.width || (u16(614)+1)*16!=fFrame.height
			|| fScratch[616] || fScratch[617] || fFrame.maxRefs>16
			|| (seq&0x3f)!=0x11 || (seq>>18) || (pocType!=0 && pocType!=2)
			|| fFrame.frameBits>16 || fFrame.pocSizeField>12 || u32(624) || (!inter && fFrame.frameNum)
			|| !between(s8(628),-26,25) || !between(s8(629),-26,25)
			|| !between(s8(630),-12,12) || !between(s8(631),-12,12)
			|| (pic>>11) || (pic&0x2a0) || !(pic&0x400) || (pic&12)==12)
			return Result::Picture;
		// Single short-term reference, POC type 2, no field pictures,
		// gaps, bi-prediction, redundant slices or list reordering.
		if (fBinding.lowDelay && (fFrame.maxRefs!=1 || pocType!=2 || (seq&8)
			|| (pic&12) || (!inter && u32(12)) || (u32(12)&0x80000001u)
			|| fFrame.frameNum>=(1u<<fFrame.frameBits))) return Result::Picture;
		if (inter) {
			fFrame.reference=u32(36);
			fFrame.referenceNum=(fFrame.frameNum-1u)&((1u<<fFrame.frameBits)-1u);
			fFrame.referencePoc=u32(48);
			if (!owns(fFrame.reference) || fFrame.reference==fFrame.target
				|| fFrame.referencePoc>=0x7ffffffeu || u32(12)!=fFrame.referencePoc+2
				|| !oneReference(36,16)) return Result::Reference;
		} else if (!emptyRefs(36,16)) return Result::Reference;
		// IDR POC is local to this sequence. FFmpeg may add an epoch to
		// the display POC. Compare only the coded SPS-defined low bits.
		fFrame.displayPoc=u32(12);
		fFrame.poc=fFrame.displayPoc&((1u<<fFrame.pocBits)-1);
		fFrame.direct8x8=seq&64;
		fFrame.cabac=pic&1;
		fFrame.transform8x8=pic&16;
		fFrame.constrained=pic&64;
		fFrame.chromaQp[0]=s8(630);
		fFrame.chromaQp[1]=s8(631);
		fFrame.weightedPred=pic&2;
		fFrame.weightedBipred=(pic>>2)&3;
		fFrame.initQpMinus26=s8(628);
		fFrame.deblockPresent=pic&256;
		fQp=26+s8(628);
		return Result::Staged;
	}

	// Header reader removes emulation-prevention bytes while retaining
	// the unmodified EBSP in the arena. Bounded IDR and low-delay P syntax only.
	struct Header {
		const uint8_t* data;
		unsigned size,at=1,bits=8,left=0,zeros=0,value=0;
		bool valid=true;
		unsigned read(unsigned n)
		{
			unsigned result=0;
			while (n--) {
				if (!left) {
					if (zeros==2 && at<size && data[at]==3) {
						++at;
						zeros=0;
					}
					if (at>=size) { valid=false; return 0; }
					value=data[at++];
					zeros=value ? 0 : zeros+1;
					left=8;
				}
				++bits;
				result=(result<<1)|((value>>--left)&1);
			}
			return result;
		}
		unsigned ue()
		{
			unsigned n=0;
			while (valid && !read(1)) {
				if (++n>16) { valid=false; return 0; }
			}
			return (1u<<n)-1+read(n);
		}
		int se()
		{
			const int x=ue();
			return x&1 ? (x+1)/2 : -(x/2);
		}
	};

	// Resolve both implicit and explicit L0 coefficients from the NAL,
	// then verify the plain FFmpeg VA 1.22 table for its single entry.
	// An implicit weight may be 128. Coded values are signed eight-bit.
	bool prediction(Header& h,Slice& s)
	{
		if (h.ue()!=s.lumaDenom || h.ue()!=s.chromaDenom) return false;
		for (unsigned group=0;group<2;++group) {
			const bool coded=h.read(1);
			const int standard=1<<(group ? s.chromaDenom:s.lumaDenom);
			bool different=false;
			for (unsigned c=0;c<=group;++c) {
				const int w=coded ? h.se():standard;
				const int offset=coded ? h.se():0;
				if (!h.valid || (coded && !between(w,-128,127)) || !between(offset,-128,127)
					|| u16(group ? 2466+2*c:2336)!=uint16_t(w)
					|| u16(group ? 2594+2*c:2400)!=uint16_t(offset)) return false;
				s.weight[group+c]=uint16_t(w)|(uint32_t(uint16_t(offset))<<16);
				different|=w!=standard || offset;
			}
			// FFmpeg normalizes the flag when an explicitly signalled
			// coefficient equals the default and has zero offset.
			if (fScratch[group ? 2464:2334]!=unsigned(different)) return false;
		}
		return true;
	}

	Result parseSlice(unsigned i,Slice& s)
	{
		s.firstMb=u16(14);
		s.headerBits=u16(12);
		const int qp=fQp+s8(21);
		s.deblock=fScratch[22];
		s.alpha=s8(23);
		s.beta=s8(24);
		const bool inter=fFrame.reference!=0;
		s.cabacInit=fScratch[20];
		s.lumaDenom=fScratch[2332];
		s.chromaDenom=fScratch[2333];
		if (u32(0)!=s.bytes || u32(4) || u32(8) || fScratch[16]!=(inter ? 0:2)
			|| s.lumaDenom>7 || s.chromaDenom>7
			|| fScratch[17] || u16(18) || s.cabacInit>(inter && fFrame.cabac ? 2:0)
			|| !between(qp,0,51)
			|| s.deblock>2 || !between(s.alpha,-6,6) || !between(s.beta,-6,6)
			|| (s.deblock==1 && (s.alpha || s.beta))
			|| (!fFrame.deblockPresent && (s.deblock || s.alpha || s.beta)))
			return Result::SliceFields;
		if (inter ? !oneReference(28,64):!emptyRefs(28,64)) return Result::Reference;
		s.qp=qp;
		const uint8_t* nal=fArena+s.offset;
		if (s.bytes<3 || (nal[0]&0x9f)!=(inter ? 1:5) || !(nal[0]&0x60)) return Result::Bitstream;
		for (unsigned j=1,zeros=0;j<s.bytes;++j) {
			const unsigned byte=nal[j];
			if (zeros==2) {
				if (byte<3 || (byte==3 && (j+1==s.bytes || nal[j+1]>3)))
					return Result::Bitstream;
				zeros=0;
			}
			zeros=byte ? 0 : zeros+1;
		}
		Header h{nal,s.bytes};
		if (h.ue()!=s.firstMb) return Result::Bitstream;
		const unsigned type=h.ue(),pps=h.ue();
		if ((inter ? (type!=0 && type!=5):(type!=2 && type!=7))
			|| pps>255 || h.read(fFrame.frameBits)!=fFrame.frameNum) return Result::Bitstream;
		const unsigned idr=inter ? 0:h.ue();
		if (idr>65535 || h.read(fFrame.pocBits)!=fFrame.poc) return Result::Bitstream;
		bool noPrior=false;
		if (inter) {
			// A single active L0 picture. Explicit override may only
			// repeat count 1. No modification of the list or adaptive MMCO.
			if ((h.read(1) && h.ue()) || h.read(1)
				|| (fFrame.weightedPred && !prediction(h,s)) || h.read(1)
				|| (fFrame.cabac && h.ue()!=s.cabacInit)) return Result::Bitstream;
		} else {
			noPrior=h.read(1);
			if (h.read(1)) return Result::Bitstream;
		}
		if (h.se()!=s8(21)) return Result::Bitstream;
		if (fFrame.deblockPresent) {
			if (h.ue()!=s.deblock) return Result::Bitstream;
			if (s.deblock!=1 && (h.se()!=s.alpha || h.se()!=s.beta)) return Result::Bitstream;
		}
		if (!h.valid || h.bits!=s.headerBits) return Result::Bitstream;
		if (fFrame.cabac) while (h.bits%8) if (!h.read(1)) return Result::Bitstream;
		if (!h.valid || (h.at==s.bytes && !h.left)) return Result::Bitstream;
		if (!i) {
			fFrame.pps=pps;
			fFrame.idr=idr;
			fFrame.noPrior=noPrior;
		} else if (pps!=fFrame.pps || idr!=fFrame.idr || noPrior!=fFrame.noPrior)
			return Result::Bitstream;
		return Result::Staged;
	}

	Binding fBinding;
	uint8_t* fArena;
	size_t fCapacity;
	Frame fFrame{};
	bool fBound=false,fReady=false;
	int fQp=0;
	renku_vld_part fParts[2+2*maxSlices]{};
	uint8_t fScratch[3128]{};
};
}
#endif
