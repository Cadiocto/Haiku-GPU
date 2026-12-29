// SPDX-License-Identifier: MIT
// Compare all bytes including the cache-line holes against unmodified
// pinned ANV routines. No update / GPU execution is simulated here.
#include "Gen12MesaTables.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#define ARRAY_SIZE(x) (sizeof(x)/sizeof((x)[0]))
#define UNREACHABLE(message) abort()
#define BITSET_TEST(set,n) ((set)&(1u<<(n)))
struct anv_video_session { unsigned prob_tbl_set; };
struct StdVideoVP9Segmentation { uint8_t segmentation_tree_probs[7],segmentation_pred_prob[3]; };
#include "mesa-reference.inc"

using namespace n150_tiles;
void setupDefaults(Gen12Defaults& tables)
{
	assert(loadGen12Defaults(tables));
	for (unsigned i=0;i<4;++i) {
		Av1Table cdf{};
		init_all_av1_entry(cdf.entries,i);
		assert(!memcmp(&tables.cdf[i],&cdf,sizeof(cdf)));
		for (unsigned j=0;j<i;++j) assert(memcmp(&tables.cdf[j],&cdf,sizeof(cdf)));
	}
	anv_video_session v{9}; // Full reset plus default segmentation probabilities
	for (unsigned i=0;i<2;++i) {
		Vp9Table probs{};
		vp9_prob_buf_update(&v,probs.bytes,i!=0,nullptr);
		assert(!memcmp(i ? &tables.key:&tables.inter,&probs,sizeof(probs)));
	}
	printf("ANV defaults AV1=4x%zu VP9=2x%zu bytes verified\n",sizeof(Av1Table),sizeof(Vp9Table));
}
