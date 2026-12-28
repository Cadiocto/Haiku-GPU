// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_FRAME_DMA_PLAN_H
#define RENKU_RUN002_FRAME_DMA_PLAN_H
#include "LargeBlt.h"
#include "VtdMapPlan.h"

namespace n150_copy {
// Immutable device spans for an inactive two-frame image. The calling
// owner supplies a separate grant, pin results, retained display mappings,
// hardware limits and page exclusions, exactly as for private job memory.
// A short boot grant is intentionally insufficient.
struct FrameRun { uint64_t host; uint32_t pages; };
struct FrameBacking {
	uint64_t* cpu;
	const FrameRun* runs;
	unsigned count;
};
struct FrameDmaPlan {
	VtdMapPlan maps;
	FramePool pool;
	unsigned tableCount;
};

// Caller-owned, non-active work buffer, separate from all inputs and outputs.
// Validate the whole mapping and both table budgets before exposing any VA.
// The table image is built last and the result is usable only on success.
inline bool planFrames(const VtdMapPlan& preserved, DmaRange grant,
	const FrameBacking (&buffers)[3],const DmaRange* denied,unsigned count,
	unsigned hostBits,VtdAw aw,unsigned pat,FrameDmaPlan& workspace)
{
	workspace.tableCount=0;
	workspace.pool={};
	if (hostBits<39 || hostBits>52 || !count || count>64 || !denied
		|| !preserved.count || preserved.count>VtdMapPlan::kCapacity
		|| !vtdRange(grant,kVaLimit) || pat>3
		|| &preserved==&workspace.maps) return false;
	const uint64_t limit=UINT64_C(1)<<hostBits;
	for (unsigned i=0;i<count;++i)
		if (!vtdRange(denied[i],limit) || vtdOverlap(grant,denied[i])) return false;
	auto& plan=workspace.maps;
	plan.count=0;
	size_t pos=0;
	uint64_t last=0;
	for (size_t i=0;i<preserved.count;++i) {
		const auto& m=preserved.maps[i];
		const DmaRange span{m.iova,m.pageCount*kGpuPage};
		if (m.physical!=m.iova || m.access!=VtdAccess::ReadWrite
			|| !vtdRange(span,kVaLimit) || vtdOverlap(grant,span) || span.start<last)
			return false;
		last=span.start+span.bytes;
		if (span.start<grant.start) ++pos;
	}
	for (size_t i=0;i<pos;++i) plan.maps[plan.count++]=preserved.maps[i];
	uint64_t next=grant.start;
	FrameSpan spans[3]{};
	for (unsigned side=0;side<3;++side) {
		const auto& backing=buffers[side];
		const uint64_t need=side==0 ? kFrameTables*kGpuPage:kFrameBytes;
		next+=kGpuPage; // unmapped leading guard and a gap between spans
		const uint64_t end=grant.start+grant.bytes;
		if (next>=end || end-next<need+kGpuPage || !backing.cpu
			|| !backing.runs || !backing.count || backing.count>VtdMapPlan::kCapacity)
			return false;
		spans[side]={backing.cpu,{next,need}};
		uint64_t remaining=need;
		for (unsigned j=0;j<backing.count;++j) {
			const auto r=backing.runs[j];
			const DmaRange host{r.host,r.pages*kGpuPage};
			if (host.bytes>remaining || !vtdRange(host,limit) || vtdOverlap(grant,host))
				return false;
			for (unsigned k=0;k<count;++k)
				if (vtdOverlap(host,denied[k])) return false;
			for (size_t k=0;k<preserved.count;++k) {
				const auto& m=preserved.maps[k];
				if (vtdOverlap(host,{m.physical,m.pageCount*kGpuPage})) return false;
			}
			for (size_t k=pos;k<plan.count;++k) {
				const auto& m=plan.maps[k];
				if (vtdOverlap(host,{m.physical,m.pageCount*kGpuPage})) return false;
			}
			if (plan.count+preserved.count-pos>=VtdMapPlan::kCapacity) return false;
			const VtdAccess access=side==2 ? VtdAccess::ReadWrite:VtdAccess::Read;
			plan.maps[plan.count++]={next,host.start,access,r.pages};
			next+=host.bytes;
			remaining-=host.bytes;
		}
		if (remaining) return false;
	}
	for (size_t i=pos;i<preserved.count;++i) plan.maps[plan.count++]=preserved.maps[i];
	const auto pages=vtdSlTableCount(plan.maps,plan.count,hostBits,aw);
	if (!pages) return false;
	const FramePool pool{spans[0],spans[1],spans[2]};
	// The physically disjoint spans were checked above. For PPGTT the
	// exclusion list covers device addresses within the 39-bit envelope.
	const DmaRange first{preserved.maps[0].iova,preserved.maps[0].pageCount*kGpuPage};
	if (!frameAddressSpace(pool,pat,&first,1)) return false;
	workspace.pool=pool;
	workspace.tableCount=unsigned(pages);
	return true;
}
}
#endif
