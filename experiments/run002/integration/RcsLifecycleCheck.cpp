// SPDX-License-Identifier: MIT
// Link the staged kernel archive against host services. All addresses, writes,
// fences and pixels below belong to this process. No engine is submitted.
#include <KernelExport.h>
#include "NativeRcsGgtt.h"
#include <cassert>
#include <cstdio>
#include <cstring>

#ifdef NDEBUG
#error "RcsLifecycleCheck requires assertions"
#endif

using namespace n150_copy;

namespace {
constexpr unsigned total=kRcsVmPages+kRcsGlobalPages;
constexpr GgttSpan ring{0xfffe0000,4096}, context{0xffff0000,65536};
constexpr uint64_t host=0x203000000ULL;
alignas(4096) uint64_t image[total][512];
uint64_t entries[32];
bool held,pinned,flushed,denyFlush,denyDrop,denyDelete,postWrite,outside;
unsigned maps,writes,flushes,drops,deletes,syncs,failAt;

// Sparse IOVAs. Both halves of the PPGTT root are significant, and the
// CPU physical vector must never be confused with the device vector.
uint64_t device(unsigned page)
{
	assert(page<total);
	return 0x4235001000ULL+((19*page+7)%total)*0x11000ULL;
}
unsigned slot(uint64_t at)
{
	assert(at>=ring.offset && at<0x100000000ULL && !(at&4095));
	assert(at==ring.offset || at>=context.offset);
	return unsigned((at-ring.offset)/4096);
}
bool valid(void*) { return held && pinned; }
bool read(void*,uint64_t at,uint64_t& value)
{
	assert(held && pinned);
	value=entries[slot(at)];
	return true;
}
bool write(void*,uint64_t at,uint64_t value)
{
	const unsigned i=slot(at);
	const uint64_t staged=device(i ? i+1 : 16)|1;
	assert(held && pinned);
	if (value) {
		assert(!entries[i] && value==staged);
		entries[i]=value;
		return true;
	}
	assert(entries[i]==staged);
	const bool ok=++writes!=failAt;
	if (ok || postWrite) entries[i]=0;
	return ok;
}
bool invalidate(void*)
{
	++flushes;
	for (unsigned i=0;i<32;++i)
		assert(bool(entries[i])==(!flushed && (!i || i>=16)));
	if (denyFlush) return false;
	flushed=!flushed;
	return true;
}
bool map(void*,uint64_t pa,uint64_t& address,bool writable)
{
	assert(held && pinned && pa==host+maps*4096);
	assert(writable==(maps==14 || maps==15 || maps>=17));
	address=device(maps++);
	if (outside && maps==total) address=kVaLimit;
	return true;
}
bool drop(void*)
{
	assert(held && pinned && !flushed);
	++drops;
	if (denyDrop) return false;
	held=false;
	return true;
}
bool syncPages(const DmaPage*,size_t count)
{
	assert(held && pinned && (count==1 || count==16 || count==17));
	++syncs;
	return true;
}

// Walk the generated four-level tree starting at the LRCA register image,
// without using the driver's leafEntry() or the image validator.
void walk(uint64_t root,uint64_t va,unsigned pat,unsigned expected)
{
	uint64_t address=root;
	for (int shift=39;shift>=12;shift-=9) {
		unsigned page=0;
		while (page<7 && address!=device(page)) ++page;
		assert(page<7);
		const auto pte=image[page][(va>>shift)&511];
		address=pte&~UINT64_C(4095);
		const unsigned flags=shift==12 ? (1 | (pat<<3) | (expected>=14 ? 2 : 0)) : 3;
		assert((pte&4095)==flags);
	}
	assert(address==device(expected));
}

void cycle(unsigned index,PinnedRcsMemory& memory,NativeRcsGgtt& provider)
{
	maps=writes=flushes=drops=deletes=syncs=0;
	const unsigned pat=index%4,variant=(index/4)%4;
	const uint32_t seq=0x90900000+index,nonce=0x6a100111+index;
	const DmaOwner owner{nullptr,[](void*) { assert(!held && !pinned); return held=true; },
		[](void*,uint64_t,uint64_t&) { assert(false); return false; },drop,valid,
		[](void*) { return maps==total; },map};
	const DmaRange denied{0x800000,4096};
	const CopyMemoryPolicy policy{{&denied,1,kVaLimit},{&denied,1,kVaLimit}};
	const RcsContextProfile profile{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
	if (!index) {
		// A high address is valid only inside the policy envelope. Reject the
		// final mapping at the exclusive 39-bit limit before writing any page.
		outside=true;
		memset(image,0x55,sizeof(image));
		assert(memory.stage(owner,policy,pat,variant,seq,nonce)==B_BAD_DATA);
		assert(!memory.staged() && !held && !pinned && maps==total && !writes && !flushes);
		assert(drops==1 && deletes==1);
		for (auto& page:image) for (auto word:page) assert(word==0x5555555555555555ULL);
		outside=false;
		maps=drops=deletes=0;
	}
	assert(memory.stage(owner,policy,pat,variant,seq,nonce)==B_OK && maps==total);
	assert(memory.stageContext(profile,ring,context,provider.callbacks(),syncPages));
	assert(flushed && flushes==1);
	const auto* regs=reinterpret_cast<const uint32_t*>(image[18]);
	const uint64_t root=(uint64_t(regs[0x31])<<32)|regs[0x33];
	assert(root==device(0) && regs[9]==ring.offset && regs[7]==24);
	const auto* packet=reinterpret_cast<const uint32_t*>(image[16]);
	assert(packet[1]==0x18800101 && packet[2]==0x400000 && !packet[3]);
	for (unsigned i=0;i<8;++i) walk(root,packet[2]+4096*i,pat,8+i);
	constexpr uint64_t holes[]{0x3ff000,0x408000,0x40000000,1ULL<<39,(1ULL<<48)-4096};
	for (auto va:holes) walk(root,va,pat,7);

	RcsNativeView view{1,1,1};
	image[18][0x31/2]^=1ULL<<32; // Simulate a truncated or stale upper root.
	assert(!memory.arm(view,syncPages) && !view.root && !view.batchVa && !view.contextGgtt);
	image[18][0x31/2]^=1ULL<<32;
	assert(memory.arm(view,syncPages) && view.root==root && view.contextGgtt==context.offset);
	auto* pixels=reinterpret_cast<uint32_t*>(image[14]);
	for (unsigned y=4;y<28;++y) for (unsigned x=y+1;x<28;++x) {
		unsigned u=x,v=y;
		for (unsigned r=0;r<variant;++r) {
			const auto old=u;
			u=31-v;
			v=old;
		}
		pixels[32*v+u]=kRcsColor;
	}
	const uint32_t receipt[]{seq,~seq,nonce,~nonce};
	memcpy(image[15],receipt,sizeof(receipt));
	const auto before=syncs;
	assert(memory.retire(false,true,syncPages)==RcsCheck::Pending);
	assert(memory.retire(true,false,syncPages)==RcsCheck::Pending && syncs==before);
	assert(memory.clear()==B_BUSY && !writes && held && pinned);
	assert(memory.retire(true,true,syncPages)==RcsCheck::PixelMatch);

	// Interrupt the rollback of every possible slot twice, once before the
	// store and once after. Then lose invalidation, DMA drop and area delete.
	// Retrying must never recheck the retired image via a partial mapping.
	failAt=index/2+1;
	postWrite=index%2;
	assert(memory.clear()==B_BUSY && writes==failAt && flushes==1 && !drops && !deletes);
	assert(!memory.staged() && held && pinned && flushed);
	const unsigned end=syncs,expectedWrites=17+!postWrite;
	denyFlush=true;
	assert(memory.clear()==B_BUSY && writes==expectedWrites && flushes==2);
	assert(held && pinned && flushed && !drops && !deletes);
	denyFlush=false;
	denyDrop=true;
	assert(memory.clear()==B_BUSY && !flushed && held && pinned && drops==1 && !deletes);
	denyDrop=false;
	denyDelete=true;
	assert(memory.clear()==B_BUSY && !held && pinned && drops==2 && deletes==1);
	denyDelete=false;
	assert(memory.clear()==B_OK && memory.clear()==B_OK && !held && !pinned);
	assert(syncs==end && writes==expectedWrites && flushes==3 && drops==2 && deletes==2);
	for (auto word:entries) assert(!word);
}
}

area_id create_area(const char*,void** out,unsigned,size_t bytes,unsigned,unsigned)
{
	assert(held && !pinned && bytes==sizeof(image));
	*out=image;
	pinned=true;
	return 19;
}
status_t delete_area(area_id id)
{
	assert(id==19 && pinned && !held && !flushed);
	++deletes;
	if (denyDelete) return B_BUSY;
	pinned=false;
	return B_OK;
}
int32_t get_memory_map(const void* ptr,size_t n,physical_entry* out,int32_t count)
{
	const auto offset=uintptr_t(ptr)-uintptr_t(image);
	assert(held && pinned && offset<sizeof(image) && n==4096 && count==1);
	*out={host+offset,n};
	return B_OK;
}
int main()
{
	NativeRcsGgtt ggtt({nullptr,valid,read,write,invalidate},
		{ring.offset,32*4096},{0x200000,4096},nullptr,0);
	PinnedRcsMemory memory;
	for (unsigned index=0;index<2*kRcsGlobalPages;++index) cycle(index,memory,ggtt);
	puts("PASS RCS staged host archive: 39-bit limit refusal, 34 high DMA contexts, 442 PPGTT walks, "
		"34 stale roots rejected, 17x2 interrupted restores plus flush/drop/delete retries, no GPU");
}
