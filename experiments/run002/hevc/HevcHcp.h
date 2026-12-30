// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_HEVC_HCP_H
#define RENKU_RUN002_HEVC_HCP_H
#include "../render/RenderMediaVld.h"
#include "HevcStorage.h"
#include "HevcAddresses.h"
#include <stddef.h>
#include <string.h>

namespace n150_media {

// Restricted HEVC long-format decode. Serialized, one outstanding picture.
// The owner must first authenticate the process and context, pin the target
// table and provide an exclusive private NAL allocation. Allocate on the heap.
// GPU virtual addresses are local to the detached image. Backing storage,
// profile publication and execution on VCS remain with the owner.
class HevcHcp {
public:
	struct Binding {
		uint64_t owner,context,generation,previous;
		uint32_t profile,width,height,count;
		uint32_t targets[RENKU_VLD_MAX_TARGETS];
	};
	struct Surface {
		uint64_t sequence;
		uint32_t target,poc;
	};
	struct Ticket {
		uint64_t owner,context,generation;
		Surface output;
	};
	struct Frame {
		Ticket ticket;
		Surface references[2]; // dense HCP order, no user addresses or DMA indices
		uint32_t refCount,l0,bytes;
		HevcStorage storage;
		HevcAddresses addresses;
		uint32_t pipe[7],surface[5],refSurface[5],qm[20][18],picture[41],slice[13],ref[18],bsd[3];
		// WaDummyReference requires an empty HCP_REF_IDX_STATE even
		// on IDR. BSD always starts at private byte 0.
	};
	enum class Result {
		Staged,Busy,BindingError,Sequence,Layout,Copy,Capacity,
		Picture,Reference,SliceFields,Bitstream
	};

	HevcHcp(const Binding& b,uint8_t* arena,size_t capacity)
		: fBinding(b),fArena(arena),fCapacity(capacity)
	{
		if (!arena || !capacity || capacity>RENKU_VLD_MAX_BYTES
			|| uintptr_t(arena)>UINTPTR_MAX-capacity || !b.owner || !b.context
			|| !b.generation || (b.profile!=RENKU_HEVC_MAIN && b.profile!=RENKU_HEVC_MAIN10)
			|| !b.width || b.width>4096 || (b.width&7)
			|| !b.height || b.height>4096 || (b.height&7)
			|| b.count<3 || b.count>RENKU_VLD_MAX_TARGETS) return;
		for (unsigned i=0;i<b.count;++i) {
			if (!b.targets[i] || b.targets[i]==UINT32_MAX) return;
			for (unsigned j=0;j<i;++j) if (b.targets[i]==b.targets[j]) return;
		}
		fBound=true;
	}
	HevcHcp(const HevcHcp&)=delete;
	HevcHcp& operator=(const HevcHcp&)=delete;
	bool valid() const { return fBound; }
	const Binding& binding() const { return fBinding; }
	const Frame* front() const { return fPending ? &fFrame : nullptr; }
	const uint8_t* nal() const { return fPending ? fArena : nullptr; }

