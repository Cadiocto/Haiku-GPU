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
	bool area = false, lease = false, ggtt = false, liveOwner = true, done = false,
		visible = true, safeScanout = true, failReserve = false, failGgtt = false,
		failDrop = false, failDelete = false, reenter = false;
	unsigned allocations = 0, drops = 0, deletes = 0, releases = 0, writes = 0, stop = 0;
	uint64_t ticks = 0;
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
static bool hold(void*) { if (g->lease) return false; return g->lease = true; }
static bool map(void*, uint64_t pa, uint64_t& dma) { dma = pa + 0x800000; return true; }
static bool drop(void*)
{
	assert(g->lease && !g->ggtt); ++g->drops;
	if (g->failDrop) return false;
	g->lease = false; return true;
}
static Preflight inspect(void*, JobProof& p)
{
	static const bool clear[8]{true,true,true,true,true,true,true,true};
	static const DmaRange denied{0x100000, 0x200000};
	p = {{0x8086,0x46d4,0x1e50,0x8039,0,9},
		{0,UINT64_C(0x600000000000011d),0x22510,0x22514,0x22518,0x2251c,0x22550},
		{0x800000,0x8000},{0x807000,4096},nullptr,0,clear,8,&denied,1,3};
	return Preflight::Ready;
}
static uint64_t now(void*) { return ++g->ticks; }
static bool owned(void*, const BcsLease&, const BcsProfile&, const GgttPlan&) {return g->liveOwner;}
static bool visible(void*) { return g->visible; }
static bool write(void*, uint32_t, uint32_t)
{
	assert(g->ggtt && g->lease);
	return ++g->writes != g->stop;
}
static bool reserve(void*, const JobProof& p, const GgttPlan& m,
	const DmaPage (&global)[kGlobalPages], uint64_t root, RingTails tails)
{
	assert(!g->ggtt && g->area && g->lease && root == 0xc00000);
	assert(tails.normal == 152 && tails.workaround == 160);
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
	return {nullptr,inspect,{nullptr,hold,map,drop},{nullptr,now,owned,visible,write},
		reserve,release,observe,nullptr};
}
static void mockCompletion(bool stale)
{
	// Model only: never used by native code.
	memcpy(bytes + kDestinationPage * kGpuPage + kGuard,
		bytes + kSourcePage * kGpuPage + kGuard, kPayload);
	g->hwsp[0x100/4] = g->ring[29] - stale;
	g->evidence[0] = g->ring[3]; g->evidence[1] = g->ring[7];
	g->done = true;
}
int main()
{
	Check c{};
	{
		Fake f; g = &f; CopyJob job(platform()); f.job = &job; f.reenter = true;
		assert(job.prepare(47) == JobStatus::Ready);
		assert(job.submit(47,200) == JobStatus::Submitted && f.writes == 5);
		assert(job.close(47) == JobStatus::Pending);
		assert(job.prepare(99) == JobStatus::Busy && f.allocations == 1);
		assert(job.poll(c) == JobStatus::Pending);
		mockCompletion(true); assert(job.poll(c) == JobStatus::Pending);
		mockCompletion(false); f.visible = false; assert(job.poll(c) == JobStatus::Pending);
		f.visible = true; assert(job.poll(c) == JobStatus::Verified);
		assert(f.releases == 1 && f.drops == 1 && f.deletes == 1);
		assert(job.prepare(99,{true,0x91234567}) == JobStatus::Ready);
		assert(bytes[kSourcePage * kGpuPage + kGuard] == 0x67);
		assert(job.close(99) == JobStatus::Cancelled && f.allocations == 2);
	}
	for (unsigned interruption = 0; interruption < 8; ++interruption) {
		Fake f; g = &f; CopyJob job(platform());
		assert(job.prepare(47) == JobStatus::Ready);
		if (interruption < 5) f.stop = interruption + 1;
		const auto sent = job.submit(47,200);
		if (interruption < 5) assert(sent == JobStatus::Quarantine);
		else {
			assert(sent == JobStatus::Submitted);
			if (interruption == 5) f.ticks = 200;
			if (interruption == 6) f.liveOwner = false;
			if (interruption == 7) f.safeScanout = false;
			assert(job.poll(c) == JobStatus::Quarantine);
		}
		assert(job.close(47) == JobStatus::Quarantine);
		assert(job.retryCleanup() == JobStatus::Quarantine);
		assert(job.prepare(99) == JobStatus::Quarantine);
		assert(f.area && f.lease && f.ggtt && f.allocations == 1);
		assert(!(f.releases || f.drops || f.deletes));
	}
	{
		Fake f; g = &f; f.stop = 5;
		{
			CopyJob job(platform());
			assert(job.prepare(47) == JobStatus::Ready);
			assert(job.submit(47,200) == JobStatus::Quarantine);
			assert(job.close(47) == JobStatus::Quarantine);
		}
		// Even a mistaken reconstruction cannot get the mapping lease from
		// the device owner, which outlives the per-request view.
		CopyJob replacement(platform());
		assert(replacement.prepare(99) == JobStatus::StageFailed);
		assert(f.lease && f.ggtt && f.area && f.allocations == 1
			&& f.writes == 5 && !f.deletes && !f.drops && !f.releases);
	}

	{
		Fake f; g = &f; CopyJob job(platform()); f.failReserve = f.failGgtt = true;
		assert(job.prepare(47) == JobStatus::CleanupPending);
		assert(f.allocations == 1 && f.releases == 1 && !f.drops && !f.deletes);
		assert(job.prepare(99) == JobStatus::Busy);
		f.failGgtt = false; f.failDrop = true;
		assert(job.retryCleanup() == JobStatus::CleanupPending && !f.ggtt);
		assert(f.releases == 2 && f.drops == 1 && !f.deletes);
		f.failDrop = false; f.failDelete = true;
		assert(job.retryCleanup() == JobStatus::CleanupPending && !f.lease);
		assert(f.releases == 2 && f.drops == 2 && f.deletes == 1);
		f.failDelete = false;
		assert(job.retryCleanup() == JobStatus::Ready && !f.area);
		assert(f.releases == 2 && f.drops == 2 && f.deletes == 2);
	}
	{
		Fake f; g = &f; CopyJob job(platform());
		assert(job.prepare(47) == JobStatus::Ready);
		f.liveOwner = false;
		assert(job.submit(47,200) == JobStatus::CleanupPending);
		assert(!f.writes && f.area && f.lease && f.ggtt && !f.deletes);
		f.liveOwner = true;
		assert(job.retryCleanup() == JobStatus::Ready && !f.area);
	}
	puts("PASS: fixed BCS job, concurrency, closure, quarantine and cleanup counters (mock device)");
}
