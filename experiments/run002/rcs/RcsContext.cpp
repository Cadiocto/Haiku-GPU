// SPDX-License-Identifier: MIT
// Copyright © 2014 Intel Corporation
// Native N100 adaptation Copyright (c) 2026 chevydan6
// Render register groups and WA sequence: Linux v6.6 intel_lrc.c and
// gen8_engine_cs.c, cross-checked with RcsContextImage.h at 9fc9d65 (MIT).
#include "RcsContext.h"
#ifdef N150_DESKTOP_IRIS
#include "NativeRcsIrisVm.h"
#include "RcsTriangleData.h"
#include "RcsBlendData.h"
#include "RcsDepthData.h"
#include "RcsSharedData.h"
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
// Narrow cold-state profile for the pinned Mesa initialization and the
// single-workgroup control dispatch. This is not a general command parser.
// Match decoded packets in order, never by batch size, object index or
// capture VA. No shader code or AUX translation tree is admitted here.
struct ColdBatch {
	const rcs_file::Job& job;
	const uint32_t* words;
	unsigned left;
	uint64_t scratch;
	RcsIrisResources& refs;

	template<class... Args> bool fixed(Args... args) {
		const uint32_t expected[]{uint32_t(args)...};
		const auto n=sizeof...(args);
		if (n>left || __builtin_memcmp(words,expected,sizeof(expected))) return false;
		words+=n;
		left-=n;
		return true;
	}
	bool pipe(uint32_t flags,uint32_t hdc=0) {
		const uint64_t address=flags&0x4000 ? scratch:0;
		return fixed(0x7a000004|hdc,flags,address,address>>32,0,0);
	}
	// The snapshot verified disjoint, page-aligned VA ranges and private
	// copies. Never resolve a command operand through a user mapping.
	const uint32_t* lookup(uint64_t va,uint64_t size,bool write=false,bool whole=false) const {
		if (!va || va>=kVaLimit || va%4 || !size || size>kVaLimit-va) return nullptr;
		for (unsigned i=1;i<job.count;++i) {
			const auto& b=job.objects[i];
			if (va<b.gpuVa || va+size>b.gpuVa+b.bytes || b.writable!=write) continue;
			if (whole && (va!=b.gpuVa || b.bytes!=size)) return nullptr;
			return static_cast<const uint32_t*>(b.storage)+(va-b.gpuVa)/4;
		}
		return nullptr;
	}
	// Gen120 STATE_BASE_ADDRESS on the pinned 39-bit Iris allocator.
	// Shader, surface and dynamic zones start at 0, 4 and 8 GiB.
	bool bases() {
		return fixed(0x61010014,0x41,0,0x40000,0x41,1,0x41,2,0x41,0,0x41,0,
			0xfffff001,0xfffff001,0xfffff001,0xfffff001,0x40,0,0,0x40,0,0);
	}
	bool aux() {
		if (left<5) return false;
		refs.aux=(uint64_t(words[4])<<32)|words[2];
		return !(refs.aux&32767) && refs.aux>=UINT64_C(3)<<32
			&& lookup(refs.aux,2u<<20,false,true)
			&& fixed(0x11000003,0x4200,refs.aux,0x4204,refs.aux>>32);
	}
	bool binding() {
		if (left<4) return false;
		refs.pool=(uint64_t(words[2])<<32)|(words[1]&~4095u);
		return refs.pool>=UINT64_C(1)<<32 && refs.pool<=UINT64_C(0x140000000)-0x80000
			&& lookup(refs.pool,0x80000,false,true)
			&& fixed(0x79190002,refs.pool|0x804,refs.pool>>32,0x80000);
	}
	bool media() {
		// No thread scratch, no indirect parameter buffer. Require an
		// actual stalling PIPE_CONTROL before MEDIA_VFE_STATE.
		if (!pipe(0x100000) || !fixed(0x70000007,0,0,0xdf0200,0,0x20002,0,0,0)
			|| left<8) return false;
		constexpr uint64_t dynamic=UINT64_C(2)<<32;
		refs.curbe=dynamic+words[3];
		refs.idd=dynamic+words[7];
		if ((refs.curbe|refs.idd)&63 || refs.curbe==refs.idd
			|| !fixed(0x70010002,0,64,refs.curbe)
			|| !fixed(0x70020002,0,32,refs.idd)) return false;
		const auto* params=lookup(refs.curbe,64);
		const auto* idd=lookup(refs.idd,32);
		if (!params || !idd || params[0]) return false;
		for (unsigned i=1;i<16;++i) if (params[i]!=0x5a5a5a5a) return false;
		// INTERFACE_DESCRIPTOR_DATA: no samplers, one thread, no
		// cross-thread data. Gen120 uses the 18:8 binding-table format.
		if ((idd[0]&63) || idd[1] || idd[2]!=0x100000 || idd[3]
			|| (idd[4]&~0xffe0u)!=1 || idd[5]!=0x10000 || idd[6]!=1 || idd[7]) return false;
		refs.shader=idd[0];
		const auto offset=(idd[4]&0xffe0u)<<3;
		refs.table=refs.pool+offset;
		const auto* bt=lookup(refs.table,4);
		if (!offset || !bt || (*bt&63) || *bt<0x40000000 || !lookup(refs.shader,64)) return false;
		refs.surface=(UINT64_C(1)<<32)+*bt;
		const auto* ss=lookup(refs.surface,64);
		if (!ss) return false;
		refs.buffer=ss[8]|(uint64_t(ss[9])<<32);
		if (refs.buffer<UINT64_C(3)<<32 || (refs.buffer&4095)
			|| !lookup(refs.buffer-4096,3*4096,true)) return false;
		return surface(ss) && walker();
	}
	bool surface(const uint32_t* ss) {
		// One linear RAW buffer surface, 4096 bytes. No compression,
		// clear value or auxiliary address. DW8:9 contain the SSBO VA.
		return ss[0]==0x87fd4000 && ss[1]==0x4000000 && ss[2]==0x1f007f
			&& !ss[3] && !ss[4] && !ss[5] && !ss[6] && ss[7]==0x10000
			&& !ss[10] && !ss[11] && !ss[12] && !ss[13] && !ss[14] && !ss[15];
	}
	bool walker() {
		return fixed(0x7105000d,0,0,0,0,0,0,1,0,0,1,0,1,1,0xffffffff)
			&& fixed(0x70040000,0);
	}
	bool render() {
		return pipe(0x107021) && bases() && pipe(0x104404,0x200)
			&& fixed(0x11000001,0x7008,0x04000400)
			&& fixed(0x11000001,0x20d8,0x100010)
			&& fixed(0x11000001,0x6604,0xe004e000)
			&& fixed(0x11000001,0x7010,0x40004000)
			&& fixed(0x11000001,0x7018,0x20002000)
			&& drawingState() && aux() && pipe(0x100202);
	}
	bool drawingState() {
		// Default rectangle, sample pattern, line and push constant
		// allocations emitted during the render context initialization.
		return fixed(0x79000002,0,0xffffffff,0)
			&& fixed(0x791c0007,0xc75a7599,0xb3dbad36,0x2c42816e,0x10eff408,
				0xf1bf173d,0x53d97b95,0xae2ae662,0x8844cc)
			&& fixed(0x790a0001,0,0) && fixed(0x784c0000,0)
			&& fixed(0x78520003,0,0,0,0) && fixed(0x79060000,0)
			&& fixed(0x79120000,6) && fixed(0x79130000,0x60006)
			&& fixed(0x79140000,0xc0006) && fixed(0x79150000,0x120006)
			&& fixed(0x79160000,0x180008);
	}
	bool compute() {
		// The physical RCS0 AUX base, invalidate and poll must agree.
		// Do not accept the COMPCS0 register from the original #7 pair,
		// a memory semaphore, intervening commands or a different test.
		if (!(pipe(0x103021) && pipe(0x104000) && bases() && pipe(0x100404,0x200)
			&& pipe(0x104000) && fixed(0x11000001,0x7008,0x04000400)
			&& pipe(0x100000,0x200) && fixed(0x69041312) && aux())) return false;
		// The first context switch in iris-client --require-iris also
		// flushes a compute *initializer*, before a draw or any dispatch.
		// Mesa iris_finish_batch emits ISP invalidate and CS stall here.
		// Admit no walker, program, memory wait or indirect state in it.
		if (left==12) return (job.sequence==2 || job.sequence==4) && job.count==4
			&& pipe(0x100202) && pipe(0x100020);
		return pipe(0x100000,0x200) && fixed(0x69041310) && pipe(0x100000) && binding()
			&& pipe(0x100000,0x200) && fixed(0x69041312)
			&& pipe(0x100404,0x200) && pipe(0x104000)
			&& pipe(0x40103021) && pipe(0x104000)
			&& fixed(0x11000001,0x4208,1) && fixed(0x0e01c002,0,0x4208,0)
			&& media() && pipe(0x100020) && pipe(0x100202) && pipe(0x100020);
	}
	bool check(uint64_t fence) {
		if (!lookup(fence&~UINT64_C(4095),4096,true,true) || fence<UINT64_C(3)<<32
			|| scratch<UINT64_C(3)<<32 || !pipe(0x100000,0x200)
			|| !fixed(0x69041310) || !fixed(0x11000001,0xb134,0xb0000040)) return false;
		if (left>=2 && words[0]==0x7a000004 && words[1]==0x107021) {
			if (job.slot!=0 || !render()) return false;
		} else if (job.slot!=1 || !compute()) return false;
		if (left) return false;
		for (unsigned i=1;i<job.count;++i) {
			const auto& b=job.objects[i];
			const auto contains=[&](uint64_t va) { return va>=b.gpuVa && va-b.gpuVa<b.bytes; };
			if (b.writable) {
				if (!contains(scratch) && !contains(fence) && !contains(refs.buffer)) return false;
			} else if (!contains(refs.aux) && !contains(refs.pool) && !contains(refs.curbe)
				&& !contains(refs.idd) && !contains(refs.surface) && !contains(refs.shader)) return false;
		}
		return true;
	}
};

