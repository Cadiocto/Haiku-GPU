// SPDX-License-Identifier: MIT
#include "RcsDrawGenerated.h"
#include "RcsContext.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace n150_copy;
using NativeGpu::RcsDrawData::Batch;
extern "C" void mesa_ring(uint32_t*);
extern "C" void mesa_prefix(uint32_t*);
extern "C" void mesa_draw_finish(uint32_t*,uint32_t,uint32_t);

alignas(4096) static uint64_t ggtt[kRcsGlobalPages][512];
alignas(4096) static uint64_t table[8][512];
alignas(4096) static uint32_t image[kRcsPages][1024];

int main(int argc,char** argv)
{
	assert(argc==2);
	static_assert(sizeof(Batch)==323*4);
	DmaPage pages[kRcsVmPages];
	for (unsigned i=0;i<8;i++) {
		pages[i]={table[i],0x800000+4096*i};
		pages[i+8]={reinterpret_cast<uint64_t*>(image[i]),0x900000+4096*i};
	}
	DmaPage global[kRcsGlobalPages];
	for (unsigned i=0;i<kRcsGlobalPages;++i)
		global[i]={ggtt[i],0xa00000+4096*i};
	// This fixture only stages a context in CPU memory. Its profile and
	// addresses are test inputs, not evidence of any physical device.
	const RcsContextProfile profile{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
	const GgttSpan ring{0x10000,4096},ctx{0x20000,65536};
	uint32_t expectedRing[1024]{};
	mesa_ring(expectedRing);
	const uint32_t cases[][2]={{1,2},{0xfffffffe,0x80000000},
		{0x80000000,0x7fffffff},{0x13579bdf,0x2468ace0}};
	unsigned checked=0;
	for (unsigned pat=0;pat<4;++pat) for (unsigned variant=0;variant<4;++variant) {
		assert(stageMappedRcs(pages,pat,variant,nullptr,0));
		assert(!memcmp(image[0],Batch,sizeof(Batch)) && !image[0][323]);
		for (const auto& test:cases) {
			const auto sequence=test[0],nonce=test[1];
			uint32_t expected[1024]{};
			mesa_prefix(expected);
			// Preserve the original state payload between L3 and 3DPRIMITIVE.
			memcpy(expected+11,Batch+10,299*sizeof(uint32_t));
			mesa_draw_finish(expected+310,sequence,nonce);
			memset(image,0x55,sizeof(image));
			assert(stageRcsProof(pages,pat,variant,nullptr,0,sequence,nonce));
			assert(!memcmp(image[0],expected,sizeof(expected)));
			assert(buildRcsContext(profile,ring,ctx,kRcsBase,global,pages));
			assert(!memcmp(ggtt[0],expectedRing,sizeof(expectedRing)));
			assert(validateRcsRing(global[0]) && validateRcsContext(profile,ring,ctx,global,pages));
			assert(reinterpret_cast<uint32_t*>(ggtt[2])[7]==6*sizeof(uint32_t));
			assert(validateRcsProofImage(pages,pat,variant,sequence,nonce));
			assert(!validateRcsProofImage(pages,pat,variant,nonce,sequence));
			++checked;
		}
	}
	// The last case is independently decoded from raw bytes using gen120.xml.
	ggtt[0][0]^=UINT64_C(1)<<40; // BBS address space PPGTT -> GGTT
	assert(!validateRcsRing(global[0]) && !validateRcsContext(profile,ring,ctx,global,pages));
	ggtt[0][0]^=UINT64_C(1)<<40;
	assert(validateRcsRing(global[0]));
	for (auto& word:image[0]) {
		word^=1;
		assert(!validateRcsProofImage(pages,3,3,0x13579bdf,0x2468ace0));
		word^=1;
	}
	assert(validateRcsProofImage(pages,3,3,0x13579bdf,0x2468ace0));
	auto* file=fopen(argv[1],"wb");
	assert(file && fwrite(image,1,sizeof(image),file)==sizeof(image) && !fclose(file));
	printf("PASS Mesa Gen12 ring + prefix + draw + receipts + END, %u image pairs, "
		"1024 rejected word mutations. Host only, no GPU submission.\n",checked);
}
