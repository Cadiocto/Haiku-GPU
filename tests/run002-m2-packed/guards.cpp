// SPDX-License-Identifier: MIT
#include "PinnedCopyMemory.h"
#include "BcsRing.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace n150_copy;
int main()
{
	BltBatch b{};
	b.count=16;
	for (unsigned i=0;i<16;++i) {
		const bool copy=i%2;
		const unsigned offset=i*512+32;
		b.jobs[i]={1,copy?2u:1u,1,16,2,copy?256u:0u,256,copy?offset:0,offset,
			copy?8192u:0u,8192,copy?0u:0xff002211+i,0};
	}
	const RingInput in{4096,8192,12288,16384,3,7};
	uint32_t ring[1024]{};
	RingTails tail{};
	for (unsigned count=2;count<=16;++count) {
		b.count=count;
		const unsigned words=40+(count-1)*14;
		assert(!packBcsRing(in,ring,words-1,tail,b));
		assert(packBcsRing(in,ring,words,tail,b));
		assert(tail.normal==(words-2)*4 && tail.workaround==words*4);
		assert(ring[words-11]==3 && ring[words-18]==0x13000002 && !ring[words]);
	}
	auto invalid=b;
	invalid.jobs[15].destinationOffset=b.jobs[0].destinationOffset;
	assert(!packBcsRing(in,ring,1024,tail,invalid));
	invalid=b;
	invalid.jobs[14].destinationOffset=8160;
	assert(!validBltRequest(invalid));
	invalid=b;
	invalid.jobs[15].sourceOffset=UINT32_MAX;
	assert(!validBltRequest(invalid));
	invalid=b;
	invalid.jobs[15].sourceOffset=224;
	assert(!validBltRequest(invalid));
	invalid=b;
	invalid.count=UINT32_MAX;
	assert(!validBltRequest(invalid) && !needsSource(invalid));
	static PinnedCopyMemory m;
	static uint8_t bytes[kGpuPage*kPageCount],src[kBacking],dst[kBacking];
	for (unsigned i=0;i<kBacking;++i) {
		src[i]=uint8_t(i*7+1); dst[i]=uint8_t(i*53+7);
	}
	m.mapped=kPageCount;
	m.cpu=bytes;
	m.root=4096;
	assert(!stagePinnedBatch(m,7,b,src,src));
	assert(!stagePinnedBatch(m,7,b,nullptr,dst));
	assert(!stagePinnedBatch(m,7,b,bytes,dst));
	assert(stagePinnedBatch(m,7,b,src,dst) && stagedCopyIntact(m));
	const Completion done{3,3,7,~7u,true,true};
	auto* out=bytes+kDestinationPage*kGpuPage;
	for (unsigned j=0;j<b.count;++j) {
		const auto& op=b.jobs[j];
		assert(checkPinnedBlt(m,done).result==Result::WrongDestination);
		for (unsigned row=0;row<2;++row) for (unsigned x=0;x<16;++x) {
			const auto at=op.destinationOffset+row*256+x*4;
			if (j%2) memcpy(out+at,src+at,4);
			else memcpy(out+at,&op.color,4);
		}
		assert(!stagedCopyIntact(m));
	}
	assert(checkPinnedBlt(m,done).result==Result::Passed);
	assert(checkPinnedBlt(m,{3,2,7,~7u,true,true}).result==Result::NoCompletion);
	for (const auto& op:b.jobs) {
		out[op.destinationOffset]^=1;
		assert(checkPinnedBlt(m,done).result==Result::WrongDestination);
		out[op.destinationOffset]^=1;
	}
	out[kBacking-1]^=1;
	assert(checkPinnedBlt(m,done).result==Result::GuardChanged);
	out[kBacking-1]^=1;
	bytes[kSourcePage*kGpuPage+4095]^=1;
	assert(checkPinnedBlt(m,done).result==Result::SourceChanged);
	puts("PASS TL17 2..16 ring capacities and tails, malformed bounds, all 16 partial writes, guard, source and stale proof");
}