// Mesa 236dab66a3. The independent comparison table is kernel rodata,
// never a replacement for the submitted client shader, batch or pixels.
bool allZero(const void* ptr,unsigned bytes)
{
	const auto* data=static_cast<const uint64_t*>(ptr);
	if (bytes%8) return false;
	for (unsigned i=0;i<bytes/8;++i) if (data[i]) return false;
	return true;
}

template<class Obj,class Row>
bool exactInput(const rcs_file::Binding& b,const Obj& expected,const Row* lines,
	bool isParam,unsigned other,uint32_t& value)
{
	const auto* ptr=static_cast<const uint8_t*>(b.storage);
	unsigned cursor=0;
	for (unsigned j=0;j<expected.count;++j) {
		const auto& row=lines[expected.first+j];
		if (!allZero(ptr+cursor,row.offset-cursor)) return false;
		const bool uniform=isParam && row.offset==0;
		if (uniform) {
			value=ptr[0];
			if (value!=1 && value!=other) return false;
		}
		const auto* bytes=reinterpret_cast<const uint8_t*>(row.words);
		if (__builtin_memcmp(ptr+row.offset+uniform,bytes+uniform,64-uniform)) return false;
		cursor=row.offset+64;
	}
	if (!allZero(ptr+cursor,b.bytes-cursor)) return false;
	return true;
}

unsigned y0Index(unsigned width,unsigned x,unsigned y)
{
	return 1024*((y/32)*(width/32)+x/32)+128*((x%32)/4)+4*(y%32)+x%4;
}

uint32_t layerPixel(unsigned seed,unsigned layer,unsigned x,unsigned y)
{
	const uint32_t r=uint8_t(7*seed+3*x+layer*51),g=uint8_t(13*y+5*seed+layer*73);
	const uint32_t b=uint8_t(11*x+17*y+19*seed+layer*97);
	const uint32_t a=layer ? 85*((x+y+seed)%4):255;
	return r|(g<<8)|(b<<16)|(a<<24);
}

