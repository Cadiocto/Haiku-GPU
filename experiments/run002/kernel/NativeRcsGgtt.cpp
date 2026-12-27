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
namespace {
struct Transaction {
	explicit Transaction(bool& flag)
		: busy(flag),acquired(!__atomic_test_and_set(&flag,__ATOMIC_ACQUIRE)) {}
	~Transaction() { if (acquired) __atomic_clear(&busy,__ATOMIC_RELEASE); }
	Transaction(const Transaction&)=delete;
	Transaction& operator=(const Transaction&)=delete;
	bool& busy;
	const bool acquired;
};
}
RcsGgttLease NativeRcsGgtt::callbacks()
{
	return {this,[](void* c,GgttSpan ring,GgttSpan ctx,
		const DmaPage (&g)[kRcsGlobalPages],uint64_t& generation) {
		return static_cast<NativeRcsGgtt*>(c)->install(ring,ctx,g,generation);
	},[](void* c,uint64_t generation) {
		return static_cast<NativeRcsGgtt*>(c)->check(generation,false);
	},[](void* c,uint64_t generation) {
		return static_cast<NativeRcsGgtt*>(c)->check(generation,true);
	}};
}
bool NativeRcsGgtt::check(uint64_t generation,bool revoke)
{
	Transaction lock(fBusy);
	if (!lock.acquired || !generation || generation!=fGeneration) return false;
	if (!revoke) return fGtt.intact();
	if (!fGtt.restore()) return false;
	fGeneration=0;
	return true;
}
bool NativeRcsGgtt::install(GgttSpan ring,GgttSpan ctx,
	const DmaPage (&g)[kRcsGlobalPages],uint64_t& generation)
{
	generation=0;
	Transaction lock(fBusy);
	if (!lock.acquired || fGeneration || fIssued==UINT64_MAX) return false;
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
	const auto result=fGtt.installRcs(ring,ctx,fScanout,fForbidden,fCount,entries);
	if (result==GgttInstall::Refused) return false;
	generation=fGeneration=++fIssued;
	return result==GgttInstall::Installed;
}
}