	// The caller snapshots control once and must use checked user_memcpy
	// semantics for every copyIn, including the descriptor array.
	template<class CopyIn>
	Result stage(const renku_vld_control& control,uint64_t generation,CopyIn copyIn)
	{
		if (fPending) return Result::Busy;
		const auto& x=control.in;
		const renku_vld_reply empty{};
		if (!fBound || generation!=fBinding.generation || x.owner!=fBinding.owner
			|| x.context!=fBinding.context || !owns(x.target)
			|| x.profile!=fBinding.profile) return Result::BindingError;
		if (fBinding.previous==UINT64_MAX || x.sequence!=fBinding.previous+1)
			return Result::Sequence;
		renku_vld_part parts[3]{};
		if (x.abi!=RENKU_VLD_ABI || x.size!=sizeof(control) || x.reserved
			|| x.op!=RENKU_VLD_SUBMIT || x.timeout_ns || x.width || x.height
			|| x.count!=3 || x.bytes>RENKU_VLD_MAX_BYTES
			|| memcmp(&control.out,&empty,sizeof(empty))
			|| !span(x.address,sizeof(parts))) return Result::Layout;
		if (!copyIn(parts,x.address,sizeof(parts))) return Result::Copy;
		if (parts[0].type!=0 || parts[0].bytes!=sizeof(fPic)
			|| parts[1].type!=4 || parts[1].bytes!=sizeof(fSlice)
			|| parts[2].type!=5 || parts[2].bytes<5
			|| x.bytes!=sizeof(fPic)+sizeof(fSlice)+parts[2].bytes)
			return Result::Layout;
		for (const auto& p:parts) if (!span(p.address,p.bytes)) return Result::Layout;
		if (parts[2].bytes>fCapacity) return Result::Capacity;
		struct Cleanup {
			HevcHcp& h;
			~Cleanup()
			{
				memset(h.fPic,0,sizeof(h.fPic));
				memset(h.fSlice,0,sizeof(h.fSlice));
				if (!h.fPending) h.clear();
			}
		} cleanup{*this};
		if (!copyIn(fPic,parts[0].address,sizeof(fPic))
			|| !copyIn(fSlice,parts[1].address,sizeof(fSlice))) return Result::Copy;
		fFrame.ticket={x.owner,x.context,generation,{x.sequence,x.target,u32(fPic+4)}};
		if (!picture() || !HevcStorage::plan(fBinding.width,fBinding.height,
			8+fPic[457],3+fPic[461]+fPic[462],fFrame.storage)) return Result::Picture;
		if (!references()) return Result::Reference;
		if (!slice(parts[2].bytes)) return Result::SliceFields;
		fFrame.bytes=parts[2].bytes;
		if (!copyIn(fArena,parts[2].address,parts[2].bytes)) return Result::Copy;
		if (!header()) return Result::Bitstream;
		// Bind NAL, private scratch and the exact dense reference order
		// before making the job visible. No user address is carried over.
		unsigned refs[2]={HevcAddresses::none,HevcAddresses::none};
		for (unsigned i=0;i<fFrame.refCount;++i)
			refs[i]=slot(fFrame.references[i].target);
		if (!fFrame.addresses.configure(fFrame.storage,fFrame.bytes,slot(x.target),
			refs,fFrame.refCount,fFrame.l0)) return Result::Layout;
		emit();
		fPending=true;
		return Result::Staged;
	}

	// Only the owner may retire a matching hardware ticket after proven
	// quiescence. A terminal error breaks the prediction chain until IDR.
	bool retire(const Ticket& ticket,bool idle,bool visible)
	{
		const auto& t=fFrame.ticket;
		if (!fPending || !idle || t.owner!=ticket.owner || t.context!=ticket.context
			|| t.generation!=ticket.generation || t.output.target!=ticket.output.target
			|| t.output.sequence!=ticket.output.sequence || t.output.poc!=ticket.output.poc)
			return false;
		fBinding.previous=t.output.sequence;
		if (visible) {
			fVisible[1]=fFrame.refCount ? fVisible[0] : Surface{};
			fVisible[0]=t.output;
		} else {
			fVisible[0]=fVisible[1]={};
		}
		fPending=false;
		clear();
		return true;
	}

private:
	Binding fBinding;
	uint8_t* const fArena;
	const size_t fCapacity;
	Frame fFrame{};
	Surface fVisible[2]{};
	bool fBound=false,fPending=false;
	// VA 1.22 fixed wire sizes, little endian. Do not import libva into kernel.
	uint8_t fPic[604]{},fSlice[264]{};
	uint8_t fParameters[120]{};
	uint32_t fPps=0;