bool sharedUpload(const rcs_file::Binding& b,unsigned seed,unsigned layer)
{
	const auto* pixels=static_cast<const uint32_t*>(b.storage);
	const unsigned w=layer ? 32:64;
	if (b.bytes<4*w*w || !allZero(pixels+w*w,b.bytes-4*w*w)) return false;
	for (unsigned y=0;y<w;++y) for (unsigned x=0;x<w;++x)
		if (pixels[y0Index(w,x,y)]!=layerPixel(seed,layer,x,y)) return false;
	return true;
}

// Serial comes from the authenticated opening and the pair number, never
// from returned pixels. The viewport stays 32x32 when the draw target grows.
struct SharedShape {
	unsigned width,height,pitch,rows;
	SharedShape(unsigned serial,bool texture)
	{
		const unsigned group=((serial-1)%16)/4;
		width=texture ? 128:group==1 ? 40:32;
		height=texture ? 128:group==2 ? 36:32;
		pitch=(width+31)&~31u;
		rows=(height+31)&~31u;
	}
};

uint32_t sharedRgba(unsigned serial,bool texture,unsigned x,unsigned y)
{
	if (!texture) {
		// Pixel centers in quarter-pixel coordinates. For the client's
		// four triples of corners the diagonal alternates between
		// X-Y=1 and X+Y=129. No center lies exactly on either edge.
		bool hit;
		switch (serial%4) {
			case 0: hit=y>=4 && x<28 && x>y; break;
			case 1: hit=x<28 && y<28 && x+y>=32; break;
			case 2: hit=x>=4 && y<28 && y>=x; break;
			default: hit=x>=4 && y>=4 && x+y<32; break;
		}
		return hit ? 0xff0000ffu|(serial<<8):0xffff0000u;
	}
	unsigned u=x/4,v=y/4;
	for (unsigned i=0;i<serial%4;++i) {
		const unsigned next=31-u;
		u=v;
		v=next;
	}
	const auto bg=layerPixel(serial,0,x/2,y/2);
	const auto fg=layerPixel(serial,1,u,v);
	const unsigned a=fg>>24;
	uint32_t expected=0xff000000u;
	for (unsigned i=0;i<24;i+=8)
		expected|=(((bg>>i&255)*(255-a)+(fg>>i&255)*a+127)/255)<<i;
	return expected;
}

// The same BO changes from writable to read-only after the producer
// has retired. Check every used pixel on both sides, plus all padding.
bool sharedPixels(const rcs_file::Binding& b,unsigned serial,bool texture,bool linear)
{
	if (!serial || serial>32 || !b.storage || uintptr_t(b.storage)%8) return false;
	const SharedShape shape(serial,texture);
	const unsigned pitch=linear ? shape.width:shape.pitch;
	const unsigned rows=linear ? shape.height:shape.rows;
	const auto* pixels=static_cast<const volatile uint32_t*>(b.storage);
	// The PBO is reused, not reallocated at resize. A shrink after
	// 40x32 leaves the clear colour from rows below the triangle through
	// pixel 1279. Bytes outside the high-water mark must stay zero.
	const unsigned used=rows*pitch;
	const unsigned high=linear && !texture && (serial-1)%16>=8 ? 40*32:used;
	if (b.bytes<4*high || !allZero(static_cast<const uint32_t*>(b.storage)+high,b.bytes-4*high))
		return false;
	for (unsigned i=used;i<high;++i)
		if (pixels[i]!=0xffff0000u) return false;
	for (unsigned y=0;y<rows;++y) for (unsigned x=0;x<pitch;++x) {
		const uint32_t expected=x<shape.width && y<shape.height
			? sharedRgba(serial,texture,x,y):0;
		if (pixels[linear ? y*pitch+x:y0Index(pitch,x,y)]!=expected) return false;
	}
	return true;
}

// Mesa 236dab66a3, storage-renew, first frame only. Derive a second
// immutable reference for the four roles at compile time. No submitted
// bytes or addresses are used to construct either reference.
struct StorageRole {
	shared_ref::Object objects[12]{};
	shared_ref::Line descriptors[5]{};
	unsigned index;
	bool valid;

	constexpr StorageRole(const shared_ref::Object (&base)[12],unsigned desc)
		: index(desc),valid(base[desc].count==(desc==5 ? 4u:5u) && !base[desc].write)
	{
		for (unsigned i=0;i<12;++i) objects[i]=base[i];
		for (unsigned j=0;valid && j<base[desc].count;++j)
			descriptors[j]=shared_ref::lines[base[desc].first+j];
		objects[desc].first=0;
	}

	// Only the address qword of a declared surface may differ. The
	// format, dimensions, pitch, tile mode, access and padding stay exact.
	constexpr void surface(unsigned bo,unsigned offset,uint64_t va,unsigned size,
		unsigned second=0)
	{
		auto& obj=objects[bo];
		unsigned found=0;
		for (auto& row:descriptors) {
			if (row.offset+32!=offset && (!second || row.offset+32!=second)) continue;
			if ((uint64_t(row.words[9])<<32 | row.words[8])!=obj.va) valid=false;
			row.words[8]=uint32_t(va);
			row.words[9]=uint32_t(va>>32);
			++found;
		}
		if (found!=(second ? 2u:1u) || obj.count || size>obj.size) valid=false;
		obj.va=va;
		obj.size=size;
	}
};

struct StorageProfile {
	StorageRole drawOut{shared_ref::drawWriter,5},drawIn{shared_ref::drawReader,6};
	StorageRole texOut{shared_ref::textureWriter,6},texIn{shared_ref::textureReader,6};

	constexpr StorageProfile()
	{
		drawOut.surface(7,160,0x7effcf4000ULL,4096,224);
		drawIn.surface(5,224,0x7effcf4000ULL,4096);
		texOut.surface(5,160,0x7effcd7000ULL,65536);
		texIn.surface(5,224,0x7effcd7000ULL,65536);
		texOut.surface(7,224,0x7effcd3000ULL,16384);
		texOut.surface(8,288,0x7effcd2000ULL,4096);
	}
};
constexpr StorageProfile separateStorage{};
static_assert(separateStorage.drawOut.valid && separateStorage.drawIn.valid
	&& separateStorage.texOut.valid && separateStorage.texIn.valid,"check shared reference");
constexpr unsigned kSeparateStorage=0x200u;

