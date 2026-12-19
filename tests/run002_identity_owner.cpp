// SPDX-License-Identifier: MIT
#include "../experiments/run002/IdentityDmaOwner.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;

struct Fake {
	bool locked = false, ownerFree = true, trusted = true, complete = true, fenced = true;
	bool readable = true, enabled = false, releaseFails = false;
	unsigned releases = 0;
	uint64_t epoch = 12;
	DmaRange scanout[2]{{0x30000000,450*4096},{0x31000000,1800*4096}};
};
static bool retain(void* opaque, IdentityInventory& p)
{
	auto& f = *static_cast<Fake*>(opaque);
	if (!f.ownerFree || f.locked) return false;
	f.locked = true;
	p = {};
	p.dmar.units[0] = {0x100000,0,false,true,false};
	p.dmar.units[1] = {0x200000,0,true,false,false};
	p.dmar.reserved[0] = {0x10000000,0x10000};
	p.dmar.unitCount = 2;
	p.dmar.rangeCount = 1;
	p.dmar.addressBits = 39;
	p.bar0 = {0x20000000,0x1000000};
	p.bar2 = {0x40000000,0x10000000};
	p.stolen = {0x33000000,0x2000000};
	p.scanoutPages = f.scanout;
	p.scanoutCount = 2;
	p.epoch = f.epoch;
	p.segmentVerified = f.trusted;
	p.completeScanout = f.complete;
	p.translationHeld = f.fenced;
	return true;
}
static bool observe(void* opaque,uint64_t epoch,const DmarLayout& d,DrhdObservation* samples,size_t n)
{
	auto& f = *static_cast<Fake*>(opaque);
	if (!f.locked || !f.fenced || f.epoch != epoch || n != 2 || !f.readable) return false;
	for (unsigned i = 0; i < n; ++i)
		samples[i] = {d.units[i].mmio, i == 1 && f.enabled ? 0xc0000000U : 0x40000000U,true};
	return true;
}
static bool release(void* opaque,uint64_t)
{
	auto& f = *static_cast<Fake*>(opaque);
	assert(f.locked);
	if (f.releaseFails) return false;
	++f.releases;
	f.locked = false;
	return true;
}
int main()
{
	Fake f;
	IdentityDmaOwner owner({&f,retain,observe,release}), competitor({&f,retain,observe,release});
	assert(owner.acquire() == IdentityLeaseResult::Ready);
	assert(competitor.acquire() == IdentityLeaseResult::Unsupported);
	assert(!validCopyMemoryPolicy(owner.policy(11)));
	assert(validCopyMemoryPolicy(owner.policy(12)));
	auto cb = owner.callbacks();
	assert(cb.hold(cb.cookie));
	assert(!cb.hold(cb.cookie));
	assert(!owner.release() && cb.stillUsable(cb.cookie));
	uint64_t dma = 19;
	const uint64_t deny[]{0x100000,0x200000,0x10000000,0x20000000,0x40000000,0x33000000,0x30000000,0x31000000};
	for (auto bad : deny)
		assert(!cb.mapPinnedPage(cb.cookie,bad,dma) && dma == 19);
	assert(cb.mapPinnedPage(cb.cookie,0x800000,dma) && dma == 0x800000);
	f.enabled = true;
	assert(!cb.stillUsable(cb.cookie));
	f.enabled = false;
	assert(!cb.stillUsable(cb.cookie)); // Cannot heal an invalidated epoch.
	assert(!owner.release() && f.locked);
	assert(cb.drop(cb.cookie));
	f.releaseFails = true;
	assert(!owner.release() && f.locked && owner.acquire() == IdentityLeaseResult::Busy);
	f.releaseFails = false;
	assert(owner.release() && !f.locked);
	assert(owner.acquire() == IdentityLeaseResult::Stale); // epoch may not be reused
	++f.epoch;
	f.complete = false;
	assert(owner.acquire() == IdentityLeaseResult::Stale);
	f.complete = true;
	f.scanout[1].bytes -= 4096;
	assert(owner.acquire() == IdentityLeaseResult::Stale); // partial physical coverage
	f.scanout[1].bytes += 4096;
	f.trusted = false;
	assert(owner.acquire() == IdentityLeaseResult::Stale);
	f.trusted = true;
	f.fenced = false;
	assert(owner.acquire() == IdentityLeaseResult::Stale);
	f.fenced = true;
	f.readable = false;
	assert(owner.acquire() == IdentityLeaseResult::Stale);
	++f.epoch;
	f.readable = true;
	assert(owner.acquire() == IdentityLeaseResult::Ready && owner.release());
	puts("PASS: held identity epoch; segment, complete scanout, MMIO/RMRR exclusions, TES changes, conflict and teardown");
}
