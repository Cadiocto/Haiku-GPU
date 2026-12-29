// SPDX-License-Identifier: MIT
// Full private table image, in RAM only. No device or system mappings.
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "NativeVcsContext.h"
#include "Gen12TileResources.h"
#ifdef N150_COMPARE_139
#define Gen12TileResources HistoricalImage
#include "Gen12TileResources139.h"
#undef Gen12TileResources
#endif
using Plan=n150_tiles::Gen12TileResources;
using Layout=Plan::L;

extern "C" bool buildImage(const Plan& plan,const Plan::Pool& pool,bool verify)
{
	return plan.image(pool,verify);
}

#ifndef N150_IMAGE_ONLY
alignas(4096) static uint64_t memory[130*3*512];
int main()
{
	Plan plan{};
	Plan::Pool pool{};
	auto& pt=pool.object[Layout::Tables];
	pt.cpu=reinterpret_cast<uint8_t*>(memory);
	pt.iova=0x10000000;
	pool.object[Layout::Output].iova=0x20000000;
	pool.object[Layout::DummyMv].iova=0x30000000;
	pool.object[Layout::Stamp].iova=0x40000000;
	plan.words=1;
	plan.count=2;
	plan.spans[0]={0x401000,Layout::Output,Plan::page,3*Plan::page,true};
	plan.spans[1]={0x408000,Layout::DummyMv,2*Plan::page,Plan::page,false};
	unsigned cases=0,checked=0,damaged=0;
	for (unsigned n : {9u,10u,32u,130u})
	for (unsigned tree=0;tree<3;++tree)
	for (unsigned pat=0;pat<=3;++pat)
	for (unsigned batch : {0u,0x100000u}) {
		pt.bytes=n*3*Plan::page;
		plan.root=pt.iova+tree*(pt.bytes/3);
		plan.tables=n;
		plan.batchOffset=batch;
		pool.pat=pat;
		memset(memory,0xa5,sizeof(memory));
		assert(!buildImage(plan,pool,true));
		assert(buildImage(plan,pool,false) && buildImage(plan,pool,true));
		++cases;
		const unsigned begin=tree*n*512;
		for (unsigned i=0;i<sizeof(memory)/sizeof(*memory);++i)
			if (i<begin || i>=begin+n*512) assert(memory[i]==0xa5a5a5a5a5a5a5a5ULL);
#ifdef N150_COMPARE_139
		n150_tiles::HistoricalImage old{};
		static_assert(sizeof(old)==sizeof(plan));
		old.root=plan.root;
		old.words=plan.words;
		old.count=plan.count;
		old.tables=plan.tables;
		old.batchOffset=plan.batchOffset;
		for (unsigned i=0;i<plan.count;++i) {
			const auto& span=plan.spans[i];
			old.spans[i]={span.va,span.id,span.offset,span.bytes,span.write};
		}
		assert(old.image(pool,true));
		static uint64_t expected[130*3*512];
		memcpy(expected,memory,sizeof(memory));
		memset(memory,0xa5,sizeof(memory));
		assert(old.image(pool,false) && !memcmp(memory,expected,sizeof(memory)));
		assert(buildImage(plan,pool,true));
#endif
		checked+=n*512;
		for (unsigned table : {0u,1u,2u,3u,4u,5u,6u,7u,8u,n-1})
		for (unsigned k : {0u,1u,8u,64u,511u}) {
			auto& word=memory[begin+table*512+k];
			word^=2;
			assert(!buildImage(plan,pool,true));
			word^=2;
			++damaged;
		}
	}
	std::printf("PASS tile image cases=%u entries=%u corruption_checks=%u GPU=NOT_RUN\n",
		cases,checked,damaged);
}
#endif