// Only the first frame in each of two fresh opens. No acceptance on
// length alone. Compare all private inputs and preserve the WA-only
// exception. The reader already contains its own retired cold prefix.
bool sharedDraw(const rcs_file::Job& job,RcsIrisResources& refs,uint64_t fine,uint64_t& scratch)
{
	using namespace shared_ref;
	const bool reader=job.sequence==5;
	if ((!reader && job.sequence!=3) || job.slot || bool(job.previousCookie)!=reader
		|| job.count!=12 || scratchOffset(job.objects[1])!=128) return false;
	// Select a candidate from the target binding. Still require every
	// object, descriptor byte and input below. The profile bit is retained
	// across setup and checked by controlStep's sharedScene equality.
	const auto matchesTarget=[&](unsigned i,const Object& o) {
		const auto& b=job.objects[i];
		return b.gpuVa==o.va && b.bytes==o.size && b.writable==o.write;
	};
	const auto& p=separateStorage;
	const bool texture=reader
		? (matchesTarget(5,textureReader[5]) || matchesTarget(5,p.texIn.objects[5]))
		:job.bytes==1624;
	const auto& role=reader ? (texture ? p.texIn:p.drawIn):(texture ? p.texOut:p.drawOut);
	const unsigned out=reader || texture ? 5:7;
	const bool separate=matchesTarget(out,role.objects[out]);
	const auto* table=separate ? role.objects:reader ? (texture ? textureReader:drawReader)
		:(texture ? textureWriter:drawWriter);
	if (fine!=table[11].va || job.bytes!=(reader ? 1704u:texture ? 1624u:2464u)) return false;
	uint32_t seed=0;
	for (unsigned i=0;i<12;++i) {
		const auto& b=job.objects[i];
		const auto& target=table[i];
		if (!b.storage || b.gpuVa!=target.va || b.bytes!=target.size
			|| b.writable!=target.write) return false;
		if (b.writable) continue;
		if (reader && i==5) {
			if (sharedPixels(b,1,texture,false)) seed=1;
			else if (sharedPixels(b,17,texture,false)) seed=17;
			else return false;
		} else if (!reader && texture && (i==7 || i==8)) {
			if (i==7) seed=sharedUpload(b,1,0) ? 1:17;
			if (!sharedUpload(b,seed,i-7)) return false;
		} else if (!exactInput(b,target,separate && i==role.index ? role.descriptors:lines,
			!reader && !texture && i==3,17,seed))
			return false;
	}
	if (!seed) return false;
	refs.aux=job.objects[10].gpuVa;
	refs.image={table[out].va,job.objects[out].handle,table[out].size};
	refs.shared=seed|(texture ? 0x100u:0u)|(separate ? kSeparateStorage:0u);
	scratch=job.objects[1].gpuVa+128;
	return true;
}

// Descriptor and result checks are separate from command admission. All
// storage must already be in the private VM snapshot. Resolve by address
// and permission: #6/#7 move image and PBO in the exec array, and resize
// changes the image itself. The owner must independently prove the object
// lifetime and the matching waits before publishing anything.
const rcs_file::Binding* sharedObject(const rcs_file::Job& job,uint64_t va,unsigned size,bool write)
{
	const rcs_file::Binding* result=nullptr;
	for (unsigned i=1;i<job.count;++i) {
		const auto& b=job.objects[i];
		if (b.gpuVa!=va) continue;
		if (result || !b.storage || uintptr_t(b.storage)%8 || !b.handle || b.bytes!=size
			|| b.writable!=write) return nullptr;
		result=&b;
	}
	return result;
}

// Carry the checked producer identity by value. A later frame may reuse
// the same image, but it does not have the same content serial.
struct SharedVersion {
	uint64_t generation;
	uint32_t vm,scene,serial;
	RcsIrisResources::Image image;
};

bool sharedDescriptor(const rcs_file::Binding& state,unsigned offset,uint64_t va,
	const SharedShape& shape,bool linear)
{
	// Mesa 236dab66a3 Gen120 RENDER_SURFACE_STATE. The PBO is a
	// four-byte RGBA element buffer, not a 2D surface with a Y pitch.
	if (state.bytes<64 || offset>state.bytes-64 || (offset&63)) return false;
	const auto* d=static_cast<const uint32_t*>(state.storage)+offset/4;
	const unsigned dims=linear ? (shape.width*shape.height/128-1)<<16 | 127u
		:((shape.height-1)<<16)|(shape.width-1);
	return d[0]==(linear ? 0x831d4000u:0x231df000u)
		&& d[1]==(linear ? 0x4000000u:0xe0000000u|shape.height/4)
		&& d[2]==dims && d[3]==(linear ? 3u:4*shape.pitch-1)
		&& !d[4] && d[5]==(linear ? 0u:0x100u) && !d[6] && d[7]==0x9770000
		&& (uint64_t(d[9])<<32|d[8])==va && allZero(d+10,24);
}