	void clear()
	{
		if (fFrame.bytes) memset(fArena,0,fFrame.bytes);
		memset(&fFrame,0,sizeof(fFrame));
	}
	unsigned slot(uint32_t target) const
	{
		for (unsigned i=0;i<fBinding.count;++i) if (fBinding.targets[i]==target) return i;
		return HevcAddresses::none;
	}
	bool owns(uint32_t target) const { return slot(target)!=HevcAddresses::none; }
	static bool span(uint64_t a,unsigned n) { return a && n && a<=UINTPTR_MAX-n; }
	static unsigned u16(const uint8_t* p) { return p[0]|(p[1]<<8); }
	static uint32_t u32(const uint8_t* p) { return u16(p)|(uint32_t(u16(p+2))<<16); }
	static bool zero(const uint8_t* p,unsigned n)
	{
		for (unsigned i=0;i<n;++i) if (p[i]) return false;
		return true;
	}
	static unsigned bit(unsigned v,unsigned i) { return (v>>i)&1; }
	bool idr() const { return bit(u32(fPic+556),12); }

	bool picture() const
	{
		const auto* p=fPic;
		const unsigned flags=u32(p+452),syntax=u32(p+556);
		const unsigned depth=fBinding.profile==RENKU_HEVC_MAIN10 ? 2 : 0;
		const unsigned cb=p[461]+p[462],tu=p[463]+p[464];
		if (u32(p)!=fFrame.ticket.output.target || !zero(p+8,20)
			|| u16(p+448)!=fBinding.width || u16(p+450)!=fBinding.height
			|| (flags&3)!=1 || (flags&~0x307e1u) || p[456]!=2
			|| p[457]!=depth || p[458]!=depth || p[459]!=255 || p[460]!=255
			|| cb<1 || cb>3 || (fBinding.width|fBinding.height)%(8u<<p[461])
			|| p[463]>p[461] || tu>3 || tu>cb+1 || p[465]!=253 || p[466]
			|| p[467]>cb+1-p[463] || p[468]>cb+1-p[463]
			|| int8_t(p[469])<-26-6*int(depth) || int8_t(p[469])>25
			|| p[470]>(bit(flags,10) ? p[462] : 0)
			|| int8_t(p[471])<-12 || int8_t(p[471])>12
			|| int8_t(p[472])<-12 || int8_t(p[472])>12
			|| p[473]>cb+1 || !zero(p+474,82)
			|| (syntax&~0x84u)!=(idr() ? 0x3800u : 0u)
			|| p[560]>12 || !zero(p+561,7) || !zero(p+572,32)) return false;
		// Keep picture parameters stable from IDR to IDR. The random-access,
		// intra and IDR bits share byte 557; only these three may change.
		return idr() || (!memcmp(p+448,fParameters,109)
			&& !memcmp(p+558,fParameters+110,10));
	}
	bool references()
	{
		const auto& out=fFrame.ticket.output;
		unsigned expected=0;
		if (idr()) {
			if (out.poc || u32(fPic+568)) return false;
		} else {
			if (!fVisible[0].sequence || out.poc>INT32_MAX
				|| out.poc!=fVisible[0].poc+1) return false;
			expected=fVisible[1].sequence ? 2 : 1;
		}
		unsigned seen=0;
		for (unsigned i=0;i<15;++i) {
			const auto* ref=fPic+28*(i+1);
			if (!zero(ref+12,16)) return false;
			if (u32(ref)==UINT32_MAX) {
				if (u32(ref+4) || u32(ref+8)!=1) return false;
				continue;
			}
			const unsigned slot=out.poc-u32(ref+4)-1;
			if (slot>=expected || (seen&(1u<<slot))
				|| u32(ref+8)!=0x10 || u32(ref)!=fVisible[slot].target
				|| u32(ref)==out.target || u32(ref+4)!=fVisible[slot].poc)
				return false;
			seen|=1u<<slot;
			if (!slot) {
				if (fSlice[20]!=i) return false;
				fFrame.l0=fFrame.refCount;
			}
			fFrame.references[fFrame.refCount++]=fVisible[slot];
		}
		return fFrame.refCount==expected;
	}
	bool slice(unsigned bytes) const
	{
		const auto* s=fSlice;
		const unsigned flags=u32(s+52),syntax=u32(fPic+556);
		const unsigned n=u32(s+12);
		const int qp=26+int8_t(fPic[469])+int8_t(s[59]);
		if (u32(s)!=bytes || !zero(s+4,8) || n<3 || n>=bytes || n>64
			|| u32(s+16) || (flags&~0x24c0u)!=(idr() ? 0x1009u : 0x1005u)
			|| (bit(flags,10) && (idr() || !bit(syntax,2)))
			|| (!bit(syntax,7) && (flags&0xc0)) || (!bit(u32(fPic+452),16) && bit(flags,13))
			|| s[56]!=(bit(flags,10) ? 0 : 255) || s[57] || s[58]
			|| qp<-6*int(fPic[457]) || qp>51 || !zero(s+60,186)
			|| s[246]>(idr() ? 0 : 4) || !zero(s+247,17)) return false;
		for (unsigned i=idr() ? 20 : 21;i<50;++i) if (s[i]!=255) return false;
		return true;
	}

