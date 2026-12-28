// SPDX-License-Identifier: MIT
// Host reference. The kernel does not depend on Mesa headers or libraries.
#include <stdint.h>
#define __gen_address_type uint64_t
#define __gen_user_data void
#define __gen_combine_address(data,loc,addr,delta) ((void)(data),(void)(loc),(addr)+(delta))
#include "gen120_pack.h"

#define PACK(name, ...) do { \
	const struct GFX12_##name packet={GFX12_##name##_header, __VA_ARGS__}; \
	GFX12_##name##_pack(NULL,out,&packet); \
	out+=GFX12_##name##_length; \
} while (0)

// 46d4 profile used by the pinned draw emitter. L3 allocation is expressed
// in ways as in iris_emit_l3_config, independent of the kernel's packed word.
void mesa_prefix(uint32_t out[11])
{
	_Static_assert(GFX12_PIPE_CONTROL_length + GFX12_PIPELINE_SELECT_length
		+ GFX12_MI_NOOP_length + GFX12_MI_LOAD_REGISTER_IMM_length == 11, "prefix");
	PACK(PIPE_CONTROL, .CommandStreamerStallEnable=true, .DCFlushEnable=true,
		.RenderTargetCacheFlushEnable=true, .DepthCacheFlushEnable=true,
		.PostSyncOperation=WriteImmediateData, .DestinationAddressType=DAT_PPGTT,
		.Address=0x407000);
	PACK(PIPELINE_SELECT, .PipelineSelection=_3D, .MaskBits=3);
	PACK(MI_NOOP);
	const struct GFX12_L3ALLOC alloc={.URBAllocation=32, .AllAllocation=88};
	uint32_t l3;
	GFX12_L3ALLOC_pack(NULL,&l3,&alloc);
	PACK(MI_LOAD_REGISTER_IMM, .RegisterOffset=GFX12_L3ALLOC_num, .DataDWord=l3);
}

void mesa_draw_finish(uint32_t out[20],uint32_t sequence,uint32_t nonce)
{
	_Static_assert(GFX12_3DPRIMITIVE_length + 2*GFX12_PIPE_CONTROL_length
		+ GFX12_MI_BATCH_BUFFER_END_length == 20, "draw and post-sync");
	PACK(3DPRIMITIVE, .PrimitiveTopologyType=_3DPRIM_TRILIST,
		.VertexCountPerInstance=3, .InstanceCount=1);
	const uint32_t values[]={nonce,sequence};
	for (unsigned i=0;i<2;++i) {
		const uint64_t ticket=values[i] | ((uint64_t)~values[i]<<32);
		PACK(PIPE_CONTROL, .CommandStreamerStallEnable=true, .DCFlushEnable=true,
			.RenderTargetCacheFlushEnable=true, .PostSyncOperation=WriteImmediateData,
			.DestinationAddressType=DAT_PPGTT, .Address=i ? 0x407000 : 0x407008,
			.ImmediateData=ticket);
	}
	PACK(MI_BATCH_BUFFER_END);
}

void mesa_ring(uint32_t out[6])
{
	_Static_assert(2*GFX12_MI_ARB_ON_OFF_length + GFX12_MI_BATCH_BUFFER_START_length
		+ GFX12_MI_NOOP_length == 6, "ring");
	struct GFX12_MI_ARB_ON_OFF arb={GFX12_MI_ARB_ON_OFF_header};
	arb.ArbitrationEnable=true;
	GFX12_MI_ARB_ON_OFF_pack(NULL,out,&arb);
	out+=GFX12_MI_ARB_ON_OFF_length;
	PACK(MI_BATCH_BUFFER_START, .AddressSpaceIndicator=ASI_PPGTT,
		.SecondLevelBatchBuffer=Firstlevelbatch, .BatchBufferStartAddress=0x400000);
	arb.ArbitrationEnable=false;
	GFX12_MI_ARB_ON_OFF_pack(NULL,out,&arb);
	out+=GFX12_MI_ARB_ON_OFF_length;
	PACK(MI_NOOP);
}