bool sharedFrameResult(const rcs_file::Job& job,const SharedVersion& v,bool done)
{
	using namespace shared_ref;
	if (!job.objects || job.count!=12 || job.slot || job.start || !job.context
		|| !v.generation || job.generation!=v.generation || !v.vm || job.vm!=v.vm
		|| job.sequence<3 || job.sequence==4 || job.sequence>35
		|| bool(job.previousCookie)!=(job.sequence>=5) || (v.scene&~0x3ffu)) return false;
	const bool reader=job.sequence>=5 && (job.sequence&1);
	const unsigned pair=job.sequence==3 ? 0:unsigned(job.sequence-4)/2;
	const unsigned first=v.scene&255;
	const bool texture=(v.scene&0x100)!=0,separate=(v.scene&kSeparateStorage)!=0;
	if ((first!=1 && first!=17) || v.serial!=first+pair || (pair && !separate)) return false;
	const auto* table=reader ? (texture ? textureReader:drawReader)
		:(texture ? textureWriter:drawWriter);
	const auto& layout=table[reader || texture ? 6:5];
	const auto* state=sharedObject(job,layout.va,layout.size,false);
	const auto* fence=sharedObject(job,table[11].va,4096,true);
	const auto* scratch=sharedObject(job,table[1].va,4096,true);
	const SharedShape shape(v.serial,texture);
	const auto& original=table[reader || texture ? 5:7];
	const auto* image=sharedObject(job,v.image.va,separate ? shape.rows*shape.pitch*4:original.size,!reader);
	if (!state || !fence || !scratch || !image || !v.image.matches(job,!reader)
		|| image==fence || image==scratch || image==state) return false;
	const unsigned descriptor=reader ? 192+256*pair:texture ? 128:192+64*pair+128*(pair/4);
	if (!sharedDescriptor(*state,descriptor,v.image.va,shape,false)) return false;
	const auto* out=image;
	if (reader) {
		out=sharedObject(job,table[7].va,table[7].size,true);
		if (!out || !sharedDescriptor(*state,64+256*pair,out->gpuVa,shape,true)
			|| !sharedPixels(*image,v.serial,texture,false)) return false;
	}
	for (unsigned i=0;i<job.count;++i) {
		const auto* b=job.objects+i;
		if (b->writable && b!=scratch && b!=fence && b!=out) return false;
	}
	const auto* signal=static_cast<const uint64_t*>(fence->storage);
	if (signal[0]!=pair+unsigned(reader)+unsigned(done) || !allZero(signal+1,4096-8)) return false;
	if (done) return sharedPixels(*out,v.serial,texture,reader);
	// The writer gets a new zeroed image after resize. The reader
	// always keeps its original PBO, including across all three resizes.
	if (!pair || (!reader && !texture && !(pair%4))) return allZero(out->storage,out->bytes);
	return sharedPixels(*out,v.serial-1,texture,reader);
}

bool sharedResult(const rcs_file::Job& job,const RcsIrisResources& refs,uint32_t& seed,bool done)
{
	// Only the first pair has full command and input validation today.
	if (job.sequence!=3 && job.sequence!=5) return false;
	if (!done) seed=refs.shared&255;
	const SharedVersion version{job.generation,job.vm,refs.shared,seed,refs.image};
	return sharedFrameResult(job,version,done);
}

template<class Obj,class Row,size_t N>
bool coldDraw(const rcs_file::Job& job,RcsIrisResources& refs,uint64_t fine,uint64_t& scratch,
	const Obj (&objects)[N],const Row* lines,unsigned param,unsigned other,uint32_t& value)
{
	static_assert(N==13 || N==14);
	if (job.sequence!=1 || job.slot || job.previousCookie || job.count!=N
		|| fine!=objects[N-1].va) return false;
	for (unsigned i=0;i<N;++i) {
		const auto& b=job.objects[i];
		const auto& expected=objects[i];
		if (!b.storage || b.gpuVa!=expected.va || b.bytes!=expected.size
			|| b.writable!=expected.write) return false;
		if (b.writable) continue;
		if (!exactInput(b,expected,lines,i==param,other,value)) return false;
	}
	// Only validated post-sync writes to the workaround BO, then one fine signal.
	if (!value || scratchOffset(job.objects[1])!=128) return false;
	refs.aux=job.objects[N-2].gpuVa;
	scratch=job.objects[1].gpuVa+128;
	return true;
}

bool renderPixels(const rcs_file::Job& job,unsigned color,bool blend,bool done)
{
	if (job.count!=14 || (color!=1 && color!=(blend ? 3u:17u))) return false;
	const auto& image=job.objects[blend?5:7];
	const auto& pack=job.objects[10];
	const auto& fence=job.objects[13];
	const auto* signal=static_cast<const uint64_t*>(fence.storage);
	if (pack.bytes!=(blend ? 65536u:4096u) || fence.bytes!=4096 ||
		image.bytes!=(blend ? 262144u:8192u)) return false;
	if (signal[0]!=unsigned(done) || !allZero(signal+1,fence.bytes-8)
		|| allZero(image.storage,image.bytes)==done) return false;
	if (!done) return allZero(pack.storage,pack.bytes);
	// The sample centers are in quarter-pixel units. The two opens
	// share the geometry and require distinct green channels.
	const auto* p=static_cast<const volatile uint8_t*>(pack.storage);
	if (blend) {
		// 128x128 output. Evaluate both rotations without using the
		// shader code or any data supplied as an expected image.
		for (unsigned y=0;y<128;++y) for (unsigned x=0;x<128;++x,p+=4) {
			const auto u=color==1 ? y/4:31-y/4;
			const auto v=color==1 ? 31-x/4:x/4;
			const auto alpha=85*((u+v+1)&3);
			const auto mix=[&](unsigned bg,unsigned fg) {
				return (bg*(255-alpha)+fg*alpha+127)/255;
			};
			if (p[0]!=mix(3*(x/2),255-4*u) || p[1]!=mix(2*(y/2),255-5*v)
				|| p[2]!=mix(64,191) || p[3]!=255) return false;
		}
		return true;
	}
	for (unsigned y=2;y<128;y+=4) for (unsigned x=2;x<128;x+=4,p+=4) {
		const bool inside=x<113 && y<112 && x+y>129;
		if (p[0]!=(inside ? 255:0) || p[1]!=(inside ? color:0)
			|| p[2]!=(inside ? 0:255) || p[3]!=255) return false;
	}
	return true;
}

