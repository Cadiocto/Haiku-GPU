// SPDX-License-Identifier: MIT
// Copyright © 2014 Intel Corporation
// Native N100 adaptation Copyright (c) 2026 chevydan6
// Render register groups and WA sequence: Linux v6.6 intel_lrc.c and
// gen8_engine_cs.c, cross-checked with RcsContextImage.h at 9fc9d65 (MIT).
#include "RcsContext.h"
#ifdef N150_DESKTOP_IRIS
#include "NativeRcsIrisVm.h"
#endif
namespace n150_copy {
namespace {
bool available(const DmaPage& p)
{
	const auto at=reinterpret_cast<uintptr_t>(p.cpu);
	return at && !(at&4095) && at<=UINTPTR_MAX-4095 && validDmaPage(p.dma);
}
bool collides(const DmaPage& a,const DmaPage& b) { return a.cpu==b.cpu || a.dma==b.dma; }
template<size_t N> void regGroup(uint32_t* regs,unsigned at,uint32_t op,const uint32_t(&off)[N])
{
	regs[at]=op;
	for (unsigned i=0;i<N;++i) regs[at+1+2*i]=0x2000+off[i];
}
template<size_t N> uint32_t wordAt(const uint32_t(&src)[N],unsigned i)
{
	return i<N ? src[i] : 0;
}
// MI_BATCH_BUFFER_START uses a PPGTT virtual address. The root is a
// separate DMA address and is never derived from the softpin address.
struct RingPacket {
	uint32_t words[6];
	explicit RingPacket(uint64_t batch)
		: words{0x04000001,0x18800101,uint32_t(batch),uint32_t(batch>>32),0x04000000,0} {}
};
bool globals(const DmaPage (&g)[kRcsGlobalPages])
{
	for (unsigned i=0;i<kRcsGlobalPages;++i) {
		if (!available(g[i])) return false;
		for (unsigned j=0;j<i;++j) if (collides(g[i],g[j])) return false;
	}
	return true;
}
bool fixedPages(const DmaPage (&g)[kRcsGlobalPages],const DmaPage (&vm)[kRcsVmPages])
{
	for (unsigned i=0;i<kRcsVmPages;++i) {
		if (!available(vm[i])) return false;
		for (unsigned j=0;j<i;++j) if (collides(vm[j],vm[i])) return false;
		for (const auto& page:g) if (collides(page,vm[i])) return false;
	}
	return true;
}
bool ringImage(const DmaPage& ring,uint64_t batch)
{
	if (!available(ring) || !validDmaPage(batch)) return false;
	const auto* words=reinterpret_cast<const volatile uint32_t*>(ring.cpu);
	const RingPacket packet(batch);
	for (unsigned j=0;j<kGpuPage/4;++j)
		if (words[j]!=wordAt(packet.words,j)) return false;
	return true;
}
bool contextImage(const RcsContextProfile& p,GgttSpan ring,GgttSpan ctx,uint64_t batchVa,
	const DmaPage (&g)[kRcsGlobalPages],uint64_t root,bool verify)
{
	if (p.device!=0x46d4 || p.subsystemVendor!=0x1e50 || p.subsystemDevice!=0x8039
		|| p.revision || !p.graphics120 || !p.rcs0Primary || !p.restoreWaQualified
		|| !p.auxInvalidateQualified || !p.rpcsQualified
		|| !ggttSpan(ring) || !ggttSpan(ctx) || !ring.offset || !ctx.offset
		|| ((ring.offset|ctx.offset)&4095) || overlaps(ring,ctx) || ring.bytes!=4096
		|| ctx.bytes!=kRcsContextPages*4096 || !validDmaPage(batchVa)
		|| !validDmaPage(root) || !globals(g)) return false;
	const RingPacket packet(batchVa);
	// MI_ARB_ON_OFF enables arbitration around the private PPGTT batch.
	// The final disable and NOOP leave a qword-aligned tail.
	uint32_t regs[0xba]{};
	constexpr uint32_t first[]{0x244,0x034,0x030,0x038,0x03c,0x168,0x140,0x110,
		0x1c0,0x1c4,0x1c8,0x180,0x2b4};
	constexpr uint32_t second[]{0x3a8,0x28c,0x288,0x284,0x280,0x27c,0x278,0x274,0x270};
	constexpr uint32_t save[]{0x1b0,0x5a8,0x5ac}, topology[]{0x0c8};
	constexpr uint32_t other[]{
		0x588,0x588,0x588,0x588,0x588,0x588,0x028,0x09c,0x0c0,0x178,0x17c,
		0x358,0x170,0x150,0x154,0x158,0x41c,0x600,0x604,0x608,0x60c,0x610,
		0x614,0x618,0x61c,0x620,0x624,0x628,0x62c,0x630,0x634,0x638,0x63c,
		0x640,0x644,0x648,0x64c,0x650,0x654,0x658,0x65c,0x660,0x664,0x668,
		0x66c,0x670,0x674,0x678,0x67c,0x068,0x084};
	regGroup(regs,1,0x11081019,first);
	regGroup(regs,0x21,0x11081011,second);
	regGroup(regs,0x34,0x11081005,save);
	regGroup(regs,0x41,0x11080001,topology);
	regGroup(regs,0x51,0x11081065,other);
	regs[0xb9]=0x05000001;
	regs[3]=0x00090009;
	regs[7]=sizeof(packet.words);
	regs[9]=uint32_t(ring.offset);
	regs[11]=1;
	regs[0x31]=uint32_t(root>>32);
	regs[0x33]=uint32_t(root);
	regs[0x43]=p.rpcs; // hardware owner, never guessed from 46D1
	regs[0x61]=0x01000000;
	const uint32_t context=uint32_t(ctx.offset), indirect=context+14*4096;
	regs[0x13]=(context+15*4096)|5;
	regs[0x15]=indirect|2;
	regs[0x17]=0x0d<<6;
	const uint32_t commands[]{
		0x14c80002,0x600,context+4096+0x23*4,0,
		0x150c0001,0x600,0x3a8,0x150c0001,0x600,0x3a8,
		0x14c80002,0x600,context+4096+0xb7*4,0,0x150c0001,0x600,0x084,
		0x14c80002,0x600,context+4096+0x75*4,0,0x11020001,0x4208,1,
		0x0e01c003,0,0x4208,0,0};
	static_assert(sizeof(commands)<=128);
	const uint32_t predicate[]{0x10400002,indirect+4096-8,0,0,0x05008000,0x00800000,
		0x10400002,indirect+4096-8,0,1,0x05000000};
	// Build and verify from the same bounded image, including every
	// reserved slot. Never regenerate over unexpected contents at arm.
	for (unsigned i=0;i<kRcsGlobalPages;++i) {
		auto* data=reinterpret_cast<uint32_t*>(g[i].cpu);
		for (unsigned j=0;j<kGpuPage/4;++j) {
			uint32_t expected=0;
			if (i==0) expected=wordAt(packet.words,j);
			if (i==2) expected=wordAt(regs,j);
			if (i==15) expected=j<512 ? wordAt(commands,j) : wordAt(predicate,j-512);
			if (i==16 && !j) expected=0x05000000;
			if (!verify) data[j]=expected;
			else if (data[j]!=expected) return false;
		}
	}
	return true;
}
}

bool buildRcsContext(const RcsContextProfile& p,GgttSpan ring,GgttSpan ctx,uint64_t batchVa,
	const DmaPage (&g)[kRcsGlobalPages],const DmaPage (&vm)[kRcsVmPages])
{
	return batchVa==kRcsBase && fixedPages(g,vm) && contextImage(p,ring,ctx,batchVa,g,vm[0].dma,false);
}

bool validateRcsRing(const DmaPage& ring)
{
	return ringImage(ring,kRcsBase);
}

bool validateRcsContext(const RcsContextProfile& p,GgttSpan ring,GgttSpan ctx,
	const DmaPage (&g)[kRcsGlobalPages],const DmaPage (&vm)[kRcsVmPages])
{
	return fixedPages(g,vm) && contextImage(p,ring,ctx,kRcsBase,g,vm[0].dma,true);
}
#ifdef N150_DESKTOP_IRIS
namespace {
// Mesa 236dab66, iris_finish_batch: finish_seqno then MI_BATCH_BUFFER_END
// and optionally a single alignment word. Recognize this narrow form only.
// Earlier words and indirect buffers still require independent admission.
bool fineValue(const rcs_file::Job& job,uint64_t address,uint64_t& value)
{
	if (!address || address%8 || address>kVaLimit-8) return false;
	for (unsigned i=1;i<job.count;++i) {
		const auto& b=job.objects[i];
		if (!b.writable || address<b.gpuVa || address+8>b.gpuVa+b.bytes) continue;
		auto* data=static_cast<const volatile uint64_t*>(b.storage);
		value=data[(address-b.gpuVa)/8];
		return true;
	}
	return false;
}
bool terminalFine(const rcs_file::Job& job,uint64_t& address,uint32_t& sequence)
{
	if (job.bytes<32 || job.bytes%8 || !job.count || !job.objects
		|| job.objects[0].writable || job.bytes>job.objects[0].bytes) return false;
	const auto* words=static_cast<const uint32_t*>(job.objects[0].storage);
	unsigned n=job.bytes/4;
	if (words[n-1]==0) --n;
	if (words[n-1]!=0x05000000) return false;
	const auto* q=words+n-7;
	// Intel gen120.xml, PIPE_CONTROL. HDC flush and L3 read-only
	// invalidation live in DW0. In DW1 allow only cache and stall
	// flags alongside a direct PPGTT immediate write. In particular
	// an indexed store, LRI or protected operation is not a fence.
	constexpr uint32_t headerFlush=(1u<<9)|(1u<<10);
	constexpr uint32_t cacheAndStall=0x74123ebfu;
	if ((q[0]&~headerFlush)!=0x7a000004 || (q[1]&~cacheAndStall)!=0x4000
		|| (q[2]&7) || q[3]>=128 || !q[4] || q[5]) return false;
	address=uint64_t(q[3])<<32 | q[2];
	sequence=q[4];
	return true;
}
}

bool RcsIrisContext::stage(const RcsContextProfile& p,GgttSpan ring,GgttSpan ctx,
	const DmaPage (&g)[kRcsGlobalPages],const NativeRcsIrisVm& vm,
	const rcs_file::Ticket& ticket)
{
	const auto* job=vm.image();
	if (fVm || !job || !ticket.cookie || ticket.generation!=job->generation
		|| ticket.sequence!=job->sequence || !job->objects || !job->count
		|| !job->bytes || job->start || job->slot>1 || !vm.intact()) return false;
	const auto& batch=job->objects[0];
	if (batch.writable || !batch.storage || vm.input(batch.gpuVa,job->bytes)!=batch.storage)
		return false;
	for (const auto& page:g) {
		if (!vm.separateGlobal(page)) return false;
		const auto at=uintptr_t(page.cpu);
		const auto aliases=[&](const void* origin,size_t n) {
			const auto pos=uintptr_t(origin);
			return pos<at ? n>at-pos : pos-at<kGpuPage;
		};
		if (aliases(this,sizeof(*this)) || aliases(g,sizeof(g)) || aliases(&p,sizeof(p))
			|| aliases(&ticket,sizeof(ticket))) return false;
	}
	uint64_t address=0,before=0;
	uint32_t sequence=0;
	if (!terminalFine(*job,address,sequence) || !fineValue(*job,address,before)
		|| uint32_t(before)==sequence || !contextImage(p,ring,ctx,batch.gpuVa,g,vm.root(),false))
		return false;
	fFineAddress=address;
	fBefore=before;
	fFineSequence=sequence;
	fVm=&vm;
	fRevision=vm.revision();
	fGeneration=ticket.generation;
	fSequence=ticket.sequence;
	fCookie=ticket.cookie;
	fContextId=job->context;
	fVmId=job->vm;
	fSlot=job->slot;
	fBytes=job->bytes;
	fRoot=vm.root();
	fBatch=batch.gpuVa;
	fProfile=p;
	fRing=ring;
	fContext=ctx;
	for (unsigned i=0;i<kRcsGlobalPages;++i) fPages[i]=g[i];
	return true;
}

bool RcsIrisContext::matches(const NativeRcsIrisVm& vm,const rcs_file::Ticket& t) const
{
	const auto* job=vm.image();
	return &vm==fVm && job && fRevision==vm.revision() && fGeneration==t.generation
		&& fSequence==t.sequence && fCookie==t.cookie && job->generation==fGeneration
		&& job->sequence==fSequence && job->context==fContextId && job->vm==fVmId
		&& job->slot==fSlot && job->bytes==fBytes && job->objects && job->count
		&& fBatch==job->objects[0].gpuVa && fRoot==vm.root();
}

bool RcsIrisContext::intact(const NativeRcsIrisVm& vm,const rcs_file::Ticket& t) const
{
	uint64_t address=0,before=0;
	uint32_t sequence=0;
	return matches(vm,t) && vm.intact() && vm.input(fBatch,fBytes)
		&& terminalFine(*vm.image(),address,sequence) && address==fFineAddress
		&& sequence==fFineSequence && fineValue(*vm.image(),address,before) && before==fBefore
		&& contextImage(fProfile,fRing,fContext,fBatch,fPages,fRoot,true);
}

bool RcsIrisContext::ringIntact(const NativeRcsIrisVm& vm,const rcs_file::Ticket& t) const
{
	return matches(vm,t) && vm.pending(t) && ringImage(fPages[0],fBatch);
}

bool RcsIrisContext::fineVisible(const NativeRcsIrisVm& vm,const rcs_file::Ticket& t) const
{
	uint64_t address=0,value=0;
	uint32_t sequence=0;
	return ringIntact(vm,t) && vm.intact() && terminalFine(*vm.image(),address,sequence)
		&& address==fFineAddress && sequence==fFineSequence
		&& fineValue(*vm.image(),address,value) && value==sequence && value!=fBefore;
}
#endif
}
