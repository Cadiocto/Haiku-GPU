// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_AVC_BATCH_H
#define RENKU_RUN002_RENDER_AVC_BATCH_H
#include "RenderAvcMfx.h"
#include "PrivatePpgtt.h"

namespace n150_media {

// Kernel-private Gen12 VCS0 image. Offsets in the batch are fixed PPGTT
// addresses, never user pointers, DMA addresses, BCS mappings or GGTT slots.
// A private destination per VM. Only an explicitly provisioned prediction
// pool also has two read-only apertures for the preceding NV12 and MV.
struct AvcLayout {
	enum Id { Tables, Batch, Nal, DummyMv, Output, Mv, Intra, Deblock, Bsd, Mpr, Stamp, Count };
	static constexpr unsigned page=4096, maxNal=1024*1024;
	static constexpr unsigned predictionPages=5;
	struct Span { uint32_t va,bytes; bool writable; };
	Span bo[Count];
	uint32_t width,height,pitch,uvRows;
	uint32_t referenceVa,referenceMvVa;
	bool lowDelay;
	static constexpr unsigned roundUp(unsigned n,unsigned align)
	{
		return (n+align-1)&~(align-1);
	}

	bool configure(unsigned w,unsigned h,bool prediction=false)
	{
		if (!w || !h || (w|h)%16 || w>AvcMfx::maxWidth || h>AvcMfx::maxHeight)
			return false;
		width=w;
		height=h;
		// Tile Y: 128 bytes x 32 rows, each 16-byte column is 512 bytes.
		pitch=roundUp(w,128);
		uvRows=roundUp(h,32);
		const unsigned line=w/16*64;
		const unsigned mv=line*roundUp(h/16,2);
		const unsigned length[]={0,prediction ? predictionPages*page:page,maxNal+page,mv,pitch*(uvRows+roundUp(h/2,32)),
			mv,line,4*line,2*line,2*line,page};
		static_assert(sizeof(length)/sizeof(*length)==Count);
		unsigned next=0x200000+page;
		for (unsigned i=Batch;i<Count;++i) {
			bo[i]={next,roundUp(length[i],page),i>=Output};
			next+=bo[i].bytes+page;
		}
		lowDelay=prediction;
		referenceVa=referenceMvVa=0;
		if (prediction) {
			referenceVa=next;
			next+=bo[Output].bytes+page;
			referenceMvVa=next;
			next+=bo[Mv].bytes+page;
		}
		// Four-level table tree, a RO scratch cascade and the live PTs.
		bo[Tables]={0,(7u+((next-1)>>21))*page,false};
		return next<(prediction ? 0x04000000u:0x02000000u);
	}
};

struct AvcMemory {
	struct Lease { uint8_t* cpu; uint64_t iova; uint32_t bytes; bool writable; };
	Lease object[AvcLayout::Count];
	unsigned pat;

	// The platform owner separately checks physical run aliases, reserved
	// firmware/display pages, the retained VT-d generation and every permission.
	// Validate the full CPU/IOVA allocation before touching any provider buffer.
	bool valid(const AvcLayout& l) const
	{
		using namespace n150_copy;
		if (pat>3) return false;
		for (unsigned i=0;i<AvcLayout::Count;++i) {
			const auto& a=object[i];
			const uintptr_t p=uintptr_t(a.cpu);
			if (!p || (p&4095) || p>UINTPTR_MAX-a.bytes || !validDmaPage(a.iova)
				|| a.iova>kVaLimit-a.bytes || !a.bytes || a.bytes!=l.bo[i].bytes
				|| a.writable!=l.bo[i].writable) return false;
			for (unsigned j=0;j<i;++j) {
				const auto& b=object[j];
				if ((p<uintptr_t(b.cpu)+b.bytes && uintptr_t(b.cpu)<p+a.bytes)
					|| (a.iova<b.iova+b.bytes && b.iova<a.iova+a.bytes)) return false;
			}
		}
		return true;
	}

