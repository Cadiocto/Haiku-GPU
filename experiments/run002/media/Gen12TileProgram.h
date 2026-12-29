// SPDX-License-Identifier: MIT
// Kernel-private VLD planning only. A single owner serializes all access,
// holds its target leases and provides a disjoint page-aligned heap buffer.
// No user commands, PPGTT bindings, queues or exposed codec bits.
#pragma once
#include "Gen12TilePicture.h"

namespace n150_tiles {
struct Gen12TilePackets {
	Gen12TilePicture state;
	Gen12TileBatch tiles;
	// Preserve potential future references as well as today's active
	// roles. IDs are opaque and can never be used as slot indices.
	uint32_t keep[8];
	uint32_t mode[9],surface[9][5],indirect[29];
	unsigned modeWords,surfaces,indirectWords;
	unsigned pitch,uvRows,surfaceBytes,packed,mapped;
	static constexpr unsigned page=4096,base=0x401000;
	static constexpr unsigned allocation(unsigned n) { return ((n+page-1)&~(page-1))+page; }

	// The future VCS address-space owner must map [base,base+mapped)
	// read-only, with an unmapped guard at both ends. Include one zero
	// prefetch page. MOCS index 3 still needs device qualification.
	void layout(unsigned width,unsigned height,bool av1,bool ten,unsigned bytes)
	{
		packed=bytes;
		mapped=allocation(bytes);
		pitch=(width*(ten ? 2:1)+127)&~127u;
		uvRows=(height+63)&~63u;
		surfaceBytes=pitch*(uvRows+uvRows/2);
		memset(mode,0,sizeof(mode));
		modeWords=av1 ? 8:9;
		mode[0]=mode[modeWords-1]=0x68000100; // MFX_WAIT
		mode[1]=av1 ? 0x71800004:0x73800005;
		mode[2]=av1 ? 2u<<5:1u<<5;
		surfaces=state.refs ? (av1 ? 9:4):1;
		for (unsigned i=0;i<surfaces;++i) {
			auto* w=surface[i];
			const unsigned id=i ? i+(av1 ? 5:1):0;
			w[0]=av1 ? 0x71810003:0x73810003;
			w[1]=(pitch-1)|(id<<28);
			w[2]=uvRows|((ten ? 13u:4u)<<27);
			w[3]=av1 ? 0:65535;
			w[4]=0;
		}
		memset(indirect,0,sizeof(indirect));
		indirectWords=av1 ? 6:29;
		indirect[0]=av1 ? 0x71830004:0x7383001b;
		indirect[1]=base;
		indirect[3]=3u<<1;
		indirect[4]=base+mapped-page;
	}
};

// Heap only. Owner initializes targets from its private BIND snapshot and
// passes the corresponding fresh entropy binding. A successful stage owns
// the payload until retire() accepts the matching completion. A failed
// execution invalidates all history and requires a new key picture.
class Gen12TileProgram {
public:
	Gen12TileProgram(uint64_t a,uint64_t c,uint64_t e,unsigned codec,unsigned w,unsigned h,
		const uint32_t* ids,unsigned n,Av1Cdf* av1,Vp9Probabilities* vp9)
		: owner(a),context(c),epoch(e),profile(codec),width(w),height(h),cdf(av1),probs(vp9),
		  ten(codec==RENKU_AV1_MAIN10 || codec==RENKU_VP9_2)
	{
		if (!a || !c || !e || !ids || !n || n>limit || w<16 || h<16 || w>8192 || h>8192
			|| (w&1) || (h&1) || bool(cdf)==bool(probs)
			|| (cdf ? (codec!=RENKU_AV1_MAIN && codec!=RENKU_AV1_MAIN10)
				: (codec!=RENKU_VP9_0 && codec!=RENKU_VP9_2))) return;
		for (unsigned i=0;i<n;++i) {
			if (!ids[i] || ids[i]==VA_INVALID_ID) return;
			for (unsigned j=0;j<i;++j) if (ids[j]==ids[i]) return;
			history[i].target=ids[i];
		}
		bound=n;
	}
	Gen12TileProgram(const Gen12TileProgram&)=delete;
	Gen12TileProgram& operator=(const Gen12TileProgram&)=delete;

