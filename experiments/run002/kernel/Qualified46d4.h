// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_QUALIFIED_46D4_H
#define RENKU_RUN002_QUALIFIED_46D4_H
#include "DmarLayout.h"
#include "NativeScanout.h"

namespace n150_copy {
// Hardware layout selector, never a boolean assertion of ownership.
// ADL-N uses the ADL-P Gen12LP register map (Linux v6.16 i915_pci.c).
enum class EngineLayout : uint8_t { Unsupported, AdlNGen12Lp };
inline EngineLayout engineLayout(const NativeScanoutInfo& live)
{
	return live.pciIdentity==0x46d48086 && live.pciSubsystem==0x80391e50 && !live.revision
		? EngineLayout::AdlNGen12Lp : EngineLayout::Unsupported;
}
struct Qualified46d4 {
	uint16_t device,subsystemVendor,subsystemDevice,segment;
	uint8_t revision;
	EngineLayout layout;
	DmaRange bar0, bar2, ecam;
	GgttSpan ggttAllowed;
	// Physical DRHD bases have to match the newly parsed live DMAR table
	// in order, never merely a pair of earlier GSTS values.
	uint64_t remapper[2];
};
inline bool valid46d4(const Qualified46d4& p)
{
	constexpr uint64_t limit=UINT64_C(1)<<39;
	const auto validRange=[limit](DmaRange r) {
		return r.start && r.bytes && ((r.start|r.bytes)&4095)==0
			&& r.start<limit && r.bytes<=limit-r.start;
	};
	const auto disjoint=[](DmaRange a,DmaRange b) {
		return a.start>=b.start+b.bytes || b.start>=a.start+a.bytes;
	};
	if (p.device!=0x46d4 || p.subsystemVendor!=0x1e50 || p.subsystemDevice!=0x8039
		|| p.revision || p.segment || p.layout!=EngineLayout::AdlNGen12Lp
		|| !validRange(p.bar0) || p.bar0.bytes!=(16u<<20) || (p.bar0.start&(p.bar0.bytes-1))
		|| !validRange(p.bar2) || !validRange(p.ecam) || p.ecam.bytes!=4096
		|| !disjoint(p.bar0,p.bar2) || !disjoint(p.bar0,p.ecam) || !disjoint(p.bar2,p.ecam)
		|| !ggttSpan(p.ggttAllowed) || !p.ggttAllowed.offset
		|| ((p.ggttAllowed.offset|p.ggttAllowed.bytes)&4095) || p.ggttAllowed.bytes<7*4096
		|| p.ggttAllowed.bytes>4096*4096 || p.ggttAllowed.bytes>p.bar2.bytes
		|| p.ggttAllowed.offset>p.bar2.bytes-p.ggttAllowed.bytes
		|| p.remapper[0]==p.remapper[1]) return false;
	for (auto base:p.remapper) {
		const DmaRange r{base,4096};
		if (!validRange(r) || base<0x100000 || !disjoint(r,p.bar0)
			|| !disjoint(r,p.bar2) || !disjoint(r,p.ecam)) return false;
	}
	return true;
}
inline bool sameRange(DmaRange a,DmaRange b)
{
	return a.start==b.start && a.bytes==b.bytes;
}
inline bool actual46d4(const Qualified46d4& p,const DmarLayout& d,const NativeScanoutInfo& live)
{
	return valid46d4(p) && engineLayout(live)==p.layout && d.addressBits==39 && d.unitCount==2
		&& d.units[0].segment==0 && d.units[1].segment==0
		&& d.units[0].mmio==p.remapper[0] && d.units[1].mmio==p.remapper[1]
		&& sameRange(p.bar0,live.bar0) && sameRange(p.bar2,live.bar2)
		&& sameRange(p.ecam,live.ecam) && live.backing.pages==kScanoutPages
		&& ggttSpan(live.active) && !overlaps(p.ggttAllowed,live.active);
}
}

#endif
