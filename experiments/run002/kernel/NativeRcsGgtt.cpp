// SPDX-License-Identifier: MIT
#include "NativeRcsGgtt.h"

namespace n150_copy {
NativeRcsGgtt::NativeRcsGgtt(GgttIo io,GgttSpan allowed,GgttSpan scanout,
	const GgttSpan* forbidden,size_t count)
	: fGtt(io,true),fAllowed(allowed),fScanout(scanout)
{
	if (!ggttSpan(allowed) || !ggttSpan(scanout) || !allowed.offset
		|| (allowed.offset|allowed.bytes)&4095 || allowed.bytes>4096*kGpuPage
		|| (!forbidden && count) || count>64) return;
	for (size_t i=0;i<count;++i) {
		if (!ggttSpan(forbidden[i])) return;
		fForbidden[i]=forbidden[i];
	}
	fCount=count;
	fValid=true;
}
RcsGgttLease NativeRcsGgtt::callbacks()
{
	return {this,[](void* c,GgttSpan ring,GgttSpan ctx,const DmaPage (&g)[kRcsGlobalPages]) {
		return static_cast<NativeRcsGgtt*>(c)->install(ring,ctx,g);
	},[](void* c) {
		return static_cast<NativeRcsGgtt*>(c)->fGtt.intact();
	},[](void* c) {
		return static_cast<NativeRcsGgtt*>(c)->fGtt.restore();
	}};
}
bool NativeRcsGgtt::install(GgttSpan ring,GgttSpan ctx,const DmaPage (&g)[kRcsGlobalPages])
{
	static_assert(kRcsGlobalPages==GgttReservation::kRcsPteCount);
	const auto permitted=[&](GgttSpan region) {
		return ggttSpan(region) && region.offset>=fAllowed.offset && region.bytes<=fAllowed.bytes
			&& region.offset-fAllowed.offset<=fAllowed.bytes-region.bytes;
	};
	if (!fValid || !permitted(ring) || !permitted(ctx)) return false;
	uint64_t entries[kRcsGlobalPages]{};
	for (unsigned i=0;i<kRcsGlobalPages;++i) {
		const auto at=reinterpret_cast<uintptr_t>(g[i].cpu);
		if (!at || (at&4095) || !validDmaPage(g[i].dma)) return false;
		entries[i]=g[i].dma|1;
	}
	return fGtt.installRcs(ring,ctx,fScanout,fForbidden,fCount,entries)==GgttInstall::Installed;
}
}