	// q and the target ticket are already private. The owner checks that
	// t.target is writable, all history surfaces are still pinned and t was
	// issued for this context. copyin must reject non-user/inaccessible VAs.
	template<class CopyIn>
	bool stage(const DecodeTicket& t,const renku_vld_request& q,uint8_t* data,
		unsigned capacity,CopyIn& copyin)
	{
		if (!bound || pending.sequence || t.owner!=owner || t.context!=context || t.epoch!=epoch
			|| !t.sequence || t.sequence!=previous+1 || find(t.target)==bound
			|| q.owner!=owner || q.context!=context || q.target!=t.target || q.sequence!=t.sequence
			|| q.abi!=RENKU_VLD_ABI || q.size!=sizeof(renku_vld_control) || q.op!=RENKU_VLD_SUBMIT
			|| q.timeout_ns || q.width || q.height || q.reserved || q.profile!=profile
			|| !q.bytes || q.bytes>RENKU_VLD_MAX_BYTES || !data || uintptr_t(data)%packets.page
			|| q.count<3 || !(q.count&1) || q.count>RENKU_VLD_MAX_PARTS || (!cdf && q.count!=3)
			|| !range(q.address,q.count*sizeof(renku_vld_part))) return false;
		const unsigned n=(q.count-1)/2;
		const unsigned fixed=cdf ? sizeof(av)+n*sizeof(tile[0]):sizeof(vp)+sizeof(slice);
		if (q.bytes<=fixed || capacity<packets.allocation(q.bytes-fixed)) return false;
		const unsigned bytes=q.bytes-fixed;
		// read() can succeed only after overwriting the entire payload.
		// Clear the tail and prefetch page here, and the complete extent
		// on every partial copy, parse failure or final retirement.
		memset(data+bytes,0,packets.allocation(bytes)-bytes);
		bool ok=read(q,data,bytes,copyin) && compile(t,data,bytes,n);
		// In particular retain no embedded anchor-list pointer on errors.
		memset(&av,0,sizeof(av));
		if (!ok) {
			memset(data,0,packets.allocation(bytes));
			return false;
		}
		pending=t;
		payload=data;
		return true;
	}
	const Gen12TilePackets* plan() const { return pending.sequence ? &packets:nullptr; }
	const uint8_t* input() const { return payload; }

	// idle, success and writeback come from the trusted owner after the
	// matching status fence and cache visibility, never the VLD request.
	bool retire(const DecodeTicket& t,bool idle,bool success,unsigned update,
		const Av1Table* avResult,const Vp9Table* vpResult)
	{
		if (!pending.sequence || !pending.same(t) || !idle || (cdf ? bool(vpResult)
				: (avResult || update!=Av1Cdf::noUpdate)) || (!success && (avResult || vpResult)))
			return false;
		if (cdf ? !cdf->retire(t,idle,success,update,avResult)
				: !probs->retire(t,idle,success,vpResult)) return false;
		if (!success || current.key)
			for (unsigned i=0;i<bound;++i) history[i].sequence=0;
		if (success) {
			history[find(t.target)]={t.target,t.sequence,hint};
			last=current;
		}
		memset(payload,0,packets.mapped);
		payload=nullptr;
		pending={};
		previous=t.sequence;
		return true;
	}

private:
	static constexpr unsigned limit=RENKU_VLD_MAX_TARGETS;
	const uint64_t owner,context,epoch;
	const unsigned profile,width,height;
	Av1Cdf* const cdf;
	Vp9Probabilities* const probs;
	const bool ten;
	unsigned bound=0;
	uint64_t previous=0;
	DecodeTicket pending{};
	Gen12TilePicture::Reference history[limit]{};
	Gen12TilePicture::Previous last{},current{};
	uint8_t hint=0;
	Gen12TilePackets packets{};
	uint8_t* payload=nullptr;
	VADecPictureParameterBufferVP9 vp{};
	VASliceParameterBufferVP9 slice{};
	VADecPictureParameterBufferAV1 av{};
	VASliceParameterBufferAV1 tile[maxTiles]{};

