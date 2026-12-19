// SPDX-License-Identifier: MIT
#include "../experiments/run002/EngineTopology46d4.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;
int main()
{
	Topology46d4 x{};
	for (unsigned media=0;media<0x100000;media+=19) {
		const TopologyFuseWords q{0x3,media};
		assert(topology46d4(0x46d4,0x1e50,0x8039,0,9,q,q,x));
		assert(x.canStageRcs() && x.vcsPresent(0)==!(media&1)
			&& x.vcsPresent(2)==!(media&4) && !x.vcsPresent(1) && !x.vcsPresent(8));
		assert(x.vecsPhysical==!(media&(1u<<16)));
	}
	TopologyFuseWords off{0,0x00010005};
	assert(topology46d4(0x46d4,0x1e50,0x8039,0,7,off,off,x));
	assert(!x.canStageRcs() && !x.vecsPhysical && !x.vcsPhysical);
	assert(!topology46d4(0x46d1,0x1e50,0x8039,0,7,off,off,x));
	assert(!topology46d4(0x46d4,0x1e50,0x8039,1,7,off,off,x));
	assert(!topology46d4(0x46d4,0x1e50,0x8039,0,0,off,off,x));
	assert(!topology46d4(0x46d4,0x1e50,0x8039,0,7,off,{0,0},x));
	assert(!topology46d4(0x46d4,0x1e50,0x8039,0,7,{0,UINT32_MAX},{0,UINT32_MAX},x));
	puts("PASS: ADL-N independent physical VCS2 mask, fused-off geometry/VECS, stale and foreign fuse samples");
}
