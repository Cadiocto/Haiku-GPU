// SPDX-License-Identifier: MIT
#include "../experiments/run002/pci/PciLeaseState.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;
int main()
{
	const PciConfig config{0x46d48086,0x80391e50,0x03000000,6,0,0x40000004,0,
		0x80000004,0,0x40};
	PciLeaseState s;
	uint64_t a=0,b=0;
	auto changed=config;
	changed.pmcsr=3;
	assert(!s.acquire(changed,changed,a) && !s.acquire(config,changed,a) && !s.writeBlocked());
	assert(s.acquire(config,config,a) && a && s.writeBlocked());
	assert(!s.acquire(config,config,b) && !s.release(a+1));
	assert(s.check(a,config,config) && s.release(a) && !s.writeBlocked());
	assert(s.acquire(config,config,b) && b>a && !s.release(a));
	assert(!s.check(b,config,changed) && !s.check(b,config,config));
	assert(!s.release(b) && s.writeBlocked() && !s.acquire(config,config,a));
	puts("PASS: PCI config epoch, D0 validation, stale-token refusal and sticky pin on drift");
}
