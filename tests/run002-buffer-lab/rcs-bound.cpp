// SPDX-License-Identifier: MIT
// Both real implementation units run together. Only OS and owner services,
// the completion evidence and the GPU's output are simulated.
#include <KernelExport.h>
#include "PinnedRcsMemory.h"
#include "BufferLabVertex.h"
#include <sys/wait.h>

// Dispatch the larger 33-page kernel allocation separately from the BOs.
#define create_area createBoArea
#define delete_area deleteBoArea
#include "reference-fixture.h"
#undef create_area
#undef delete_area

using namespace n150_copy;
using namespace reference_test;

namespace {
constexpr unsigned total=kRcsVmPages+kRcsGlobalPages;
alignas(4096) uint64_t image[total][512];
constexpr area_id imageId=1000;
constexpr uint64_t physical=0x1000000,device=0x1800000;
unsigned holds,maps,syncs;
bool pinned,held,installed,denyDrop,denySeal,revoked;
bool writeAccess[total];

bool acquire(void*)
{
	assert(!held && !pinned);
	++holds;
	maps=0;
	return held=true;
}
bool map(void*,uint64_t,uint64_t&) { assert(false); return false; }
bool mapAccess(void*,uint64_t address,uint64_t& dma,bool writable)
{
	assert(pinned && held && maps<total && address==physical+maps*kGpuPage);
	writeAccess[maps]=writable;
	dma=device+maps++*kGpuPage;
	return true;
}
bool seal(void*) { return maps==total && !denySeal; }
bool live(void*) { return held && !revoked; }
bool drop(void*)
{
	assert(held && !installed);
	if (denyDrop) return false;
	held=false;
	return true;
}
bool install(void*,GgttSpan,GgttSpan,const DmaPage (&pages)[kRcsGlobalPages])
{
	assert(!installed && held && pinned);
	for (unsigned i=0;i<kRcsGlobalPages;++i)
		assert(pages[i].cpu==image[kRcsVmPages+i]);
	return installed=true;
}
bool ggttLive(void*) { return installed; }
bool revoke(void*) { assert(installed && held); installed=false; return true; }
bool syncPages(const DmaPage*,size_t)
{
	assert(held && pinned);
	++syncs;
	return true;
}
void simulateFrame(unsigned variant,RcsBoTicket key)
{
	auto* pixels=reinterpret_cast<uint32_t*>(image[kRcsTargetPage]);
	for (unsigned y=4;y<28;++y) for (unsigned x=y+1;x<28;++x) {
		unsigned u=x,v=y;
		for (unsigned r=0;r<variant;++r) {
			const auto old=u;
			u=31-v;
			v=old;
		}
		pixels[v*32+u]=kRcsColor;
	}
	const uint32_t receipt[]{key.sequence,~key.sequence,key.nonce,~key.nonce};
	memcpy(image[kRcsReceiptPage],receipt,sizeof(receipt));
}
}

