// SPDX-License-Identifier: MIT
// GmmLib resource bookkeeping only; no device fd is opened or submitted.
#include <GmmLib.h>
#include "External/Common/GmmLibDll.h"
#include <cstdio>
#include "LinearSurface.h"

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
	const unsigned sizes[][2]={{64,64},{1918,1078},{1920,1080},{1920,1200},{3840,2160}};
	for (unsigned i=0;i<2;++i) {
		for (const auto& size:sizes) {
			GMM_RESCREATE_PARAMS p{};
			p.Type=RESOURCE_2D;
			p.NoGfxMemory=1;
			p.BaseWidth64=size[0];
			p.BaseHeight=size[1];
			p.Depth=1;
			p.ArraySize=1;
			p.Flags.Gpu.Texture=1;
			p.Flags.Info.Linear=1;
			p.Format=formats[i];
			auto* r=ctx->CreateResInfoObject(&p);
			GMM_REQ_OFFSET_INFO y{},uv{};
			y.ReqLock=uv.ReqLock=1;
			y.Plane=GMM_PLANE_Y;
			uv.Plane=GMM_PLANE_U; // interleaved CbCr in these two formats
			const bool queried=r && r->GetResFlags().Info.Linear
				&& r->GetResourceFormat()==formats[i]
				&& r->GetBaseWidth()==size[0] && r->GetBaseHeight()==size[1]
				&& r->GetOffset(y)==GMM_SUCCESS && r->GetOffset(uv)==GMM_SUCCESS;
			if (queried) {
				const n150_media::LinearSurface layout{r->GetSizeAllocation(),y.Lock.Offset64,
					uv.Lock.Offset64,size[0],size[1],y.Lock.Pitch,uv.Lock.Pitch,bool(i)};
				passed=passed && n150_media::validLinearSurface(layout);
				std::printf("gmm_linear format=%s %ux%u y=%llu/%u uv=%llu/%u bytes=%llu\n",
					i?"P010":"NV12",size[0],size[1],
					(unsigned long long)layout.yOffset,layout.yPitch,
					(unsigned long long)layout.uvOffset,layout.uvPitch,
					(unsigned long long)layout.bytes);
			} else passed=false;
			if (r) ctx->DestroyResInfoObject(r);
		}
	}
	GmmAdapterDestroy(&out);
	if (passed) puts("gmm_layout=PASS ADL-N NV12/P010 CPU metadata; GPU_NOT_TESTED");
	return passed ? 0 : 2;
}