// One Y0 tile per 32x32 view (Mesa ISL tiley_swiz, 128 bytes x 32 rows).
// A single 256 KiB BO holds color and depth. Its unused upper half stays zero.
// Validate the two surfaces independently of the linear glReadPixels PBO.
bool depthPixels(const rcs_file::Job& job,unsigned first,bool done)
{
	if (job.count!=depth_ref::count || (first!=1 && first!=17)) return false;
	const auto& image=job.objects[6];
	const auto& pack=job.objects[9];
	const auto& fence=job.objects[12];
	const auto* signal=static_cast<const uint64_t*>(fence.storage);
	if (image.bytes!=262144 || pack.bytes!=65536 || fence.bytes!=4096
		|| signal[0]!=unsigned(done) || !allZero(signal+1,fence.bytes-8)) return false;
	if (!done) return allZero(image.storage,image.bytes) && allZero(pack.storage,pack.bytes);
	if (!allZero(static_cast<const uint8_t*>(image.storage)+131072,131072)) return false;
	const auto* pixels=static_cast<const volatile uint32_t*>(pack.storage);
	const auto* tiled=static_cast<const volatile uint32_t*>(image.storage);
	for (unsigned y=0;y<128;++y) for (unsigned x=0;x<128;++x) {
		const unsigned view=4*(y/32)+x/32;
		const unsigned at=1024*view+128*((x%32)/4)+4*(y%32)+x%4;
		const unsigned serial=first+view;
		const unsigned cut=2+(7*serial)%29;
		const bool near=x%32<cut;
		const uint32_t rgba=(near ? 0xff0000ffu:0xffff0000u)|(serial<<8);
		if (pixels[128*y+x]!=rgba || tiled[at]!=rgba) return false;
		// Window depth = min(1/2, 1/2 + (x+1/2-cut)/128).
		// Check both integer neighbours of the exact 24-bit UNORM value.
		// The high X8 byte has no defined depth value.
		const unsigned units=near ? 129+2*(x%32)-2*cut : 128;
		const unsigned z=tiled[16384+at]&0xffffffu;
		if (z!=units*65536 && z!=units*65536-1) return false;
	}
	return true;
}

// Exact independent readback for iris-client.cpp's control dispatch.
// This is an extra condition on a fence, never a substitute for one.
// Keep it local to this one SSBO profile, including both guard pages.
bool controlWords(const rcs_file::Job& job,const RcsIrisResources& refs,uint32_t& seed,bool done,bool chainedXor)
{
	if (refs.shared) return !chainedXor && sharedResult(job,refs,seed,done);
	if (refs.depth) {
		if (chainedXor || refs.triangle || refs.blend || refs.buffer
			|| !depthPixels(job,refs.depth,done)) return false;
		if (!done) seed=refs.depth;
		return seed==refs.depth;
	}
	if (refs.triangle || refs.blend) {
		const auto param=refs.triangle ? refs.triangle:refs.blend;
		if (chainedXor || (refs.triangle && refs.blend)
			|| !renderPixels(job,param,refs.blend!=0,done)) return false;
		if (!done) seed=param;
		return seed==param;
	}
	if (!refs.buffer) return true;
	const uint64_t base=refs.buffer-kGpuPage;
	for (unsigned i=1;i<job.count;++i) {
		const auto& b=job.objects[i];
		if (!b.writable || base<b.gpuVa || base+3*kGpuPage>b.gpuVa+b.bytes) continue;
		const auto* data=static_cast<const volatile uint32_t*>(b.storage)+(base-b.gpuVa)/4;
		if (!done) seed=data[0];
		for (unsigned j=0;j<3072;++j) {
			const auto expect=(seed+j)^((done!=chainedXor) && j==1535 ? 0x9e3779b9u:0u);
			if (data[j]!=expect) return false;
		}
		return true;
	}
	return false;
}

