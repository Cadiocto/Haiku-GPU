// SPDX-License-Identifier: MIT
#include "../experiments/run002/BcsCsb.h"
#include "../experiments/run002/kernel/BcsDeviceState.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;
int main()
{
	BcsDeviceState engine{0,8,512,0,0,0};
	assert(engine.inactive() && !engine.execlistsIdle(true));
	engine.elsq=1;
	assert(engine.execlistsIdle(true));
	engine.elsq=0x0801c001;
	assert(!engine.inactive() && engine.execlistsIdle(true));
	engine.elsq=0x8001;
	assert(!engine.inactive() && engine.execlistsIdle(true));
	for (unsigned bit=0;bit<=30;++bit)
		if (bit==0 || (bit>=1 && bit<=4) || bit==7 || (bit>=12 && bit<=13)
			|| (bit>=17 && bit<=20) || bit==30) {
			engine.elsq=0x8001^(1u<<bit);
			assert(!engine.execlistsIdle(true));
		}
	assert(BcsOriginal::masked(0,0x199));
	assert(!BcsOriginal::masked(0,0x198) && !BcsOriginal::masked(2,0x199));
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
		assert(CsbCursor::seeded(raw,0x7007)==(raw==0));
		assert(CsbCursor::seeded(raw,7)==(raw==0));
		assert(CsbCursor::completed(raw)==(raw==2 || raw==8194));
	}
	// Replay only the recorded CSB bytes from RenkuOS N100 native-copy-005.
	{
		BcsCsb trace;
		const BcsLifetime::Ticket tag1{110,110,1};
		assert(trace.arm(page,tag1));
		page[0x48/8]=0x03ff800000008019ULL;
		page[0x50/8]=0x0000800003ff8018ULL;
		p[0xbc/4]=2;
		assert(trace.observe(page,tag1)==BcsCsb::Result::SwitchedAway);
		page[0x40/8]=page[0x48/8];
		assert(trace.observe(page,tag1)==BcsCsb::Result::Unsafe);
	}
	for (unsigned part=0;part<4;++part) {
		BcsCsb csb;
		assert(csb.arm(page,t));
		p[kCsbTailOffset/4]=2;
		page[kCsbRingOffset/8+1]=activate;
		page[kCsbRingOffset/8+2]=away;
		auto& half=p[kCsbRingOffset/4+2+part];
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
		p[kCsbTailOffset/4]=1; // descriptor posted before entry is visible
		assert(!csb.pristine(page,t));
		assert(csb.observe(page,t)==BcsCsb::Result::Pending);
		page[kCsbRingOffset/8+1]=activate;
		assert(csb.observe(page,t)==BcsCsb::Result::Pending);
		p[kCsbTailOffset/4]=2;
		assert(csb.observe(page,t)==BcsCsb::Result::Pending);
		page[kCsbRingOffset/8+2]=away;
		switch(fault) {
			case 1: page[kCsbRingOffset/8+2]^=1ULL<<47; break;
			case 2: page[kCsbRingOffset/8+2]^=1ULL<<58; break;
			case 3: page[kCsbRingOffset/8+2]^=1ULL<<3; break;
			case 4: page[kCsbRingOffset/8+2]^=1ULL; break;
			case 5: p[kCsbTailOffset/4]=3; break;
			case 6: page[kCsbRingOffset/8+1]^=1ULL<<26; break;
			case 7: p[kCsbTailOffset/4]=21; break;
		}
		if (fault==8) {
			const auto stale=BcsLifetime::Ticket{109,109,27};
			assert(csb.observe(page,stale)==BcsCsb::Result::Unsafe);
		}
		if (fault>=9) page[kCsbRingOffset/8+(fault==9 ? 0:fault-7)]=activate;
		assert(csb.observe(page,t)==(fault ? BcsCsb::Result::Unsafe : BcsCsb::Result::SwitchedAway));
		if (fault>=9) {
			page[kCsbRingOffset/8+(fault==9 ? 0:fault-7)]=UINT64_MAX;
			assert(csb.observe(page,t)==BcsCsb::Result::Unsafe);
		}
	}
	puts("PASS: cold BCS CSB ordering, uncertainty latch, late writes and all wrap slots");
}