	struct Bits {
		const uint8_t* data;
		unsigned end,pos=16;
		bool good=true;
		unsigned read(unsigned n=1)
		{
			if (n>end-pos) { good=false;return 0; }
			unsigned value=0;
			while (n--) {
				value=value*2+bit(data[pos/8],7-pos%8);
				++pos;
			}
			return value;
		}
		unsigned ue()
		{
			unsigned z=0;
			while (!read()) {
				if (!good || ++z>15) { good=false;return 0; }
			}
			return ((1u<<z)-1)+read(z);
		}
		int se() { const int n=ue();return n&1 ? (n+1)/2 : -n/2; }
	};
	bool header()
	{
		// Accept only a single EBSP NAL with no EPB in the short header.
		// CABAC data is opaque, but a second start code cannot be smuggled in.
		const unsigned n=u32(fSlice+12);
		if (fArena[1]!=1 || (idr() ? fArena[0]!=38 && fArena[0]!=40 : fArena[0]!=2))
			return false;
		unsigned zeros=0;
		for (unsigned i=2;i<fFrame.bytes;++i) {
			const unsigned v=fArena[i];
			if (zeros==2 && v<=3) {
				if (v!=3 || i<n || i+1==fFrame.bytes || fArena[i+1]>3) return false;
				zeros=0;
			} else zeros=v==0 ? zeros+1 : 0;
		}
		Bits b{fArena,n*8};
		if (!b.read()) return false;
		if (idr()) b.read(); // no_output_of_prior_pics_flag
		const unsigned pps=b.ue();
		if (pps>63 || (!idr() && pps!=fPps) || b.ue()!=(idr() ? 2u : 1u)) return false;
		const unsigned syntax=u32(fPic+556),flags=u32(fSlice+52);
		if (!idr()) {
			const unsigned bits=fPic[560]+4;
			if (b.read(bits)!=(fFrame.ticket.output.poc&((1u<<bits)-1)) || b.read())
				return false;
			const unsigned start=b.pos;
			if (b.ue()!=fFrame.refCount || b.ue()) return false;
			for (unsigned i=0;i<fFrame.refCount;++i)
				if (b.ue() || !b.read()) return false;
			if (b.pos-start!=u32(fPic+568)
				|| (bit(syntax,2) && b.read()!=bit(flags,10))) return false;
		}
		if (bit(syntax,7) && (b.read()!=bit(flags,6) || b.read()!=bit(flags,7))) return false;
		if (!idr() && ((b.read() && b.ue()) || b.ue()!=fSlice[246])) return false;
		if (b.se()!=int8_t(fSlice[59])
			|| (bit(u32(fPic+452),16) && b.read()!=bit(flags,13))
			|| !b.read()) return false;
		while (b.pos%8) if (b.read()) return false;
		if (!b.good || b.pos!=b.end) return false;
		if (idr()) {
			memcpy(fParameters,fPic+448,sizeof(fParameters));
			fPps=pps;
		}
		return true;
	}

