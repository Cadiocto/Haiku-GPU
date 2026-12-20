// SPDX-License-Identifier: MIT
#include "../experiments/run002/kernel/Qualified46d4.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;

int main()
{
	const Qualified46d4 p{0x46d4,0x1e50,0x8039,0,0,EngineLayout::AdlNGen12Lp,
		{0x40000000,16u<<20},{0x80000000,256u<<20},{0xe0010000,4096},
		{0x04000000,0x10000},{0xfed90000,0xfed91000}};
	NativeScanoutInfo plane{};
	plane.pciIdentity=0x46d48086; plane.pciSubsystem=0x80391e50;
	plane.bar0=p.bar0; plane.bar2=p.bar2; plane.ecam=p.ecam;
	plane.active={0x200000,4800*1920};
	plane.backing.pages=kScanoutPages;
	DmarLayout d{};
	d.addressBits=39; d.unitCount=2;
	d.units[0].mmio=p.remapper[0]; d.units[1].mmio=p.remapper[1];
	assert(valid46d4(p) && actual46d4(p,d,plane)); // data validation only, not a lease
	auto bad=p; bad.device=0x46d1;
	assert(!valid46d4(bad));
	bad=p; bad.ggttAllowed={p.bar2.bytes-4096,8*4096};
	assert(!valid46d4(bad));
	bad=p; bad.ggttAllowed={plane.active.offset,8*4096};
	assert(valid46d4(bad) && !actual46d4(bad,d,plane));
	bad=p; bad.layout=EngineLayout::Unsupported;
	assert(!valid46d4(bad));
	bad=p; bad.remapper[1]=bad.ecam.start;
	assert(!valid46d4(bad));
	d.units[0].segment=1;
	assert(!actual46d4(p,d,plane));
	d.units[0].segment=0; d.units[0].mmio+=8192;
	assert(!actual46d4(p,d,plane));
	d.units[0].mmio=p.remapper[0]; ++plane.ecam.start;
	assert(!actual46d4(p,d,plane));
	puts("PASS: qualified profile validation rejects foreign device, aperture, remapper and scanout substitutions");
}