	unsigned find(uint32_t id) const
	{
		for (unsigned i=0;i<bound;++i) if (history[i].target==id) return i;
		return bound;
	}
	bool reference(const DecodeTicket& t,unsigned id)
	{
		const auto k=find(id);
		if (k==bound || id==t.target || !history[k].sequence || history[k].sequence>=t.sequence)
			return false;
		auto& p=packets.state;
		if (p.refs>=7) return false;
		p.ref[p.refs++]=history[k];
		return true;
	}
	static bool range(uint64_t address,unsigned length)
	{
		return address && length && address<=(UINT64_C(1)<<47)-length;
	}
	template<class CopyIn>
	bool read(const renku_vld_request& q,uint8_t* data,unsigned bytes,CopyIn& copyin)
	{
		unsigned copied=0;
		for (unsigned i=0;i<q.count;++i) {
			renku_vld_part part{};
			if (!copyin(&part,q.address+i*sizeof(part),sizeof(part))
				|| !range(part.address,part.bytes)) return false;
			if (!i) {
				if (part.type!=VAPictureParameterBufferType
					|| part.bytes!=(cdf ? sizeof(av):sizeof(vp))
					|| !copyin(cdf ? static_cast<void*>(&av):static_cast<void*>(&vp),
						part.address,part.bytes)) return false;
			} else if (i&1) {
				if (part.type!=VASliceParameterBufferType
					|| part.bytes!=(cdf ? sizeof(tile[0]):sizeof(slice))
					|| !copyin(cdf ? static_cast<void*>(&tile[i/2]):static_cast<void*>(&slice),
						part.address,part.bytes)) return false;
			} else {
				if (part.type!=VASliceDataBufferType || part.bytes>bytes-copied
					|| part.bytes!=(cdf ? tile[i/2-1].slice_data_size:slice.slice_data_size)
					|| !copyin(data+copied,part.address,part.bytes)) return false;
				copied+=part.bytes;
			}
		}
		return copied==bytes;
	}
	// A VP9 VA data buffer preserves the uncompressed header. Cross-check
	// the fixed syntax and first_partition_size before trusting the BSD
	// boundary. The variable-length inter header still needs a full parser.
	bool header(const uint8_t* data) const
	{
		const auto& f=vp.pic_fields.bits;
		const unsigned end=vp.frame_header_length_in_bytes;
		if (end<4 || data[0]!=(0x80|(ten<<4)|(f.frame_type<<2)|(f.show_frame<<1)
				|f.error_resilient_mode)) return false;
		if (!f.frame_type) {
			if (end<11 || data[1]!=0x49 || data[2]!=0x83 || data[3]!=0x42
				|| (ten && (data[4]&128)) || (((data[4]>>(ten ? 4:5))&7)==7))
				return false;
			const uint64_t dimensions=(uint64_t(data[4])<<32)|(uint64_t(data[5])<<24)
				|(uint64_t(data[6])<<16)|(uint64_t(data[7])<<8)|data[8];
			const uint32_t coded=uint32_t(dimensions>>(ten ? 3:4));
			if ((coded>>16)+1!=width || (coded&65535)+1!=height) return false;
		}
		const unsigned tail=(data[end-3]<<16)|(data[end-2]<<8)|data[end-1];
		for (unsigned pad=0;pad<8;++pad) {
			if (!(tail&((1u<<pad)-1)) && ((tail>>pad)&65535)==vp.first_partition_size)
				return true;
		}
		return false;
	}
	bool compile(const DecodeTicket& t,const uint8_t* data,unsigned bytes,unsigned n)
	{
		auto& p=packets.state;
		p.refs=0;
		if (cdf) {
			const auto& f=av.pic_info_fields.bits;
			if (av.frame_width_minus1+1u!=width || av.frame_height_minus1+1u!=height
				|| av.current_frame!=t.target || av.primary_ref_frame>7
				|| !packets.tiles.avp(av,ten,tile,n,bytes)) return false;
			for (unsigned i=0;i<n;++i) {
				if (tile[i].anchor_frame_idx || tile[i].tile_idx_in_tile_list) return false;
				for (auto r:tile[i].va_reserved) if (r) return false;
			}
			if (f.frame_type==1) for (auto k:av.ref_frame_idx)
				if (k>=8 || !reference(t,av.ref_frame_map[k])) return false;
			if (!p.avp(av)) return false;
			memcpy(packets.keep,av.ref_frame_map,sizeof(packets.keep));
			current={!f.frame_type,!f.frame_type,bool(f.show_frame)};
			hint=av.order_hint;
			const unsigned k=av.primary_ref_frame;
			if (k!=7 && k>=p.refs) return false;
			if (!cdf->begin(t,av,k==7 ? 0:p.ref[k].sequence,packets.tiles)) return false;
		} else {
			const auto& f=vp.pic_fields.bits;
			if (vp.frame_width!=width || vp.frame_height!=height
				|| !packets.tiles.hcp(vp,ten,bytes,slice,data) || !header(data)) return false;
			if (f.frame_type && !f.intra_only) {
				const unsigned idx[]={f.last_ref_frame,f.golden_ref_frame,f.alt_ref_frame};
				for (auto k:idx) if (!reference(t,vp.reference_frames[k])) return false;
			}
			if (!p.hcp(vp,last) || !probs->begin(t,vp,packets.tiles)) return false;
			current={!f.frame_type,bool(f.intra_only),bool(f.show_frame)};
			memcpy(packets.keep,vp.reference_frames,sizeof(packets.keep));
		}
		packets.layout(width,height,bool(cdf),ten,bytes);
		return true;
	}
};
}
