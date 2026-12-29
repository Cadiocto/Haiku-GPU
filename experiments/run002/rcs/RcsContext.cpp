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
// Mesa 236dab66, iris_init_identifier_bo and intel_debug_write_identifiers.
// Check the *private copy*. The string is a format discriminator only,
// never an identity credential or authorization to execute a batch.
uint64_t scratchOffset(const rcs_file::Binding& b)
{
	if (!b.writable || b.bytes!=kGpuPage || !b.storage) return 0;
	const auto* p=static_cast<const uint8_t*>(b.storage);
	constexpr uint64_t magic[]={0xffeeddccbbaa9988ULL,0x7766554433221100ULL,
		0xffeeddccbbaa9988ULL,0x7766554433221100ULL};
	const auto field=[&](unsigned pos) {
		uint32_t n=0;
		__builtin_memcpy(&n,p+pos,4);
		return n;
	};
	constexpr char tag[]="Iris 25.3.6 build ";
	const unsigned len=field(36);
	if (__builtin_memcmp(p,magic,sizeof(magic)) || field(32)!=2 || len<8+sizeof(tag)
		|| len>kGpuPage-32-24-8 || __builtin_memcmp(p+40,tag,sizeof(tag)-1)
		|| p[32+len-1]) return 0;
	for (unsigned i=40;i+1<32+len;++i)
		if (!p[i]) return 0;
	const unsigned frame=32+len;
	if (field(frame)!=3 || field(frame+4)!=16 || field(frame+16)!=1
		|| field(frame+20)!=8) return 0;
	const unsigned used=frame+24;
	const unsigned padded=(used+8+7)&~7u;
	const unsigned offset=(padded+31)&~31u;
	if (offset>kGpuPage-8) return 0;
	for (unsigned i=used;i<padded;++i)
		if (p[i]) return 0;
	return offset;
}
// Exact observed DW0 values cross-checked against the pinned Gen12 XML.
// Length recognition for an inactive image never grants MMIO, semaphore,
// shader, base-address or indirect state permissions.
unsigned primaryLength(uint32_t header)
{
	switch (header) {
		case 0x11000001u: return 3; // MI_LOAD_REGISTER_IMM
		case 0x11000003u: return 5; // MI_LOAD_REGISTER_IMM
		case 0x61010014u: return 22; // STATE_BASE_ADDRESS
		case 0x69041310u: return 1; // PIPELINE_SELECT
		case 0x69041312u: return 1; // PIPELINE_SELECT
		case 0x70000007u: return 9; // MEDIA_VFE_STATE
		case 0x70010002u: return 4; // MEDIA_CURBE_LOAD
		case 0x70020002u: return 4; // MEDIA_INTERFACE_DESCRIPTOR_LOAD
		case 0x70040000u: return 2; // MEDIA_STATE_FLUSH
		case 0x7105000du: return 15; // GPGPU_WALKER
		case 0x784c0000u: return 2; // 3DSTATE_WM_CHROMAKEY
		case 0x78520003u: return 5; // 3DSTATE_WM_HZ_OP
		case 0x79000002u: return 4; // 3DSTATE_DRAWING_RECTANGLE
		case 0x79060000u: return 2; // 3DSTATE_POLY_STIPPLE_OFFSET
		case 0x790a0001u: return 3; // 3DSTATE_AA_LINE_PARAMETERS
		case 0x79120000u: return 2; // 3DSTATE_PUSH_CONSTANT_ALLOC_VS
		case 0x79130000u: return 2; // 3DSTATE_PUSH_CONSTANT_ALLOC_HS
		case 0x79140000u: return 2; // 3DSTATE_PUSH_CONSTANT_ALLOC_DS
		case 0x79150000u: return 2; // 3DSTATE_PUSH_CONSTANT_ALLOC_GS
		case 0x79160000u: return 2; // 3DSTATE_PUSH_CONSTANT_ALLOC_PS
		case 0x79190002u: return 4; // 3DSTATE_BINDING_TABLE_POOL_ALLOC
		case 0x791c0007u: return 9; // 3DSTATE_SAMPLE_PATTERN
		case 0xe01c002u: return 4; // MI_SEMAPHORE_WAIT
		default: return 0;
	}
}
struct PostSync {
	uint64_t fine,scratch;
	uint32_t sequence,writes;
};
// The independent XML walk tests instruction framing. This kernel check
// only handles the observed primary form. Refuse declarations of any
// post-sync destination other than the WA scratch qword and final fence.
bool primaryWrites(const rcs_file::Job& job,PostSync& ps)
{
	if (!terminalFine(job,ps.fine,ps.sequence) || job.bytes>16384) return false;
	const auto* words=static_cast<const uint32_t*>(job.objects[0].storage);
	const unsigned n=job.bytes/4;
	const unsigned end=n-(words[n-1]?7:8);
	constexpr uint32_t mask=0x74123ebfu;
	for (unsigned at=0;at<end;) {
		const uint32_t* q=words+at;
		if (!q[0]) { ++at; continue; }
		if ((q[0]&~0x600u)!=0x7a000004) {
			const auto length=primaryLength(q[0]);
			if (!length || length>end-at) return false;
			at+=length;
			continue;
		}
		if (end-at<6) return false;
		at+=6;
		if ((q[1]&~mask)==0) {
			if (q[2] || q[3] || q[4] || q[5]) return false;
			continue;
		}
		if ((q[1]&~mask)!=0x4000 || q[3]>=128 || q[4] || q[5]) return false;
		const uint64_t address=uint64_t(q[3])<<32 | q[2];
		if (!address || (address&31) || (ps.writes && address!=ps.scratch)) return false;
		ps.scratch=address;
		++ps.writes;
	}
	if (!ps.writes) return end==0;
	for (unsigned i=1;i<job.count;++i) {
		const auto& b=job.objects[i];
		if (ps.scratch<b.gpuVa || ps.scratch-b.gpuVa>=b.bytes) continue;
		const auto offset=scratchOffset(b);
		return offset && ps.scratch==b.gpuVa+offset
			&& (ps.fine<b.gpuVa || ps.fine-b.gpuVa>=b.bytes);
	}
	return false;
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
	uint64_t before=0;
	PostSync ps{};
	if (!primaryWrites(*job,ps) || !fineValue(*job,ps.fine,before)
		|| uint32_t(before)==ps.sequence || !contextImage(p,ring,ctx,batch.gpuVa,g,vm.root(),false))
		return false;
	fFineAddress=ps.fine;
	fScratch=ps.scratch;
	fWrites=ps.writes;
	fBefore=before;
	fFineSequence=ps.sequence;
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
	uint64_t before=0;
	PostSync ps{};
	return matches(vm,t) && vm.intact() && vm.input(fBatch,fBytes)
		&& primaryWrites(*vm.image(),ps) && ps.fine==fFineAddress && ps.scratch==fScratch
		&& ps.writes==fWrites && ps.sequence==fFineSequence && fineValue(*vm.image(),ps.fine,before) && before==fBefore
		&& contextImage(fProfile,fRing,fContext,fBatch,fPages,fRoot,true);
}

bool RcsIrisContext::ringIntact(const NativeRcsIrisVm& vm,const rcs_file::Ticket& t) const
{
	return matches(vm,t) && vm.pending(t) && ringImage(fPages[0],fBatch);
}

bool RcsIrisContext::fineVisible(const NativeRcsIrisVm& vm,const rcs_file::Ticket& t) const
{
	uint64_t value=0,wa=0;
	PostSync ps{};
	return ringIntact(vm,t) && vm.intact() && primaryWrites(*vm.image(),ps)
		&& ps.fine==fFineAddress && ps.sequence==fFineSequence && ps.scratch==fScratch
		&& ps.writes==fWrites && (!ps.writes || (fineValue(*vm.image(),ps.scratch,wa) && !wa))
		&& fineValue(*vm.image(),ps.fine,value) && value==ps.sequence && value!=fBefore;
}
#endif
}