struct PostSync {
	RcsIrisResources refs;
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
	if (!job.slot && (job.sequence==3 || job.sequence==5)) {
		if (ps.sequence!=(job.sequence==5 ? 2u:1u)
			|| !sharedDraw(job,ps.refs,ps.fine,ps.scratch)) return false;
		ps.writes=job.sequence==5 ? 6:job.bytes==1624 ? 5:6;
		return true;
	}
	if (job.sequence==1 && !job.slot && job.bytes==triangle_ref::bytes) {
		namespace tr=triangle_ref;
		static_assert(tr::bytes==3032 && tr::uniformBo==3 && !tr::uniformAt);
		if (ps.sequence!=1 || !coldDraw(job,ps.refs,ps.fine,ps.scratch,
			tr::objects,tr::lines,tr::uniformBo,17,ps.refs.triangle)) return false;
		ps.writes=8;
		return true;
	}
	if (job.sequence==1 && !job.slot && job.bytes==blend_ref::bytes) {
		namespace br=blend_ref;
		static_assert(br::bytes==2192 && br::uniformBo==4 && !br::uniformAt);
		if (ps.sequence!=1 || !coldDraw(job,ps.refs,ps.fine,ps.scratch,
			br::objects,br::lines,br::uniformBo,3,ps.refs.blend)) return false;
		ps.writes=7;
		return true;
	}
	if (job.sequence==1 && !job.slot && job.bytes==depth_ref::bytes) {
		namespace dr=depth_ref;
		static_assert(dr::bytes==3984 && dr::uniformBo==2 && !dr::uniformAt);
		if (ps.sequence!=1 || !coldDraw(job,ps.refs,ps.fine,ps.scratch,
			dr::objects,dr::lines,dr::uniformBo,17,ps.refs.depth)) return false;
		ps.writes=10;
		return true;
	}
	const unsigned n=job.bytes/4;
	const unsigned end=n-(words[n-1]?7:8);
	constexpr uint32_t mask=0x74123ebfu;
	bool control=false;
	for (unsigned at=0;at<end;) {
		const uint32_t* q=words+at;
		if (!q[0]) { ++at; continue; }
		if ((q[0]&~0x600u)!=0x7a000004) {
			const auto length=primaryLength(q[0]);
			if (!length || length>end-at) return false;
			control=true;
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
	// Fence-only and NOOP/PIPE_CONTROL-only streams have no indirect
	// state. They remain cold fixtures, never evidence of a dispatch.
	if (control) {
		if (!ColdBatch{job,words,end,ps.scratch,ps.refs}.check(ps.fine)
			|| words[end]!=0x7a000004
			|| words[end+1]!=(job.slot ? 0x104000u:0x10007021u)) return false;
	}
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
	uint32_t seed=0;
	PostSync ps{};
	if (!primaryWrites(*job,ps) || !controlWords(*job,ps.refs,seed,false,vm.chainedXor())
		|| !fineValue(*job,ps.fine,before)
		|| uint32_t(before)==ps.sequence || !contextImage(p,ring,ctx,batch.gpuVa,g,vm.root(),false))
		return false;
	fFineAddress=ps.fine;
	fScratch=ps.scratch;
	fResources=ps.refs;
	fSeed=seed;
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
	return matches(vm,t) && vm.input(fBatch,fBytes) && preimage(vm,t);
}

// The bound version is private to the queue. Do not reopen input() or
// writable() to other callers after the VM has accepted the ticket.
bool RcsIrisContext::preimage(const NativeRcsIrisVm& vm,const rcs_file::Ticket& t) const
{
	uint64_t before=0;
	uint32_t seed=0;
	PostSync ps{};
	return matches(vm,t) && vm.intact()
		&& primaryWrites(*vm.image(),ps) && ps.fine==fFineAddress && ps.scratch==fScratch
		&& ps.writes==fWrites && fResources.same(ps.refs) && ps.sequence==fFineSequence
		&& controlWords(*vm.image(),ps.refs,seed,false,vm.chainedXor()) && seed==fSeed
		&& fineValue(*vm.image(),ps.fine,before) && before==fBefore
		&& contextImage(fProfile,fRing,fContext,fBatch,fPages,fRoot,true);
}

// The logical context persists, but each submission still builds a fresh
// private image. Even an expanded repeat must pass the complete cold
// parser and prove its dependency on the last retired dispatch.
bool RcsIrisContext::controlStep(const NativeRcsIrisVm& vm,const rcs_file::Ticket& t,
	const RcsIrisStep& last,RcsIrisProgram program,RcsIrisStep& next) const
{
	if (&last==&next) return false;
	next={};
	if (!fResources.aux || !matches(vm,t) || !validatedRoute()
		|| (!fSlot && fResources.buffer)) return false;
	const uint64_t expected=fResources.shared ? (fSequence==5 ? 2:1)
		:computeSetupOnly() ? 1:fSlot ? fSequence-1:1;
	if (fFineSequence!=expected || fBefore!=expected-1) return false;
	const auto& job=*vm.image();
	const auto object=[&](uint64_t va)->const rcs_file::Binding* {
		for (unsigned i=1;i<job.count;++i) {
			const auto& b=job.objects[i];
			if (va>=b.gpuVa && va-b.gpuVa<b.bytes) return &b;
		}
		return nullptr;
	};
	const auto* aux=object(fResources.aux);
	const auto* scratch=object(fScratch);
	const auto* fine=object(fFineAddress);
	if (!aux || !scratch || !fine || aux->gpuVa!=fResources.aux || aux->bytes!=(2u<<20)
		|| aux->writable || !scratch->writable || !fine->writable || fine==scratch
		|| fine->gpuVa!=fFineAddress || fine->bytes!=kGpuPage || scratch->bytes!=kGpuPage)
		return false;
	// An evicted shared scene alternates reader, writer and reader.
	// Retain the identity of the reader's own render fence across the
	// intervening compute setup and both writer submissions.
	if (fResources.shared || last.sharedScene) {
		const bool writer=fSequence==3,setup=fSequence==4,reader=fSequence==5;
		if ((!writer && !setup && !reader) || fSlot!=unsigned(setup)
			|| program.bytes || program.size || last.sequence+1!=fSequence
			|| last.generation!=fGeneration || !last.cookie || last.cookie>=fCookie
			|| last.vm!=fVmId || last.root!=fRoot || last.aux!=fResources.aux
			|| last.auxBo!=aux->handle || last.scratch!=fScratch || last.scratchBo!=scratch->handle
			|| last.fineSequence!=1 || last.fine==fFineAddress || last.fineBo==fine->handle
			|| !last.reader || !last.readerFence || !last.readerBo
			|| (reader ? job.previousCookie!=last.cookie:bool(job.previousCookie))
			|| last.programBo || last.targetBo || last.state.buffer || fResources.buffer
			|| last.state.triangle || last.state.blend || last.state.depth) return false;
		if (setup) {
			if (!last.sharedScene || !last.sharedImage.present() || last.state.shared!=last.sharedScene
				|| !last.sharedImage.same(last.state.image)
				|| last.context!=fContextId || !computeSetupOnly() || fBytes!=360
				|| vm.expanded() || fResources.shared) return false;
		} else {
			if (!fResources.shared || !vm.independent(shared_ref::lines,sizeof(shared_ref::lines))
				|| !vm.independent(&separateStorage,sizeof(separateStorage))
				|| !vm.independent(shared_ref::drawWriter,sizeof(shared_ref::drawWriter))
				|| !vm.independent(shared_ref::textureWriter,sizeof(shared_ref::textureWriter))
				|| !vm.independent(shared_ref::drawReader,sizeof(shared_ref::drawReader))
				|| !vm.independent(shared_ref::textureReader,sizeof(shared_ref::textureReader))) return false;
			if (writer && (last.sharedScene || last.sharedImage.present() || last.context!=last.reader
				|| last.context==fContextId || vm.expanded() || last.state.shared)) return false;
			if (reader && (!vm.expanded() || last.reader!=fContextId || last.context==fContextId
				|| last.readerFence!=fFineAddress || last.readerBo!=fine->handle
				|| last.sharedScene!=fResources.shared || !last.sharedImage.same(fResources.image)))
				return false;
		}
		if (!reader && (last.readerFence==fFineAddress || last.readerBo==fine->handle))
			return false;
		const auto* entries=static_cast<const uint64_t*>(aux->storage);
		for (unsigned i=0;i<aux->bytes/8;++i) if (entries[i]) return false;
		next={fGeneration,fSequence,fCookie,fRoot,fResources.aux,fScratch,fFineAddress,
			fContextId,fVmId,aux->handle,scratch->handle,fine->handle,
			fFineSequence,0,0,fResources};
		next.readerCompute=last.readerCompute;
		next.writer=writer ? fContextId:last.writer;
		next.writerRender=writer ? RcsIrisLane{fFineAddress,fine->handle,fFineSequence}:last.writerRender;
		next.writerCompute=setup ? RcsIrisLane{fFineAddress,fine->handle,fFineSequence}:last.writerCompute;
		next.reader=last.reader;
		next.readerFence=last.readerFence;
		next.readerBo=last.readerBo;
		next.sharedScene=writer ? fResources.shared:last.sharedScene;
		next.sharedImage=writer ? fResources.image:last.sharedImage;
		next.seed=next.sharedScene&255;
		return true;
	}
	if (fResources.triangle && (fSlot || fSequence!=1 || fSeed!=fResources.triangle
		|| !vm.independent(triangle_ref::lines,sizeof(triangle_ref::lines))
		|| !vm.independent(triangle_ref::objects,sizeof(triangle_ref::objects)))) return false;
	if (fResources.blend && (fSlot || fSequence!=1 || fSeed!=fResources.blend
		|| !vm.independent(blend_ref::lines,sizeof(blend_ref::lines))
		|| !vm.independent(blend_ref::objects,sizeof(blend_ref::objects)))) return false;
	if (fResources.depth && (fSlot || fSequence!=1 || fSeed!=fResources.depth
		|| !vm.independent(depth_ref::lines,sizeof(depth_ref::lines))
		|| !vm.independent(depth_ref::objects,sizeof(depth_ref::objects)))) return false;
	if (last.state.depth && (fSequence!=2 || !computeSetupOnly()
		|| last.seed!=last.state.depth || (last.seed!=1 && last.seed!=17))) return false;
	if (last.state.blend && (fSequence!=2 || !computeSetupOnly()
		|| last.seed!=last.state.blend || (last.seed!=1 && last.seed!=3))) return false;
	if (last.state.triangle && (fSequence!=2 || !computeSetupOnly()
		|| last.seed!=last.state.triangle || (last.seed!=1 && last.seed!=17))) return false;
	uint32_t programBo=0,targetBo=0;
	if (fSlot==0) {
		if (last.sequence || last.cookie || last.generation || program.bytes || program.size)
			return false;
	} else {
		if (last.sequence!=fSequence-1 || last.generation!=fGeneration || !last.cookie
			|| last.cookie>=fCookie || last.context!=fContextId || last.vm!=fVmId
			|| last.root!=fRoot || last.aux!=fResources.aux || last.auxBo!=aux->handle
			|| last.scratch!=fScratch || last.scratchBo!=scratch->handle
			|| !last.fine || !last.fineBo) return false;
		if (fSequence==2) {
			if (last.fine==fFineAddress || last.fineBo==fine->handle || last.fineSequence!=1
				|| last.programBo || last.targetBo || last.state.buffer) return false;
		} else {
			// A repeated compute must consume its own last published fence,
			// not a reset word, the render fence or a different BO at that VA.
			auto expectedState=last.state;
			if (vm.expanded()) {
				if (job.previousCookie!=last.cookie || fSeed!=last.seed
					|| vm.chainedXor()!=last.resultXor) return false;
				expectedState.curbe=last.state.idd+64*(fSequence-2);
			}
			if (last.fine!=fFineAddress || last.fineBo!=fine->handle
				|| last.fineSequence!=fBefore || !expectedState.same(fResources)) return false;
		}
		if (computeSetupOnly()) {
			if (fSequence!=2 || fBytes!=360 || vm.expanded() || job.previousCookie
				|| program.bytes || program.size) return false;
		} else {
			const auto* code=object(fResources.shader);
			const auto* target=object(fResources.buffer);
			if (!code || !target || code->writable || !target->writable
				|| target->gpuVa+kGpuPage!=fResources.buffer || target->bytes!=4*kGpuPage
				|| code->gpuVa!=fResources.shader || code->bytes!=65536
				|| program.size!=code->bytes || !vm.independent(program.bytes,program.size))
				return false;
			programBo=code->handle;
			targetBo=target->handle;
			if (fSequence>2 && (last.programBo!=programBo || last.targetBo!=targetBo)) return false;
			uint8_t prefix=0;
			for (unsigned i=0;i<64;++i) prefix|=program.bytes[i];
			if (!prefix || __builtin_memcmp(code->storage,program.bytes,program.size)) return false;
		}
	}
	// The cold linear test never needs a compressed surface. Reject even
	// an unused mapping in the auxiliary allocation.
	const auto* entries=static_cast<const uint64_t*>(aux->storage);
	for (unsigned i=0;i<aux->bytes/8;++i) if (entries[i]) return false;
	next={fGeneration,fSequence,fCookie,fRoot,fResources.aux,fScratch,fFineAddress,
		fContextId,fVmId,aux->handle,scratch->handle,fine->handle,
		fFineSequence,programBo,targetBo,fResources};
	if (computeSetupOnly() && !last.state.triangle && !last.state.blend && !last.state.depth) {
		next.readerCompute={fFineAddress,fine->handle,fFineSequence};
		next.reader=last.context;
		next.readerBo=last.fineBo;
		next.readerFence=last.fine;
	}
	if (fResources.triangle || fResources.blend || fResources.depth) next.seed=fSeed;
	if (fResources.buffer) {
		const auto* pool=object(fResources.pool);
		const auto* dynamic=object(fResources.idd);
		const auto* surface=object(fResources.surface);
		if (!pool || !dynamic || !surface) return false;
		if (vm.expanded() && (object(fResources.curbe)!=dynamic
			|| pool->handle!=last.poolBo || dynamic->handle!=last.dynamicBo
			|| surface->handle!=last.surfaceBo)) return false;
		next.poolBo=pool->handle;
		next.dynamicBo=dynamic->handle;
		next.surfaceBo=surface->handle;
		next.seed=fSeed;
		next.resultXor=!vm.chainedXor();
	}
	return true;
}

bool RcsIrisContext::ringIntact(const NativeRcsIrisVm& vm,const rcs_file::Ticket& t) const
{
	return matches(vm,t) && vm.pending(t) && ringImage(fPages[0],fBatch);
}

bool RcsIrisContext::fineVisible(const NativeRcsIrisVm& vm,const rcs_file::Ticket& t) const
{
	uint64_t value=0,wa=0;
	uint32_t seed=fSeed;
	PostSync ps{};
	return ringIntact(vm,t) && vm.intact() && primaryWrites(*vm.image(),ps)
		&& ps.fine==fFineAddress && ps.sequence==fFineSequence && ps.scratch==fScratch
		&& ps.writes==fWrites && fResources.same(ps.refs)
		&& (!ps.writes || (fineValue(*vm.image(),ps.scratch,wa) && !wa))
		&& controlWords(*vm.image(),ps.refs,seed,true,vm.chainedXor())
		&& fineValue(*vm.image(),ps.fine,value) && value==ps.sequence && value!=fBefore;
}
#endif
}
