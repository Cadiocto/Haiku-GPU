// SPDX-License-Identifier: MIT
#include "../experiments/run002/pci/PciLeaseState.h"
#include "../experiments/run002/pci/Segment0.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;
int main()
{
	const PciConfig config{0x46d48086,0x80391e50,0x03000000,6,0,0x40000004,0,
		0x80000004,0,0x340,0x9c000001,0};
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
	uint64_t base=0,size=0;
	assert(stolenAllocation(config.ggc,config.bdsmLo,config.bdsmHi,base,size)
		&& base==0x9c000000 && size==0x6000000);
	assert(!stolenAllocation(0xff00,config.bdsmLo,0,base,size)
		&& !stolenAllocation(config.ggc,config.bdsmLo,0x80,base,size));
	uint8_t mcfg[60]{};
	mcfg[0]='M'; mcfg[1]='C'; mcfg[2]='F'; mcfg[3]='G'; mcfg[4]=60; mcfg[8]=1;
	mcfg[47]=0xe0; mcfg[55]=255;
	const auto checksum=[&] {
		mcfg[9]=0;
		uint8_t sum=0;
		for (auto b:mcfg) sum+=b;
		mcfg[9]=uint8_t(0-sum);
	};
	Ecam0 ecam{};
	checksum();
	assert(segment0(mcfg,sizeof(mcfg),ecam)
		&& ecam.base==0xe0000000 && ecam.bytes==0x10000000 && ecam.config==0xe0010000);
	mcfg[52]=1; checksum();
	assert(!segment0(mcfg,sizeof(mcfg),ecam));
	mcfg[52]=0; mcfg[54]=1; checksum();
	assert(!segment0(mcfg,sizeof(mcfg),ecam));
	mcfg[54]=0; checksum(); mcfg[47]^=0x40;
	assert(!segment0(mcfg,sizeof(mcfg),ecam));
	puts("PASS: PCI config epoch, D0 validation, stale-token refusal and sticky pin on drift");
}
