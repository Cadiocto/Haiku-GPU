// SPDX-License-Identifier: MIT
#include "../experiments/run002/BcsCsb.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;
int main()
{
	alignas(4096) uint64_t page[512]{};
	const BcsLifetime::Ticket t{110,110,27};
	const auto activate=1ULL|(3ULL<<3)|(27ULL<<15)|(0x7ffULL<<47);
	const auto away=(3ULL<<3)|(0x7ffULL<<15)|(27ULL<<47);
	auto* p=reinterpret_cast<uint32_t*>(page);
	for (unsigned raw=0;raw<65536;++raw) {
		const bool matched=raw/256<12 && raw%256==raw/256;
		assert(CsbCursor::capture(raw,true,true)==(matched || raw==28679 || raw==7));
		assert(CsbCursor::capture(raw,true,false)==matched);
		assert(CsbCursor::capture(raw,false,true)==matched);
		assert(CsbCursor::seeded(raw,0x7007)==(raw==11 || raw==2827 || raw==28683 || raw==31499));
		assert(CsbCursor::seeded(raw,7)==(raw==11 || raw==2827));
	}
	for (unsigned part=0;part<4;++part) {
		BcsCsb csb;
		assert(csb.arm(page,t));
		p[kCsbTailOffset/4]=1;
		page[kCsbRingOffset/8]=activate;
		page[kCsbRingOffset/8+1]=away;
		auto& half=p[kCsbRingOffset/4+part];
		const auto saved=half;
		half=UINT32_MAX;
		assert(csb.observe(page,t)==BcsCsb::Result::Pending);
		half=saved;
		assert(csb.observe(page,t)==BcsCsb::Result::SwitchedAway);
	}
	for (unsigned fault=0;fault<9+kCsbEntries-2;++fault) {
		BcsCsb csb;
		assert(csb.arm(page,t));
		assert(csb.pristine(page,t));
		assert(csb.observe(page,t)==BcsCsb::Result::Pending);
		p[kCsbTailOffset/4]=0; // descriptor posted before entry is visible
		assert(!csb.pristine(page,t));
		assert(csb.observe(page,t)==BcsCsb::Result::Pending);
		page[kCsbRingOffset/8]=activate;
		assert(csb.observe(page,t)==BcsCsb::Result::Pending);
		p[kCsbTailOffset/4]=1;
		assert(csb.observe(page,t)==BcsCsb::Result::Pending);
		page[kCsbRingOffset/8+1]=away;
		switch(fault) {
			case 1: page[kCsbRingOffset/8+1]^=1ULL<<47; break;
			case 2: page[kCsbRingOffset/8+1]^=1ULL<<58; break;
			case 3: page[kCsbRingOffset/8+1]^=1ULL<<3; break;
			case 4: page[kCsbRingOffset/8+1]^=1ULL; break;
			case 5: p[kCsbTailOffset/4]=2; break;
			case 6: page[kCsbRingOffset/8]^=1ULL<<26; break;
			case 7: p[kCsbTailOffset/4]=11; break;
		}
		if (fault==8) {
			const auto stale=BcsLifetime::Ticket{109,109,27};
			assert(csb.observe(page,stale)==BcsCsb::Result::Unsafe);
		}
		if (fault>=9) page[kCsbRingOffset/8+2+fault-9]=activate;
		assert(csb.observe(page,t)==(fault ? BcsCsb::Result::Unsafe : BcsCsb::Result::SwitchedAway));
		if (fault>=9) {
			page[kCsbRingOffset/8+2+fault-9]=UINT64_MAX;
			assert(csb.observe(page,t)==BcsCsb::Result::Unsafe);
		}
	}
	puts("PASS: cold BCS CSB ordering, uncertainty latch, late writes and all wrap slots");
}