area_id create_area(const char* name,void** out,unsigned where,size_t size,unsigned lock,unsigned flags)
{
	if (strcmp(name,"N150 RCS private image")!=0)
		return createBoArea(name,out,where,size,lock,flags);
	assert(!pinned && held && where==B_ANY_KERNEL_ADDRESS && size==sizeof(image)
		&& lock==B_FULL_LOCK && flags==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
	*out=image;
	pinned=true;
	return imageId;
}
status_t delete_area(area_id id)
{
	if (id!=imageId) return deleteBoArea(id);
	assert(!held && pinned && !installed);
	pinned=false;
	return B_OK;
}
int32_t get_memory_map(const void* ptr,size_t n,physical_entry* out,int32_t count)
{
	assert(pinned && held && count==1 && n==kGpuPage);
	const auto delta=uintptr_t(ptr)-uintptr_t(image);
	assert(delta<sizeof(image) && delta%kGpuPage==0);
	*out={physical+delta,kGpuPage};
	return B_OK;
}

int main()
{
	const DmaRange denied{0x800000,4096};
	const CopyMemoryPolicy policy{{&denied,1,kVaLimit},{&denied,1,kVaLimit}};
	const DmaOwner owner{nullptr,acquire,map,drop,live,seal,mapAccess};
	const RcsGgttLease lease{nullptr,install,ggttLive,revoke};
	const RcsContextProfile profile{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
	PinnedRcsMemory memory;
	for (unsigned variant=0;variant<4;++variant) {
		RcsBoTicket key{};
		n150_buffer_cpu_vertex expected{};
		{
			Lab a,b;
			const auto bo=a.allocate();
			assert(a.write(bo,variant)==B_OK);
			const auto request=[](Lab& lab,uint32_t op,auto& arg) {
				return lab.hooks->control(lab.session,op,&arg,sizeof(arg));
			};
			n150_buffer_cpu_lease token{{N150_LAB_MAP_VERSION,0,bo,0,0,0,0,0},0};
			assert(request(a,N150_LAB_CPU_MAP,token.view)==B_OK);
			assert(request(a,N150_LAB_CPU_PUBLISH,token)==B_OK);
			expected={N150_LAB_VERTEX_VERSION,offset,bo,token.serial,{}};
			assert(request(a,N150_LAB_CPU_VERTEX,expected)==B_OK && matchesRcsVertices(expected.words,variant));
			auto invalid=expected;
			invalid.version++;
			assert(request(a,N150_LAB_CPU_VERTEX,invalid)==B_BAD_VALUE);
			assert(a.hooks->control(a.session,N150_LAB_CPU_VERTEX,&expected,sizeof(expected)-1)==B_BAD_VALUE);
			assert(request(b,N150_LAB_CPU_VERTEX,expected)==B_ENTRY_NOT_FOUND);
			key={bo,token.serial,offset,variant+7,0xa5df0001+variant};
			const RcsVertexSource source{a.session,n150_lab_copy_vertex};
			auto bind=[&](RcsBoTicket ticket) { return memory.stageBound(owner,policy,3,variant,source,ticket); };
			const unsigned before=holds;
			assert(memory.stageBound(owner,policy,3,variant,{b.session,n150_lab_copy_vertex},key)==B_BAD_DATA);
			++team;
			assert(request(a,N150_LAB_CPU_VERTEX,expected)==B_NOT_ALLOWED && bind(key)==B_BAD_DATA);
			--team;
			auto bad=key;
			bad.offset=offset+1;
			assert(bind(bad)==B_BAD_VALUE);
			bad.offset=offset+4;
			assert(bind(bad)==B_BAD_DATA);
			bad.offset=UINT32_MAX-3;
			assert(bind(bad)==B_BAD_DATA);
			bad=key;
			++bad.serial;
			assert(bind(bad)==B_BAD_DATA);
			bad=key;
			--bad.sequence;
			if (variant) assert(bind(bad)==B_BAD_VALUE);
			auto incomplete=owner;
			incomplete.mapPinnedPageAccess=nullptr;
			assert(memory.stageBound(incomplete,policy,3,variant,source,key)==B_BAD_VALUE);
			incomplete=owner;
			incomplete.seal=nullptr;
			assert(memory.stageBound(incomplete,policy,3,variant,source,key)==B_BAD_VALUE);
			assert(memory.stageBound(owner,policy,3,variant^1,source,key)==B_BAD_DATA);
			auto& readOnly=pool[0].info.protection;
			readOnly|=B_WRITE_AREA;
			assert(bind(key)==B_BAD_DATA && request(a,N150_LAB_CPU_VERTEX,expected)==B_BAD_DATA);
			readOnly&=~B_WRITE_AREA;
			assert(holds==before && !held && !pinned);
			denySeal=true;
			assert(bind(key)==B_BAD_DATA && !held && !pinned);
			denySeal=false;
			assert(bind(key)==B_OK && bind(key)==B_BUSY && maps==total && held && pinned);
			for (unsigned i=0;i<total;++i)
				assert(writeAccess[i]==(i==14 || i==15 || i>=17));
			assert(image[3][3]==leafEntry(device+11*kGpuPage,3,false));
			assert(!memcmp(image[11],expected.words,sizeof(expected.words)));
			// Producer close, overwrite and reuse cannot change the shadow.
			assert(request(a,N150_LAB_CPU_RELEASE,token)==B_OK);
			assert(request(a,N150_LAB_CPU_VERTEX,expected)==B_BAD_VALUE);
			assert(a.write(bo,variant+1)==B_OK && a.drop(bo)==B_OK);
		}
		assert(!views && !active && pinned && held && !memcmp(image[11],expected.words,sizeof(expected.words)));
		assert(memory.stageContext(profile,{0x10000,4096},{0x20000,65536},lease,syncPages));
		RcsNativeView view{1,1,1};
		assert(!memory.arm(view,syncPages) && !view.root && !view.batchVa && !view.contextGgtt);
		RcsBoTicket stale[]{key,key,key,key,key};
		++stale[0].handle;
		++stale[1].serial;
		stale[2].offset-=4;
		--stale[3].sequence;
		++stale[4].nonce;
		for (auto bad:stale) {
			view={1,1,1};
			assert(!memory.armBound(bad,view,syncPages) && !view.root && !view.batchVa && !view.contextGgtt);
		}
		assert(memory.armBound(key,view,syncPages) && view.root==device && view.batchVa==kRcsBase);
		assert(!memory.armBound(key,view,syncPages) && !view.root && !view.batchVa && !view.contextGgtt);
		auto before=syncs;
		assert(memory.retire(true,true,syncPages)==RcsCheck::BadInput);
		for (auto bad:stale)
			assert(memory.retireBound(bad,true,true,syncPages)==RcsCheck::BadInput);
		assert(memory.retireBound(key,false,true,syncPages)==RcsCheck::Pending);
		assert(memory.retireBound(key,true,false,syncPages)==RcsCheck::Pending && syncs==before);
		assert(memory.clear()==B_BUSY && installed && held && pinned);
		simulateFrame(variant,stale[3]);
		assert(memory.retireBound(key,true,true,syncPages)==RcsCheck::Pending && memory.clear()==B_BUSY);
		simulateFrame(variant,key);
		for (unsigned i=0;i<3;++i) {
			const auto child=fork();
			assert(child>=0);
			if (!child) {
				if (i==0) image[3][3]|=2;
				if (i==1) image[11][0]^=1;
				if (i==2) revoked=true;
				assert(memory.retireBound(key,true,true,syncPages)==RcsCheck::BadInput);
				assert(memory.clear()==B_BUSY && installed && held && pinned);
				_exit(0);
			}
			int status=0;
			assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0);
		}
		assert(memory.retireBound(key,true,true,syncPages)==RcsCheck::PixelMatch);
		denyDrop=true;
		assert(memory.clear()==B_BUSY && !installed && held && pinned);
		denyDrop=false;
		assert(memory.clear()==B_OK && !pinned && !held);
	}
	puts("PASS bound RCS host model: 4 BO snapshots across 4K, 33 page permissions, producer close, "
		"40 stale arm/retire tickets, 12 quarantine cases, no hardware submission");
}
