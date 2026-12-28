// SPDX-License-Identifier: MIT
// Test-only addresses. Walk both inactive hierarchies independently.
#include "../experiments/run002/FrameDmaPlan.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

using namespace n150_copy;
namespace {
alignas(4096) uint64_t tables[kFrameTables*512],a[kFrameBytes/8],b[kFrameBytes/8];
alignas(4096) uint64_t sl[kVtdSlMaxTables][512];
constexpr uint64_t first=0x10000000;
constexpr DmaRange grant{0x60000000,20u<<20};
constexpr DmaRange panel{0x20000000,kFrameBytes};
FrameDmaPlan plan;
VtdMapPlan baseline;
VtdSlPage image[kVtdSlMaxTables];
FrameRun pt[]={{0x31000000,17}};
FrameRun src[]={{0x32000000,900},{0x33000000,667},{0x35000000,683}};
FrameRun dst[]={{0x34000000,1100},{0x38000000,1150}};
FrameBacking input[]={{tables,pt,1},{a,src,3},{b,dst,2}};
uint64_t translate(uint64_t addr,VtdAw aw)
{
	unsigned t=0;
	for (unsigned shift=aw==VtdAw::Four ? 39:30;shift>12;shift-=9) {
		const auto link=sl[t][(addr>>shift)&511];
		if (!link) return 0;
		assert((link&4095)==3 && link>=first);
		t=(link-first)>>12;
		assert(t<plan.tableCount);
	}
	return sl[t][(addr>>12)&511];
}
void exercise(VtdAw aw)
{
	assert(planFrames(baseline,grant,input,&panel,1,39,aw,2,plan));
	assert(plan.maps.count==8);
	VtdSlImage result{};
	assert(buildVtdSecondLevel(image,plan.tableCount,plan.maps.maps,plan.maps.count,39,result,aw));
	assert(result.used==plan.tableCount);
	const FrameSpan spans[]{plan.pool.tables,plan.pool.source,plan.pool.destination};
	for (unsigned i=0;i<3;++i) {
		auto at=spans[i].device.start;
		assert(!translate(at-4096,aw));
		unsigned p=0;
		for (unsigned j=0;j<input[i].count;++j) {
			const auto run=input[i].runs[j];
			for (unsigned k=0;k<run.pages;++k,++p,at+=4096) {
				const uint64_t bits=i==2 ? 3:1;
				assert(translate(at,aw)==(run.host+4096*k+bits));
				if (!i) continue;
				const auto va=(i==1 ? kFrameSource.va:kFrameDestination.va)+p*4096;
				unsigned t=0;
				for (unsigned shift:{39,30,21}) {
					const auto entry=tables[512*t+((va>>shift)&511)];
					assert((entry&4095)==3 && entry>=spans[0].device.start);
					assert((translate(entry-3,aw)&4095)==1);
					t=(entry-3-spans[0].device.start)>>12;
					assert(t<17);
				}
				const auto entry=tables[512*t+((va>>12)&511)];
				assert(entry==(at|16|bits));
			}
		}
		assert(at==spans[i].device.start+spans[i].device.bytes);
		assert(!translate(at,aw));
	}
	assert(translate(0x20000000,aw)==0x20000003);
	assert(translate(0x78000000,aw)==0x78000003);
	printf("PASS AW=%u two nested walks PPGTT=4500 VT-d=4517 private_runs=6 preserved=2 second_level_tables=%u\n",
		aw==VtdAw::Three ? 3:4,plan.tableCount);
}
}
int main()
{
	for (unsigned i=0;i<kVtdSlMaxTables;++i) image[i]={sl[i],first+4096*i};
	assert(preserveIdentity(baseline,panel));
	assert(preserveIdentity(baseline,{0x78000000,4096}));
	exercise(VtdAw::Three); exercise(VtdAw::Four);
	for (unsigned i=0;i<13;++i) {
		memset(tables,0xa5,sizeof tables);
		DmaRange area=grant;
		auto save=src[1];
		FrameBacking fixture[3]{input[0],input[1],input[2]};
		switch (i) {
			case 0: area.bytes=2u<<20; break;
			case 1: area.start=panel.start; break;
			case 2: area.start=pt[0].host; break;
			case 3: src[1].host=panel.start; break;
			case 4: src[1].host=0x78000000; break;
			case 5: src[1].host=src[0].host; break;
			case 6: src[1].host=dst[1].host-4096; break;
			case 7: src[1].host=UINT64_MAX-4095; break;
			case 8: ++src[1].pages; break;
			case 9: --src[1].pages; break;
			case 10: fixture[0].count=225; break;
			case 11: fixture[2].cpu=a; break;
			case 12: fixture[1].runs=nullptr; break;
		}
		assert(!planFrames(baseline,area,fixture,&panel,1,39,VtdAw::Three,0,plan));
		assert(!plan.tableCount && !plan.pool.tables.cpu);
		for (auto v:tables) assert(v==0xa5a5a5a5a5a5a5a5ULL);
		src[1]=save;
	}
	puts("PASS 13 denials including the 2 MiB boot grant. No active mappings, no device access.");
}
