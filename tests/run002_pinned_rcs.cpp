// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "../experiments/run002/PinnedRcsMemory.h"
#include "../experiments/run002/kernel/NativeRcsGgtt.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <sys/wait.h>
#include <unistd.h>
using namespace n150_copy;

alignas(4096) static uint8_t bytes[kGpuPage*(kRcsVmPages+kRcsGlobalPages)];
static bool refs, area, blockDrop, unusable, mapped, failPublish, failRevoke;
static int failMap=-1;
static unsigned mappings;
area_id create_area(const char*,void** out,unsigned spec,size_t n,unsigned flags,unsigned protection)
{
	assert(refs && !area && spec == B_ANY_KERNEL_ADDRESS && n == sizeof(bytes)
		&& flags == B_FULL_LOCK && protection == (B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
	*out=bytes;
	area=true;
	return 17;
}
status_t delete_area(area_id id)
{
	assert(id==17 && !refs && area);
	area=false;
	return B_OK;
}
int32_t get_memory_map(const void* p,size_t bytesIn,physical_entry* entry,int32_t count)
{
	assert(refs && area && bytesIn==4096 && count==1);
	*entry={0xc00000+uint64_t(static_cast<const uint8_t*>(p)-bytes),bytesIn};
	return B_OK;
}
static bool hold(void*) { if (refs) return false; return refs=true; }
static bool map(void*,uint64_t phys,uint64_t& dma)
{
	const unsigned i=mappings++;
	dma=phys+0x1000000;
	return int(i)!=failMap;
}
static bool drop(void*) { if (blockDrop) return false; assert(!mapped); refs=false; return true; }
static bool live(void*) { return refs && !unusable; }
static bool install(void*,GgttSpan ring,GgttSpan ctx,const DmaPage (&pages)[kRcsGlobalPages],uint64_t& generation)
{
	generation=13;
	assert(ring.offset==0x10000 && ctx.offset==0x20000 && !mapped && area && refs);
	for (unsigned i=0;i<kRcsGlobalPages;++i)
		assert(pages[i].cpu==reinterpret_cast<uint64_t*>(bytes)+(kRcsVmPages+i)*512);
	mapped=true; // exercise failed install that did retain some GPU backing
	return !failPublish;
}
static bool gttLive(void*,uint64_t generation) { assert(generation==13); return mapped; }
static bool revoke(void*,uint64_t generation)
{
	assert(generation==13);
	assert(refs);
	if (failRevoke) return false;
	mapped=false;
	return true;
}
static bool sync(const DmaPage* pages,size_t count)
{
	assert(count==1 || count==kRcsVmPages || count==kRcsGlobalPages);
	assert(reinterpret_cast<const uint8_t*>(pages[0].cpu)==bytes
		+(count!=kRcsVmPages ? kRcsVmPages*kGpuPage : 0));
	return refs && area;
}

// CPU-only reference. Rotate the first triangle about the 32x32 center.
static void simulateResult(unsigned variant,uint32_t sequence,uint32_t nonce)
{
	auto* pixels=reinterpret_cast<uint32_t*>(bytes+kRcsTargetPage*kGpuPage);
	for (unsigned y=4;y<28;++y) for (unsigned x=y+1;x<28;++x) {
		unsigned u=x,v=y;
		for (unsigned r=0;r<variant;++r) {
			const auto old=u;
			u=31-v;
			v=old;
		}
		pixels[v*32+u]=kRcsColor;
	}
	const uint32_t receipt[]{sequence,~sequence,nonce,~nonce};
	memcpy(bytes+kRcsReceiptPage*kGpuPage,receipt,sizeof(receipt));
}

int main()
{
	const DmaOwner owner{nullptr,hold,map,drop,live};
	const DmaRange foreign{0x600000,4096};
	const CopyMemoryPolicy policy{{&foreign,1,kVaLimit},{&foreign,1,kVaLimit}};
	PinnedRcsMemory memory;
	const RcsGgttLease lease{nullptr,install,gttLive,revoke};
	const RcsContextProfile ctx{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
	const GgttSpan ring{0x10000,4096}, context{0x20000,65536};
	for (unsigned variant=0;variant<4;++variant) {
		mappings=0;
		assert(memory.stage(owner,policy,3,variant,23,0xf1023b45)==B_OK && memory.staged());
		assert(refs && area && mappings==kRcsVmPages+kRcsGlobalPages);
		const auto* output=reinterpret_cast<const uint32_t*>(bytes+14*kGpuPage);
		for (unsigned p=0;p<1024;++p) assert(output[p]==kRcsPoison);
		const auto* batch=reinterpret_cast<const uint32_t*>(bytes+8*kGpuPage);
		const auto* marker=reinterpret_cast<const uint32_t*>(bytes+15*kGpuPage);
		assert(batch[7]==0 && batch[8]==0x11000001 && batch[9]==0xb134
			&& batch[10]==0xb0000040);
		assert(batch[319]==0x407008 && batch[321]==0xf1023b45 && batch[325]==0x407000
			&& batch[327]==23 && batch[329]==0x05000000 && !batch[330]);
		assert(checkRcsProof(output,marker,variant,23,0xf1023b45,false,false)==RcsCheck::Pending);
		uint32_t withReceipt[]{23,~23U,0xf1023b45,~0xf1023b45U};
		assert(checkRcsProof(output,withReceipt,variant,23,0xf1023b45,true,false)==RcsCheck::Pending);
		assert(checkRcsProof(output,withReceipt,variant,23,0xf1023b45,true,true)==RcsCheck::PixelMismatch);
		withReceipt[1]^=1;
		assert(checkRcsProof(output,withReceipt,variant,23,0xf1023b45,true,true)==RcsCheck::Pending);
		assert(memory.stage(owner,policy,3,variant,23,0xf1023b45)==B_BUSY);
		RcsNativeView view{};
		assert(!memory.arm(view,sync));
		assert(memory.stageContext(ctx,ring,context,lease,sync));
		// Flip one word on every pinned page after staging, including
		// scratch and hole entries. Rejection must leave the image intact.
		const auto rejectFlip=[&](unsigned page,unsigned word,uint32_t mask) {
			auto& value=reinterpret_cast<uint32_t*>(bytes+page*kGpuPage)[word];
			const uint32_t saved=value;
			value^=mask;
			assert(!memory.arm(view,sync) && !view.root && !view.batchVa && !view.contextGgtt);
			assert(value==(saved^mask));
			value=saved;
		};
		for (unsigned i=0;i<kRcsVmPages+kRcsGlobalPages;++i) rejectFlip(i,1023,1);
		rejectFlip(3,0,2); // writable batch PTE
		rejectFlip(3,12,2); // read-only target PTE
		rejectFlip(8,7,0x11000001); // former LRI position, missing MI_NOOP
		rejectFlip(8,8,1); // LRI length
		rejectFlip(8,9,4); // L3ALLOC register offset
		rejectFlip(8,10,2); // L3 allocation
		rejectFlip(8,318,1u<<24); // post-sync redirected to GGTT
		rejectFlip(8,321,1); // stale nonce
		rejectFlip(8,325,8); // wrong receipt address
		rejectFlip(8,327,1); // stale sequence
		rejectFlip(11,0,1); // vertex
		rejectFlip(15,0,1); // non-empty receipt
		rejectFlip(16,2,4096); // ring batch address
		rejectFlip(18,0x33,4096); // context root
		rejectFlip(31,512,1); // workaround predicate
		assert(!memory.arm(view,nullptr) && memory.arm(view,sync)
			&& view.batchVa==kRcsBase && view.root==0x1c00000 && view.contextGgtt==context.offset);
		assert(memory.retire(false,true,sync)==RcsCheck::Pending && memory.clear()==B_BUSY);
		assert(memory.retire(true,true,sync)==RcsCheck::Pending && memory.clear()==B_BUSY);
		withReceipt[1]^=1;
		memcpy(bytes+kRcsReceiptPage*kGpuPage,withReceipt,sizeof(withReceipt));
		assert(memory.retire(true,true,sync)==RcsCheck::PixelMismatch);
		assert(memory.clear()==B_OK && !memory.staged() && !refs && !area);

		// New generation with the same backing, stale marker and correct
		// output. Only a fresh marker plus ordered, idle completion suffices.
		assert(memory.stage(owner,policy,variant,variant,24,0xf1023b46)==B_OK);
		assert(memory.stageContext(ctx,ring,context,lease,sync) && memory.arm(view,sync));
		assert(!memory.arm(view,sync) && !view.root && !view.batchVa && !view.contextGgtt);
		simulateResult(variant,23,0xf1023b45);
		assert(memory.retire(true,true,sync)==RcsCheck::Pending && memory.clear()==B_BUSY);
		simulateResult(variant,24,0xf1023b46);
		assert(memory.retire(true,false,sync)==RcsCheck::Pending && memory.clear()==B_BUSY);
		assert(memory.retire(true,true,sync)==RcsCheck::PixelMatch);
		assert(memory.retire(true,true,sync)==RcsCheck::BadInput);
		assert(memory.clear()==B_OK && !area && !mapped && !refs);
	}
	for (unsigned i=0;i<kRcsVmPages+kRcsGlobalPages;++i) {
		failMap=i;
		mappings=0;
		memset(bytes,0x33,sizeof(bytes));
		assert(memory.stage(owner,policy,3,0,23,0xf1023b45)==B_BAD_DATA && !memory.staged());
		for (auto b:bytes) assert(b==0x33);
		assert(!area && !refs);
	}
	failMap=-1;
	assert(memory.stage(owner,policy,3,0,23,0xf1023b45)==B_OK);
	failPublish=true;
	assert(!memory.stageContext(ctx,ring,context,lease,sync) && mapped);
	RcsNativeView rejected{};
	assert(!memory.arm(rejected,sync));
	failRevoke=true;
	assert(memory.clear()==B_BUSY && area && refs);
	failRevoke=false;
	assert(memory.clear()==B_OK && !mapped && !refs && !area);
	// Exercise the real GGTT transaction with an emulated PTE aperture.
	struct PageTable {
		uint64_t ptes[32]{};
		unsigned flush=0, writes=0, failAt=0, nested=0;
		PinnedRcsMemory* holder=nullptr;
		unsigned guarded=0;
		const RcsGgttLease* lease=nullptr;
		uint64_t active=0;
	} table;
	const GgttSpan allowed{0x10000,32*kGpuPage}, protectedPlane{0x90000,kGpuPage};
	const GgttIo io{&table,[](void*) { return refs && area; },
		[](void* c,uint64_t off,uint64_t& v) {
			if (off<0x10000 || off>=0x30000 || (off&4095)) return false;
			v=static_cast<PageTable*>(c)->ptes[(off-0x10000)/4096]; return true;
		},[](void* c,uint64_t off,uint64_t v) {
			if (off<0x10000 || off>=0x30000 || (off&4095)) return false;
			auto& t=*static_cast<PageTable*>(c);
			if (t.lease && t.active) {
				// Trying to re-enter during an uncertain restore cannot
				// touch an in-flight transaction, even with its own token.
				++t.nested;
				assert(!t.lease->live(t.lease->cookie,t.active));
				assert(!t.lease->revoke(t.lease->cookie,t.active));
			}
			t.ptes[(off-0x10000)/4096]=v;
			// On the very first write the GGTT generation has not reached
			// PinnedRcsMemory yet. The pages must stay pinned all the same.
			if (t.holder) {
				assert(t.holder->clear()==B_BUSY && area && refs);
				++t.guarded;
			}
			return ++t.writes!=t.failAt;
		},[](void* c) { ++static_cast<PageTable*>(c)->flush; return true; }};
	NativeRcsGgtt gtt(io,allowed,protectedPlane,nullptr,0);
	table.holder=&memory;
	assert(memory.stage(owner,policy,3,0,23,0xf1023b45)==B_OK);
	assert(memory.stageContext(ctx,ring,context,gtt.callbacks(),sync));
	assert(table.ptes[0]==0x1c10001 && table.ptes[16]==0x1c11001 && table.flush==1);
	DmaPage other[kRcsGlobalPages];
	for (unsigned i=0;i<kRcsGlobalPages;++i)
		other[i]={reinterpret_cast<uint64_t*>(bytes+i*kGpuPage),0x3100000+i*kGpuPage};
	const auto second=gtt.callbacks();
	uint64_t denied=99;
	assert(!second.install(second.cookie,ring,context,other,denied) && !denied);
	assert(!second.revoke(second.cookie,denied) && !second.live(second.cookie,denied));
	assert(table.ptes[0]==0x1c10001 && table.ptes[16]==0x1c11001 && table.flush==1);
	assert(memory.clear()==B_OK && table.flush==2); // before arm: exact rollback
	for (auto value:table.ptes) assert(value==0);

	// Keep the first arm pending across another failed installation.
	assert(memory.stage(owner,policy,3,0,26,0xf1023b48)==B_OK);
	assert(memory.stageContext(ctx,ring,context,gtt.callbacks(),sync) && memory.arm(rejected,sync));
	assert(!second.install(second.cookie,ring,context,other,denied) && !denied);
	assert(!second.revoke(second.cookie,denied) && memory.clear()==B_BUSY);
	assert(table.flush==3 && table.ptes[0]==0x1c10001 && table.ptes[16]==0x1c11001);
	simulateResult(0,26,0xf1023b48);
	assert(memory.retire(true,true,sync)==RcsCheck::PixelMatch);
	assert(memory.clear()==B_OK && table.flush==4);
	assert(table.guarded==4*kRcsGlobalPages && !area && !refs);
	for (auto value:table.ptes) assert(value==0);

	// Lose the post acknowledgment of both a PTE and its first restore.
	// Keep the same pins until the owner verifies the entire rollback.
	for (unsigned i=1;i<=kRcsGlobalPages;++i) {
		assert(memory.stage(owner,policy,3,0,26+i,0xf1023b48+i)==B_OK);
		table.failAt=table.writes+i;
		assert(!memory.stageContext(ctx,ring,context,gtt.callbacks(),sync));
		assert(table.ptes[0]==0x1c10001 && area && refs && !memory.arm(rejected,sync));
		table.failAt=table.writes+1;
		assert(memory.clear()==B_BUSY && area && refs && !memory.staged());
		assert(memory.clear()==B_OK && !area && !refs && table.flush==4+i);
		for (auto value:table.ptes) assert(value==0);
	}
	assert(table.guarded==4*kRcsGlobalPages+kRcsGlobalPages*(kRcsGlobalPages+1));
	printf("PASS TL13 RCS: %u nested unpins rejected through 17 partial install/restore pairs\n",
		table.guarded);
	table.holder=nullptr;

	// Reuse the same 17 slots after each possible failed PTE posting.
	// Keep the actual pages pinned throughout the direct callback tests.
	assert(memory.stage(owner,policy,3,0,27,0xf1023b49)==B_OK);
	for (unsigned i=0;i<kRcsGlobalPages;++i)
		other[i]={reinterpret_cast<uint64_t*>(bytes)+(kRcsVmPages+i)*512,0x1c10000+i*kGpuPage};
	uint64_t old=0;
	table.lease=&second;
	for (unsigned i=1;i<=kRcsGlobalPages;++i) {
		uint64_t serial=0;
		table.failAt=table.writes+i;
		assert(!second.install(second.cookie,ring,context,other,serial) && serial>old);
		assert(!second.live(second.cookie,serial));
		assert(!second.revoke(second.cookie,old));
		assert(!second.install(second.cookie,ring,context,other,denied) && !denied);
		assert(!second.revoke(second.cookie,denied));
		assert(table.ptes[0]==0x1c10001);
		table.active=serial;
		assert(second.revoke(second.cookie,serial));
		table.active=0;
		for (auto value:table.ptes) assert(value==0);
		old=serial;
		assert(second.install(second.cookie,ring,context,other,serial) && serial>old);
		assert(second.live(second.cookie,serial) && !second.live(second.cookie,old));
		assert(!second.revoke(second.cookie,old) && table.ptes[0]==0x1c10001);
		table.active=serial;
		table.failAt=table.writes+i;
		assert(!second.revoke(second.cookie,serial));
		assert(!second.install(second.cookie,ring,context,other,denied) && !denied);
		assert(second.revoke(second.cookie,serial) && !second.revoke(second.cookie,serial));
		table.active=0;
		for (auto value:table.ptes) assert(value==0);
		old=serial;
	}
	assert(table.nested==153+289 && memory.clear()==B_OK);
	puts("PASS TL13 RCS GGTT: competing owner before/after arm, 17 failed installs, "
		"17 failed restores, stale generations and 442 nested callbacks");
	unusable=true;
	blockDrop=true;
	assert(memory.stage(owner,policy,3,0,23,0xf1023b45)==B_BUSY && !memory.staged() && area && refs);
	assert(memory.stage(owner,policy,3,0,23,0xf1023b45)==B_BUSY && area && refs);
	blockDrop=false;
	assert(memory.clear()==B_OK && !area && !refs);
	// Even a complete synthetic frame and fresh fence cannot override
	// unexpected writes outside the post-sync receipt.
	unusable=false;
	failPublish=false;
	assert(memory.stage(owner,policy,0,0,25,0xf1023b47)==B_OK);
	assert(memory.stageContext(ctx,ring,context,lease,sync) && memory.arm(rejected,sync));
	simulateResult(0,25,0xf1023b47);
	// Isolate each destructive case. A quarantined fixture must never be
	// cleaned up and recycled for the next page by the driver.
	for (unsigned i=0;i<kRcsTargetPage+2;++i) {
		const pid_t child=fork();
		assert(child>=0);
		if (!child) {
			const unsigned offset=i<kRcsTargetPage ? i*kGpuPage+(i==3 ? 0 : kGpuPage-1)
				: kRcsVmPages*kGpuPage+(i==kRcsTargetPage ? 8 : kGpuPage-1);
			auto& byte=bytes[offset];
			byte^=2;
			assert(memory.retire(true,true,sync)==RcsCheck::BadInput);
			byte^=2;
			assert(memory.retire(true,true,sync)==RcsCheck::BadInput);
			assert(memory.clear()==B_BUSY && area && refs && mapped);
			_exit(0);
		}
		int result=0;
		assert(waitpid(child,&result,0)==child && WIFEXITED(result) && WEXITSTATUS(result)==0);
	}
	bytes[kRcsReceiptPage*kGpuPage+16]=1;
	assert(memory.retire(true,true,sync)==RcsCheck::BadInput);
	bytes[kRcsReceiptPage*kGpuPage+16]=0;
	assert(memory.retire(true,true,sync)==RcsCheck::BadInput);
	assert(memory.clear()==B_BUSY && area && refs && mapped);
	puts("PASS: RCS host fixture, 33-page preflight, 14 fixed pages and GGTT ring after retirement, four synthetic frames, stale fences, rollback and quarantine, no shader execution");
}
