// SPDX-License-Identifier: MIT
// GmmLib resource bookkeeping only; no device fd is opened or submitted.
#include <GmmLib.h>
#include "External/Common/GmmLibDll.h"
#include <cstdio>

int main()
{
	ADAPTER_INFO adapter{};
	adapter.SkuTable.FtrTileY=1;
	adapter.WaTable.WaAuxTable64KGranular=1;
	GMM_INIT_IN_ARGS in{};
	in.Platform.eProductFamily=IGFX_ALDERLAKE_N;
	in.Platform.eRenderCoreFamily=IGFX_GEN12_CORE;
	in.Platform.eDisplayCoreFamily=IGFX_GEN12_CORE;
	in.Platform.usDeviceID=0x46d4;
	in.ClientType=GMM_EXCITE_VISTA;
	in.pGtSysInfo=&adapter.SystemInfo;
	in.pSkuTable=&adapter.SkuTable;
	in.pWaTable=&adapter.WaTable;
	in.FileDescriptor=512; // GmmLib uses synthetic BDF key here; no OS fd
	GMM_INIT_OUT_ARGS out{};
	if (InitializeGmm(&in,&out)!=GMM_SUCCESS || !out.pGmmClientContext) return 1;
	auto* ctx=out.pGmmClientContext;
	const GMM_RESOURCE_FORMAT formats[]{GMM_FORMAT_NV12,GMM_FORMAT_P010};
	bool passed=true;
	for (unsigned i=0;i<2;++i) {
		GMM_RESCREATE_PARAMS p{};
		p.Type=RESOURCE_2D;
		p.NoGfxMemory=1;
		p.BaseWidth64=1920;
		p.BaseHeight=1080;
		p.Depth=1;
		p.ArraySize=1;
		p.Flags.Gpu.Texture=1;
		p.Flags.Info.Linear=1;
		p.Format=formats[i];
		auto* r=ctx->CreateResInfoObject(&p);
		const uint64_t pitch=r ? r->GetRenderPitch() : 0;
		const uint64_t bytes=r ? r->GetSizeAllocation() : 0;
		if (r) ctx->DestroyResInfoObject(r);
		passed=passed && pitch>=1920u*(i+1) && bytes>=pitch*1620;
	}
	GmmAdapterDestroy(&out);
	if (passed) puts("gmm_layout=PASS ADL-N NV12/P010 CPU metadata; GPU_NOT_TESTED");
	return passed ? 0 : 2;
}
