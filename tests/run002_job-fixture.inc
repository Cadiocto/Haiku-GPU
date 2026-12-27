// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "../experiments/run002/CopyJob.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <thread>
using namespace n150_copy;

alignas(4096) static uint8_t bytes[kGpuPage * (kPageCount + kGlobalPages)];
struct Fake {
	bool paired = false, translated=false, sealBlocked=false, sealed=false;
	bool blt=false,nativeColorFill=false;
	BltRequest bltRequest{};
	bool area = false, lease = false, ggtt = false, liveOwner = true, done = false,
		visible = true, dmaLive = true, safeScanout = true, failReserve = false, failGgtt = false,
		failDrop = false, failDelete = false, reenter = false;
	unsigned stagedPages=0, seals=0, roPages=0;
	unsigned allocations = 0, drops = 0, deletes = 0, releases = 0, writes = 0, stop = 0;
	uint64_t ticks = 0;
	uint32_t hwTag = 0;
	uint32_t* ring = nullptr;
	uint32_t* hwsp = nullptr;
	uint32_t* evidence = nullptr;
	CopyJob* job = nullptr;
};
static Fake* g;
area_id create_area(const char*, void** p, unsigned, size_t n, unsigned, unsigned)
{
	assert(g->lease && !g->area && n == sizeof(bytes));
	g->area = true; ++g->allocations; *p = bytes; return 55;
}
status_t delete_area(area_id id)
{
	assert(id == 55 && g->area && !g->lease && !g->ggtt);
	++g->deletes;
	if (g->failDelete) return B_BUSY;
	g->area = false; return B_OK;
}
int32_t get_memory_map(const void* p, size_t n, physical_entry* entry, int32_t count)
{
	assert(g->area && g->lease && count == 1 && n == 4096);
	*entry = {0x400000 + uint64_t(static_cast<const uint8_t*>(p) - bytes), n};
	return B_OK;
}
static bool dmaUsable(void*) { return g->dmaLive && g->lease && (!g->translated || g->sealed); }
static bool hold(void*) { if (g->lease) return false; return g->lease = true; }
static bool map(void*, uint64_t pa, uint64_t& dma) { ++g->stagedPages; dma = pa + 0x800000; return true; }
static bool drop(void*)
{
	assert(g->lease && !g->ggtt); ++g->drops;
	if (g->failDrop) return false;
	g->lease = false; g->sealed=false; g->stagedPages=0; return true;
}
static Preflight inspect(void*, JobProof& p)
{
	static const bool clear[8]{true,true,true,true,true,true,true,true};
	static const DmaRange denied{0x100000, 0x200000};
	p = {{0x8086,0x46d4,0x1e50,0x8039,0,9},
		{0,UINT64_C(0x600000000000011d),0x22510,0x22514,0x22518,0x2251c,0x22550},
		{0x800000,0x8000},{0x807000,4096},nullptr,0,clear,8,{{&denied,1,UINT64_C(1)<<39},{&denied,1,UINT64_C(1)<<39}},3,g->paired||g->nativeColorFill};
	return Preflight::Ready;
}
static uint64_t now(void*) { return ++g->ticks; }
static bool owned(void*, const BcsLease&, const BcsProfile&, const GgttPlan&) {return g->liveOwner;}
static bool visible(void*) { return g->visible; }
static bool write(void*, uint32_t offset, uint32_t value)
{
	assert(g->ggtt && g->lease);
	if (offset==0x22514) g->hwTag=(value>>5)&0x7ff;
	return ++g->writes != g->stop;
}
static bool reserve(void*, const JobProof& p, const GgttPlan& m,
	const DmaPage (&global)[kGlobalPages], uint64_t root, RingTails tails)
{
	assert(!g->ggtt && g->area && g->lease && root == 0xc00000);
	assert(!g->translated || g->sealed);
	assert(tails.normal == (g->paired ? 208 : 152) && tails.workaround == (g->paired ? 216 : 160));
	assert(!overlaps(p.scanout,m.context) && !overlaps(p.scanout,m.ring)
		&& !overlaps(p.scanout,m.hwsp) && !overlaps(p.scanout,m.evidence));
	auto& f = *g;
	f.ring = reinterpret_cast<uint32_t*>(global[0].cpu);
	f.hwsp = reinterpret_cast<uint32_t*>(global[1].cpu);
	f.evidence = reinterpret_cast<uint32_t*>(global[2].cpu);
	f.ggtt = true;
	if (f.reenter) {
		std::thread t([&]{
			assert(f.job->prepare(88) == JobStatus::Busy);
			assert(f.job->close(47) == JobStatus::Busy);
		});
		t.join();
	}
	return !f.failReserve;
}
static bool release(void*)
{
	assert(g->ggtt && g->lease); ++g->releases;
	if (g->failGgtt || !g->liveOwner) return false;
	g->ggtt = false; return true;
}
static Retirement observe(void*, const JobProof&, const GgttPlan&, const BcsLifetime::Ticket&)
{
	return {g->liveOwner,g->done,g->done,true,g->safeScanout,g->done,g->visible};
}
static JobPlatform platform()
{
	return {nullptr,inspect,{nullptr,hold,map,drop,dmaUsable},{nullptr,now,owned,visible,write},
		reserve,release,observe,nullptr};
}
[[maybe_unused]] static bool mapTestAccess(void* cookie,uint64_t pa,uint64_t& dma,bool writable)
{
	const unsigned index=g->stagedPages;
	const bool expected=index<kSourcePage || index>=kSourcePage+kBacking/kGpuPage;
	assert(writable==expected);
	g->roPages+=!writable;
	return map(cookie,pa,dma);
}
[[maybe_unused]] static bool sealTestMapping(void*)
{
	assert(g->translated && g->lease && g->area && !g->ggtt && !g->sealed);
	assert(g->stagedPages==kPageCount+kGlobalPages && g->roPages==kBacking/kGpuPage);
	++g->seals;
	if (g->sealBlocked) return false;
	return g->sealed=true;
}
static void mockCompletion(bool stale, bool copy=true, bool fill=true)
{
	if (g->blt) {
		const auto& request=g->bltRequest;
		auto* source=bytes+kSourcePage*kGpuPage;
		auto* destination=bytes+kDestinationPage*kGpuPage;
		if (request.operation==uint32_t(BltOperation::Copy) && copy) {
			for (uint32_t y=0;y<request.height;++y)
				memcpy(destination+request.destinationOffset+y*request.destinationPitch,
					source+request.sourceOffset+y*request.sourcePitch,request.width*4);
		} else if (request.operation==uint32_t(BltOperation::Fill) && fill) {
			for (uint32_t y=0;y<request.height;++y)
				for (uint32_t x=0;x<request.width;++x)
					memcpy(destination+request.destinationOffset+y*request.destinationPitch+x*4,
						&request.color,4);
		}
	} else {
		// Existing pattern-only model.
		if (copy) memcpy(bytes + kDestinationPage * kGpuPage + kGuard,
			bytes + kSourcePage * kGpuPage + kGuard, g->paired ? kPairedBytes : kPayload);
		if (g->paired && fill)
			for (size_t i=0;i<kPairedBytes;++i)
				bytes[kDestinationPage*kGpuPage+kFillOffset+i]=expectedByte(0,i,{true,g->ring[32]});
	}
	g->hwsp[0x100/4] = g->ring[g->paired ? 43 : 29] - stale;
	g->evidence[0] = g->ring[3]; g->evidence[1] = g->ring[7];
	auto* words=reinterpret_cast<uint64_t*>(g->hwsp);
	words[kCsbRingOffset/8+1]=1ULL|(3ULL<<3)|(uint64_t(g->hwTag)<<15)|(0x7ffULL<<47);
	words[kCsbRingOffset/8+2]=(3ULL<<3)|(0x7ffULL<<15)|(uint64_t(g->hwTag)<<47);
	g->hwsp[kCsbTailOffset/4]=2;
	g->done = true;
}
