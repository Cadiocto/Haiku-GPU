// SPDX-License-Identifier: MIT
// Gen12LP XCS register list and workaround layout as in BcsContext.cpp.
// Non-render engine fields checked against Linux v6.16 intel_lrc.c,
// gen8_engine_cs.c, intel_gt_regs.h and intel_engine_types.h.
// MFX/HCP status from Intel media-driver 24.4.4, AVP model from PRM below.
#ifndef RENKU_RUN002_NATIVE_VCS_CONTEXT_H
#define RENKU_RUN002_NATIVE_VCS_CONTEXT_H
#include "RenderAvcBatch.h"
#include "NativeVcsParkLease.h"

namespace n150_media {

// Six GGTT slots distinct from BCS, RCS and display. The owner must grant
// just this span for the private pins before installing HWSP and enabling VCS.
struct VcsGlobals {
	static constexpr unsigned pages=6;
	uint32_t* cpu;
	uint64_t iova;
	uint32_t base;
	uint32_t* ring() const { return cpu; }
	uint64_t* status() const { return reinterpret_cast<uint64_t*>(cpu+1024); }
	uint32_t hwsp() const { return base+4096; }
	uint32_t lrca() const { return base+8192; }
	bool valid() const
	{
		const auto at=uintptr_t(cpu);
		constexpr unsigned bytes=pages*4096;
		return at && !(at&4095) && at<=UINTPTR_MAX-bytes
			&& n150_copy::validDmaPage(iova) && iova<=n150_copy::kVaLimit-bytes
			&& !(base&4095) && base>=8*0x200000 && base<511*0x200000
			&& (base&0x1fffff)<=0x200000-bytes-4096;
	}
};

struct VcsContext {
	// All writes into the engine HWSP stay outside the CSB (0x40..0xbf).
	static constexpr unsigned done=0x100,errors=0x104,conceal=0x108,pre=0x10c;
	static constexpr unsigned vd0=0x1c0000,aux=0x4218;
	static constexpr unsigned poison=UINT32_MAX;
	static constexpr unsigned tail=44*4;
	static constexpr unsigned errorMask=0xfbff,concealMask=0xffff;
	// Intel media-driver 24.4.4 mhw_mmio_g12.h, mhw_vdbox_hcp_interface.h
	// and codechal_decoder.cpp. STORE_REGISTER_MEM uses VD0-relative offsets.
	static constexpr unsigned cabac=0x2804,decode=0x2800,cabacMask=0x0879;
	// Intel TGL PRM 703046 Vol 2c Part 1 pp.108-111, 703062 Vol 8 p.30.
	// ADL-N uses the G12 TGL LP media interface. The newer common
	// softlet's +0x2b08 is neither of these two read-only registers.
	// Keep AVP host-only pending a documented fuse check, the Gen12
	// prerequisite workload and proof of frame-specific status on 46D4.
#if defined(N150_TILE_OWNER_TEST) && !defined(__HAIKU__)
	static constexpr bool avpModel=true;
	static constexpr unsigned av1Status=0x2b04,av1UnitDone=0x2b00;
	static constexpr unsigned av1BitstreamBound=1,av1MotionOverflow=2;
	static constexpr unsigned av1PipeActive=1u<<31,av1ActiveUnits=0x3fe00u;
	// Inverted done signals at bits 17:9. All remaining bits in
	// either register are MBZ. A quiet pair alone proves no decode.
	enum class AvpSample { Invalid,Error,Busy,Quiet };
	static constexpr AvpSample avpSample(uint32_t status,uint32_t units)
	{
		constexpr unsigned errors=av1BitstreamBound|av1MotionOverflow;
		if ((status&~(av1PipeActive|errors)) || (units&~av1ActiveUnits))
			return AvpSample::Invalid;
		if (status&errors) return AvpSample::Error;
		return ((status&av1PipeActive) || (units&av1ActiveUnits))
			? AvpSample::Busy:AvpSample::Quiet;
	}
#else
	static constexpr bool avpModel=false;
	static constexpr unsigned av1Status=0,av1UnitDone=0;
#endif
	static bool ringImage(VcsGlobals g,uint32_t va,unsigned tag,bool hcp,bool verify,bool avp=false)
	{
		if (avp && (!hcp || !avpModel)) return false;
		const auto h=g.hwsp();
		const uint32_t ring[]={
			// Preparser off, MI_FLUSH_DW with TLB + BSD invalidation,
			// VD0 AUX invalidate and register poll, preparser on.
			0x02800101,0x13044082,(h+pre)|4,0,tag,
			0,0x11020001,aux,1,0x0e01c003,0,aux,0,0,0x02800100,0,
			// No preemption producer. Branch only to the private PPGTT.
			0x04000000,0x18800101,va,0,
			0x13000002,0,0,0,
			// MI_STORE_REGISTER_MEM relative to VCS0, destinations in
			// the engine HWSP. Both values are poisoned before LOAD.
			0x12480002,avp ? av1Status:hcp ? cabac:0x800u,h+errors,0,
			0x12480002,avp ? av1UnitDone:hcp ? decode:0x868u,h+conceal,0,
			0x13004002,(h+done)|4,0,tag,
			0,0x04000001,0x02800000,0x0e40c003,0,h+0xc8,0,0,
			0x02800000,0
		};
		// The workaround tail is kept outside the normal submitted tail.
		static_assert(sizeof(ring)==tail+8);
		if (!verify) memcpy(g.ring(),ring,sizeof(ring));
		else {
			const volatile uint32_t* actual=g.ring();
			for (unsigned i=0;i<sizeof(ring)/sizeof(*ring);++i)
				if (actual[i]!=ring[i]) return false;
		}
		return true;
	}
	static bool hcpImage(VcsGlobals g,uint64_t root,unsigned tag,bool avp=false)
	{
		if (!g.valid() || !ringImage(g,0x201000,tag,true,true,avp)) return false;
		const volatile uint32_t* r=g.cpu+3*1024;
		return r[0x21]==0x11081011 && r[0x30]==vd0+0x274 && r[0x32]==vd0+0x270
			&& (uint64_t(r[0x31])<<32|r[0x33])==root;
	}
	static bool build(VcsGlobals g,uint64_t root,uint32_t va,unsigned tag,bool hcp=false,bool avp=false,
		uint32_t stamp=0)
	{
		if ((avp && (!hcp || !avpModel)) || !g.valid() || !n150_copy::validDmaPage(root) || !tag || tag>VcsTag::limit
			|| (stamp && VcsTag::id(stamp)!=tag)
			|| (root>=g.iova && root-g.iova<g.pages*4096) || va!=0x201000) return false;
		const uint32_t ctx=g.lrca(),indirect=ctx+8192;
		memset(g.cpu,0,g.pages*4096);
		ringImage(g,va,stamp ? stamp:tag,hcp,false,avp);
		for (unsigned i=0;i<12;++i) g.status()[0x40/8+i]=UINT64_MAX;
		auto* status=g.cpu+1024;
		status[done/4]=status[errors/4]=status[conceal/4]=status[pre/4]=poison;
		auto* regs=g.cpu+3*1024;
		constexpr uint32_t first[]={0x244,0x034,0x030,0x038,0x03c,0x168,0x140,0x110,
			0x1c0,0x1c4,0x1c8,0x180,0x2b4};
		constexpr uint32_t second[]={0x3a8,0x28c,0x288,0x284,0x280,0x27c,0x278,0x274,0x270};
		regs[1]=0x11081019;
		for (unsigned i=0;i<13;++i) regs[2+2*i]=vd0+first[i];
		regs[0x21]=0x11081011;
		for (unsigned i=0;i<9;++i) regs[0x22+2*i]=vd0+second[i];
		regs[0x34]=0x05000001;
		regs[3]=0x00090009;
		regs[7]=tail;
		regs[9]=g.base;
		regs[11]=1;
		regs[0x31]=uint32_t(root>>32);
		regs[0x33]=uint32_t(root);
		regs[0x61]=0x01000000;
		regs[0x13]=(ctx+12288)|5;
		regs[0x15]=indirect|2;
		regs[0x17]=0x0d<<6;
		auto* wa=g.cpu+4*1024;
		const uint32_t restore[]={
			0x14c80002,0x600,ctx+4096+0x23*4,0,0x150c0001,0x600,0x3a8,
			0x150c0001,0x600,0x3a8,0x14c80002,0x600,ctx+4096+0x75*4,0,
			0x11020001,aux,1,0x0e01c003,0,aux,0,0};
		static_assert(sizeof(restore)<=128);
		memcpy(wa,restore,sizeof(restore));
		const uint32_t predicate[]={
			0x10400002,indirect+4096-8,0,0,0x05008000,0x00800000,
			0x10400002,indirect+4096-8,0,1,0x05000000};
		memcpy(wa+512,predicate,sizeof(predicate));
		g.cpu[5*1024]=0x05000000;
		return true;
	}
};
}
#endif