	// Only for detached private pages. DMA remains unarmed at this point.
	bool initialize(const AvcLayout& l) const
	{
		using namespace n150_copy;
		AvcLayout expected{};
		if (!expected.configure(l.width,l.height,l.lowDelay) || !valid(expected)) return false;
		for (const auto& a:object) memset(a.cpu,0,a.bytes);
		const auto& table=object[AvcLayout::Tables];
		const auto page=[&](unsigned i){ return reinterpret_cast<uint64_t*>(table.cpu)+i*512; };
		const auto link=[&](unsigned i){ return (table.iova+kGpuPage*i)|3; };
		const auto scratch=leafEntry(table.iova+kGpuPage*6,pat,false);
		fillPage(page(5),scratch);
		fillPage(page(4),link(5));
		fillPage(page(3),link(4));
		fillPage(page(0),link(3));
		fillPage(page(1),link(4));
		fillPage(page(2),link(5));
		page(0)[0]=link(1);
		page(1)[0]=link(2);
		for (unsigned pt=7;pt<table.bytes/kGpuPage;++pt) {
			page(2)[pt-6]=link(pt);
			fillPage(page(pt),scratch);
		}
		for (unsigned i=AvcLayout::Batch;i<AvcLayout::Count;++i) {
			const auto& a=object[i];
			for (unsigned offset=0;offset<a.bytes;offset+=kGpuPage) {
				const unsigned va=expected.bo[i].va+offset;
				page(6+(va>>21))[(va>>12)&511]=leafEntry(a.iova+offset,pat,a.writable);
			}
		}
		return true;
	}
};

// Rebuild the two apertures on a detached, per-target root only. No
// published VT-d mapping changes. Check the original complete allocation
// and derive the slot offsets internally. On an IDR both apertures map
// back to the read-only scratch page, including after a slot wrap.
inline bool avcReferenceMap(const AvcLayout& l,const AvcMemory& pool,
	unsigned count,unsigned dest,unsigned source,bool verify)
{
	using namespace n150_copy;
	using L=AvcLayout;
	L checked{};
	if (!l.lowDelay || count<2 || count>RENKU_VLD_MAX_TARGETS || dest>=count
		|| source>count || dest==source || !checked.configure(l.width,l.height,true))
		return false;
	L storage=checked;
	const unsigned pooled[]={L::Tables,L::Output,L::Mv};
	for (unsigned id:pooled) {
		if (storage.bo[id].bytes>UINT32_MAX/count) return false;
		storage.bo[id].bytes*=count;
	}
	if (!pool.valid(storage)) return false;
	const auto& tables=pool.object[L::Tables];
	const unsigned stride=checked.bo[L::Tables].bytes;
	auto* data=reinterpret_cast<uint64_t*>(tables.cpu+stride*dest);
	const auto root=tables.iova+stride*dest;
	const auto link=[&](unsigned i){ return (root+kGpuPage*i)|3; };
	const auto scratch=leafEntry(root+kGpuPage*6,pool.pat,false);
	// A fixed leaf offset is only meaningful with the original upper
	// links. Never follow a changed table entry as a CPU pointer.
	if (data[0]!=link(1) || data[512]!=link(2)) return false;
	const unsigned images[]={L::Output,L::Mv};
	for (unsigned id:images) {
		const unsigned va=id==L::Output ? checked.referenceVa:checked.referenceMvVa;
		const unsigned size=checked.bo[id].bytes;
		const auto& a=pool.object[id];
		for (unsigned off=0;off<size;off+=kGpuPage) {
			const auto leaf=source==count ? scratch:leafEntry(a.iova+source*size+off,pool.pat,false);
			const unsigned page=6+((va+off)>>21);
			if (page>=stride/kGpuPage || data[1024+page-6]!=link(page)) return false;
			auto& entry=data[page*512+(((va+off)>>12)&511)];
			if (verify && entry!=leaf) return false;
			if (!verify) entry=leaf;
		}
	}
	return true;
}

// Gen12 address/state packets follow intel/media-driver d3c30f6d,
// CodechalDecodeAvc::AddPictureCmds and mhw_vdbox_mfx_g12_X.cpp.
// Consume the kernel parser's MFX state only. The caller must not provide
// externally supplied commands. The publication point is outside this helper.
struct AvcBatch {
	static constexpr unsigned firstImage=7+6+68+26+10+10;
	static constexpr unsigned direct=firstImage+21+4*18, slices=direct+71;
	static constexpr unsigned last=slices+18*AvcIdrQueue::maxSlices+6;
	static_assert(last<=1024);
	// Every weighted P slice carries a 10-dword REF_IDX and 98-dword
	// WEIGHTOFFSET before the 18-dword slice and BSD object. The
	// one-page IDR layout is unchanged.
	static constexpr unsigned maxPSlices=AvcIdrQueue::maxSlices;
	static constexpr unsigned weightedStride=126;
	static_assert(slices+weightedStride*maxPSlices+6<=AvcLayout::predictionPages*1024);
	static bool validBytes(unsigned bytes,bool inter,bool weighted=false)
	{
		if (weighted && !inter) return false;
		const auto stride=weighted ? weightedStride:(inter ? 28u:18u);
		return bytes%4==0 && bytes/4>=slices+stride+6 && bytes/4<=slices+maxPSlices*stride+6
			&& (bytes/4-slices-6)%stride==0;
	}
	static unsigned encode(const AvcLayout& layout,const AvcIdrQueue::Frame& f,
		const AvcMfx& state,uint64_t serial,uint32_t* words,unsigned capacity)
	{
		using L=AvcLayout;
		const bool inter=f.reference!=0;
		const bool weighted=inter && f.weightedPred;
		const unsigned stride=weighted ? weightedStride:(inter ? 28:18);
		if (inter && (!layout.lowDelay || f.count>maxPSlices || f.maxRefs!=1
			|| f.pocBits || f.weightedBipred || f.target==f.reference))
			return 0;
		if (!words || !serial || !f.count || f.count>AvcIdrQueue::maxSlices
			|| capacity<slices+stride*f.count+6 || f.width!=layout.width || f.height!=layout.height
			|| !f.bytes || f.bytes>L::maxNal) return 0;
		L l{};
		if (!l.configure(f.width,f.height,layout.lowDelay)) return 0;
		bool filter=false;
		unsigned offset=0;
		for (unsigned i=0;i<f.count;++i) {
			const auto& s=f.slices[i];
			if (s.offset!=offset || !s.bytes || s.bytes>f.bytes-offset || s.deblock>2
				|| state.pairs[i].slice[1]!=(inter ? 0u:2u)
				|| s.lumaDenom>7 || s.chromaDenom>7
				|| state.pairs[i].slice[2]!=(s.lumaDenom|(unsigned(s.chromaDenom)<<8)|(unsigned(inter)<<16))
				|| state.pairs[i].slice[3]>>30!=unsigned(weighted)
				|| state.pairs[i].slice[0]!=0x71030009 || state.pairs[i].bsd[0]!=0x71280005
				|| state.pairs[i].bsd[1]!=s.bytes || state.pairs[i].bsd[2]!=s.offset) return 0;
			offset+=s.bytes;
			filter|=s.deblock!=1;
		}
		if (offset!=f.bytes || state.image[0]!=0x71000013 || (state.image[13]>>24)!=unsigned(inter)) return 0;
		for (unsigned i=0;i<4;++i)
			if (state.qm[i][0]!=0x70070010 || state.qm[i][1]!=i) return 0;
		const unsigned count=slices+stride*f.count+6;
		memset(words,0,count*4);
		// Gen12 requires a synchronous MFX_WAIT before and after mode select.
		words[0]=words[6]=0x68000100;
		words[1]=0x70000003;
		words[2]=0x20002|(filter ? 0x200u:0x100u);
		auto* surface=words+7;
		surface[0]=0x70010004;
		surface[2]=((f.width-1)<<4)|((f.height-1)<<18);
		surface[3]=0x48000003|((l.pitch-1)<<3);
		surface[4]=surface[5]=l.uvRows;
		constexpr unsigned mocs=3u<<1; // owner proves MOCS3 before activation
		auto* pipe=surface+6;
		pipe[0]=0x70020042;
		pipe[filter ? 4:1]=l.bo[L::Output].va;
		pipe[filter ? 6:3]=mocs;
		pipe[13]=l.bo[L::Intra].va;
		pipe[16]=l.bo[L::Deblock].va;
		pipe[15]=pipe[18]=pipe[51]=mocs;
		// Intel uses the current destination for unused IDR references.
		for (unsigned i=0;i<16;++i) pipe[19+i*2]=l.bo[L::Output].va;
		if (inter) pipe[19]=l.referenceVa;
		auto* indirect=pipe+68;
		indirect[0]=0x70030018;
		indirect[1]=l.bo[L::Nal].va;
		indirect[3]=mocs;
		indirect[4]=indirect[1]+L::roundUp(f.bytes,L::page);
		auto* bsp=indirect+26;
		bsp[0]=0x70040008;
		bsp[1]=l.bo[L::Bsd].va;
		bsp[4]=l.bo[L::Mpr].va;
		bsp[3]=bsp[6]=mocs;
		auto* picture=bsp+10;
		picture[0]=0x71250008;
		picture[1]=1; // No PicID remapping.
		memcpy(words+firstImage,state.image,sizeof(state.image));
		memcpy(words+firstImage+21,state.qm,sizeof(state.qm));
		auto* mv=words+direct;
		mv[0]=0x71020045;
		for (unsigned i=0;i<16;++i) mv[1+i*2]=l.bo[L::DummyMv].va;
		mv[33]=mv[36]=mocs;
		mv[34]=l.bo[L::Mv].va;
		mv[69]=mv[70]=f.displayPoc;
		if (inter) {
			mv[1]=l.referenceMvVa;
			mv[37]=mv[38]=f.referencePoc;
		}
		for (unsigned i=0;i<f.count;++i) {
			auto* dst=words+slices+stride*i;
			if (inter) {
				// MFX_AVC_REF_IDX_STATE, L0. Store 0 is the only
				// progressive short-term reference. Entries 1..31 unused.
				dst[0]=0x71040008;
				dst[2]=0x80808000;
				for (unsigned n=3;n<10;++n) dst[n]=0x80808080;
				dst+=10;
				if (weighted) {
					dst[0]=0x71050060; // MFX_AVC_WEIGHTOFFSET_STATE L0
					memcpy(dst+2,f.slices[i].weight,sizeof(f.slices[i].weight));
					dst+=98;
				}
			}
			memcpy(dst,&state.pairs[i],sizeof(state.pairs[i]));
		}
		auto* end=words+count-6;
		// Ordered 64-bit PPGTT breadcrumb. The engine's CSB retirement,
		// idle, MFX status and CPU visibility must also be verified.
		end[0]=0x13004083;
		end[1]=l.bo[L::Stamp].va;
		end[3]=uint32_t(serial);
		end[4]=uint32_t(serial>>32);
		end[5]=0x05000000; // MI_BATCH_BUFFER_END
		return count;
	}
};
}
#endif