	// Intel media-driver 24.4.4, Gen12 HCP, single pipe without tiles.
	// Packet groups only. GPU allocation, pin verification, WA packets,
	// status stores and fences remain the responsibility of the owner.
	void emit()
	{
		auto& f=fFrame;
		const auto* p=fPic;
		const auto* s=fSlice;
		const unsigned flags=u32(p+452),sf=u32(s+52);
		// Clear HEVC, legacy single pipe. The owner must bracket pipe
		// mode select with MFX_WAIT and apply any required prefetch WA.
		f.pipe[0]=0x73800005;
		f.surface[0]=0x73810003;
		f.surface[1]=f.storage.pitch-1;
		f.surface[2]=f.storage.uvRows|((p[457] ? 13u : 4u)<<27);
		f.surface[3]=0xffff;
		memcpy(f.refSurface,f.surface,sizeof(f.surface));
		f.refSurface[1]|=5u<<28;
		unsigned index=0;
		for (unsigned size=0;size<4;++size)
			for (unsigned pred=0;pred<2;++pred)
				for (unsigned color=0;color<(size==3 ? 1u : 3u);++color) {
					auto* q=f.qm[index++];
					q[0]=0x73840010;
					q[1]=pred|(size<<1)|(color<<3)|(size>=2 ? 16u<<5 : 0);
					memset(q+2,16,size ? 64 : 16);
				}
		auto* pic=f.picture;
		const unsigned cb=8u<<p[461];
		pic[0]=0x73900027;
		pic[1]=(fBinding.width/cb-1)|((fBinding.height/cb-1)<<16);
		pic[2]=p[461]|((p[461]+p[462])<<2)|(p[463]<<4)|((p[463]+p[464])<<6)
			|((p[465]&3)<<8)|(((p[465]+p[466])&3)<<10)|(1u<<29);
		pic[3]=2u<<20;
		pic[4]=(bit(u32(p+556),7)<<3)|(bit(flags,10)<<5)|(p[470]<<6)
			|(bit(flags,9)<<9)|(p[473]<<10)|(bit(flags,8)<<13)
			|(bit(flags,17)<<15)|(1u<<21)|(bit(flags,5)<<22)
			|(bit(flags,6)<<23)|(bit(flags,7)<<26);
		pic[5]=(p[471]&31)|((p[472]&31)<<5)|(p[467]<<10)|(p[468]<<13)
			|((p[460]&15)<<16)|((p[459]&15)<<20)|(p[458]<<24)|(p[457]<<27);
		const int qp=26+int8_t(p[469])+int8_t(s[59]);
		f.slice[0]=0x7394000b;
		f.slice[3]=(idr() ? 2u : 1u)|4u|(qp<0 ? 8u : 0u)|(bit(sf,10)<<5)
			|((qp<0 ? -qp : qp)<<6);
		f.slice[4]=(bit(sf,13)<<10)|(bit(sf,7)<<11)|(bit(sf,6)<<12)
			|(idr() ? 0 : 1u<<14)|(bit(sf,12)<<15)|((4u-s[246])<<23)
			|(bit(sf,10) ? f.l0<<26 : 0);
		f.slice[5]=u32(s+12);
		// Intel Gen12 ADL-N inherits WaDummyReference from TGL.
		// IDR carries only the header, DW1 and all 16 entries stay zero.
		f.ref[0]=0x73920010;
		if (!idr()) f.ref[2]=0x8001|(f.l0<<8); // progressive, L0 points at POC-1
		f.bsd[0]=0x73a00001;
		f.bsd[1]=f.bytes;
	}
};

} // namespace n150_media
#endif
