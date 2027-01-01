// SPDX-License-Identifier: MIT
#include "NativeFrameArena.h"
#include "VtdPredecessor.h"
#ifdef N150_DESKTOP_SESSION
#include "NativeTranslatedDma.h"
#if defined(N150_DESKTOP_IRIS) || defined(N150_DESKTOP_VCS)
#include "NativeRenderService.h"
#endif
#endif
#include <string.h>

#ifdef N150_DESKTOP_LIVE_PORTS
extern unsigned gN150MeasuredPools;
#endif
namespace n150_copy {
namespace {
constexpr unsigned pages=kFrameTables+2*kFramePages;
constexpr uint64_t chunk=UINT64_C(2)<<20;
constexpr uint64_t bytes=((pages+4)*kGpuPage+chunk-1)&~(chunk-1);
static_assert(pages==4517 && bytes==9*chunk && kGpuPage==B_PAGE_SIZE);
}
bool NativeFrameArena::current() const
{
	return fDomain.current && fDomain.current(fDomain.owner.cookie,fDomain.epoch);
}
status_t NativeFrameArena::pin(unsigned i)
{
	const unsigned n=i ? kFramePages:kFrameTables;
	void* cpu=nullptr;
	auto& a=fAreas[i];
	a=create_area("N150 detached frame",&cpu,B_ANY_KERNEL_ADDRESS,n*kGpuPage,
		B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
	if (a<0) return a;
	if (!cpu || (uintptr_t(cpu)&4095) || uintptr_t(cpu)>UINTPTR_MAX-n*kGpuPage)
		return B_BAD_DATA;
	auto& b=fBuffers[i];
	b={static_cast<uint64_t*>(cpu),fRuns+fCount,0};
	for (unsigned j=0;j<n;++j) {
		physical_entry entry{};
		if (get_memory_map(b.cpu+j*512,kGpuPage,&entry,1)!=B_OK
			|| entry.size!=kGpuPage || !entry.address || (entry.address&4095)
			|| entry.address>=fDomain.policy.host.limit
			|| entry.address==fDomain.root || fDomain.prior->contains(entry.address)
			|| intersectsDmaPage(entry.address,fDomain.boot)) return B_BAD_DATA;
		if (b.count) {
			auto& last=fRuns[fCount-1];
			if (last.host+last.pages*kGpuPage==entry.address) {
				++last.pages;
				continue;
			}
		}
		if (fCount>=VtdMapPlan::kCapacity) return B_NO_MEMORY;
		fRuns[fCount++]={entry.address,1};
		++b.count;
	}
	return B_OK;
}
bool NativeFrameArena::combine(DmaRange grant,const PinnedCopyMemory& copy)
{
	const auto& p=*fDomain.pending;
	const auto& kept=*fDomain.identity;
	if (p.count!=kept.count+kGlobalPages+kPageCount || p.count>VtdMapPlan::kCapacity)
		return false;
	size_t preserved=0;
	unsigned seen=0;
	for (size_t i=0;i<p.count;++i) {
		const auto& m=p.maps[i];
		if (m.iova==m.physical) {
			if (preserved>=kept.count) return false;
			const auto& k=kept.maps[preserved++];
			if (k.iova!=m.iova || k.pageCount!=m.pageCount || k.access!=m.access) return false;
			continue;
		}
		const auto range=fDomain.boot;
		if (m.pageCount!=1 || m.iova<range.start || m.iova>=range.start+range.bytes
			|| intersectsDmaPage(m.physical,grant)) return false;
		unsigned j=0;
		for (;j<kPageCount+kGlobalPages;++j) {
			const auto& page=j<kPageCount ? copy.privatePages[j]:copy.global[j-kPageCount];
			if (page.dma==m.iova) break;
		}
		if (j==kPageCount+kGlobalPages || (seen&(1u<<j))) return false;
		const bool input=j>=kSourcePage && j<kSourcePage+kBacking/kGpuPage;
		if (m.access!=(input ? VtdAccess::Read:VtdAccess::ReadWrite)
			|| !appendVtdPrivate(fPlan.maps,m.iova,m.physical,m.access)) return false;
		seen|=1u<<j;
	}
	return preserved==kept.count && seen==(1u<<(kPageCount+kGlobalPages))-1;
}
status_t NativeFrameArena::prepare(const FrameDomain& d,unsigned pat,RingInput in,FrameSummary& out)
{
	out={};
	if (fUsed) return B_BUSY;
	if (!d.epoch || d.domain<2 || !d.owner.cookie || !d.current || !d.prior
		|| d.prior->count>VtdPredecessor::maximum || !d.identity || !d.pending
		|| d.identity==d.pending || !d.owner.mapPinnedPageAccess || !d.owner.seal
		|| !validCopyMemoryPolicy(d.policy) || d.policy.host.limit!=kVaLimit
		|| d.policy.device.limit!=kVaLimit || !vtdRange(d.boot,kVaLimit)
		|| (d.walk!=VtdAw::Three && d.walk!=VtdAw::Four) || pat>3 || !fQueue.bind(d.epoch,in)) return B_BAD_VALUE;
	fUsed=true;
	fDomain=d;
	if (!current()) return B_NOT_ALLOWED;
	// Never install the regular small image. A separate, non-publishable
	// root below must cover the whole union, including all seven GGTT pages.
	auto deferred=d.owner;
	deferred.seal=nullptr;
#ifdef N150_DESKTOP_SESSION
	deferred.extend=nullptr; // detached inspection never enters the live path
#endif
	const auto first=allocatePinnedCopy(fCopy,deferred,pat,d.policy,true);
	if (first!=B_OK) return first;
	auto fail=[&](status_t rc) { return close()==B_OK ? rc:status_t(B_BUSY); };
	const auto built=build(fCopy,pat);
	if (built!=B_OK) return fail(built);
	const auto& h=d.policy.host;
	const auto& maps=fPlan.maps;
	const auto rc=fImage.prepare(maps.maps,maps.count,39,d.domain,d.root,d.prior,d.walk,h.ranges,h.count);
	if (rc!=B_OK) return fail(rc);
	if (!current()) return fail(B_NOT_ALLOWED);
	fReady=true;
	out={1,pages,fCount,fPlan.tableCount,d.epoch,bytes};
	return B_OK;
}
status_t NativeFrameArena::build(const PinnedCopyMemory& copy,unsigned pat)
{
	const auto& d=fDomain;
	if (!current()) return B_NOT_ALLOWED;
	const auto& h=d.policy.host;
	const auto& v=d.policy.device;
	DmaRange grant{};
	for (unsigned i=1;i<=128;++i) {
		const DmaRange r{kVaLimit-i*bytes,bytes};
		bool clear=!vtdOverlap(r,d.boot);
		for (size_t j=0;j<h.count;++j) if (vtdOverlap(r,h.ranges[j])) clear=false;
		for (size_t j=0;j<v.count;++j) if (vtdOverlap(r,v.ranges[j])) clear=false;
		if (clear) { grant=r; break; }
	}
	if (!grant.bytes) return B_NO_MEMORY;
	for (unsigned i=0;i<3;++i) {
		const auto rc=pin(i);
		if (rc!=B_OK) return rc;
		if (!current()) return B_NOT_ALLOWED;
	}
	if (!planFrames(*d.identity,grant,fBuffers,h.ranges,unsigned(h.count),39,d.walk,pat,fPlan)
		|| !combine(grant,copy)) return B_BAD_DATA;
	for (unsigned i=1;i<3;++i) memset(fBuffers[i].cpu,0,kFrameBytes);
	const auto& maps=fPlan.maps;
	const auto count=vtdSlTableCount(maps.maps,maps.count,39,d.walk);
	if (!count || !current()) return B_BAD_DATA;
	fPlan.tableCount=unsigned(count);
	return B_OK;
}
#ifdef N150_DESKTOP_SESSION
bool NativeFrameArena::extend(NativeTranslatedDma& route,PinnedCopyMemory& copy,unsigned pat)
{
	// The small lease has already been acquired. Its drop callback is the
	// sole cleanup path, even if a later pin, validation or seal fails.
	const auto e=route.epoch();
	if (this!=&route.fFrames || fUsed || !e || !route.fAttached || !route.fPrior
		|| route.fDomain<2 || route.fHostBits!=39 || pat>3 || !copy.cpu || !copy.root
		|| copy.owner.cookie!=&route || copy.mapped!=kPageCount+kGlobalPages
		|| copy.frames || copy.frameJob || route.fRegisters.state()!=VtdRegisterLease::Armed)
		return false;
	const auto valid=[](void* cookie,uint64_t epoch) {
		auto& r=*static_cast<NativeTranslatedDma*>(cookie);
		return r.fAttached && r.epoch()==epoch && r.workAllowed()
			&& r.fRegisters.state()==VtdRegisterLease::Armed && r.verify(epoch)
			&& r.fScope.scanoutStillHeld(epoch);
	};
	const auto policy=route.policy(e);
	if (!validCopyMemoryPolicy(policy) || !vtdRange(route.fAperture,kVaLimit)
		|| route.fPrior->count>VtdPredecessor::maximum) return false;
	fUsed=true;
	fDomain={e,route.fOriginalRoot,route.fDomain,route.fRegisters.selectedWalk(),
		route.fAperture,&route.fPreserved,&route.fPending,route.fPrior,policy,copy.owner,valid};
	const auto fail=[&](status_t rc) {
		route.reportFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_TABLE_IMAGE_PREPARE,rc);
		return false;
	};
	const auto rc=build(copy,pat);
	if (rc!=B_OK) return fail(rc);
	void* shadow=nullptr;
	fShadow=create_area("N150 CPU frame verification",&shadow,B_ANY_KERNEL_ADDRESS,
		DesktopFrames::storage,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
	if (fShadow<0) return fail(fShadow);
	if (!shadow || (uintptr_t(shadow)&4095) || uintptr_t(shadow)>UINTPTR_MAX-DesktopFrames::storage)
		return fail(B_BAD_DATA);
	fDesktop={fPlan.pool,static_cast<uint8_t*>(shadow)};
	memcpy(fDesktop.shadow+3*kFrameBytes,fPlan.pool.tables.cpu,kFrameTables*kGpuPage);
	if (!current() || !route.matchPrior()) return fail(B_NOT_ALLOWED);
	// The existing seal() builds the only VT-d image and rechecks the
	// predecessor after it has synchronized the union. No activation here.
	route.fPending=fPlan.maps;
#ifdef N150_DESKTOP_RCS
	// Use the remainder of the small lease. map() rechecks the pinned
	// page, prior and address exclusions on each append before seal.
	const auto rcs=fRcs.reserve(e,route.callbacks(),policy);
	if (rcs!=B_OK) return fail(rcs);
	if (!current() || !route.matchPrior() || !vtdSlTableCount(route.fPending.maps,
			route.fPending.count,39,fDomain.walk)) return fail(B_BAD_DATA);
#endif
#ifdef N150_DESKTOP_VCS
	const auto online=[](void* cookie,uint64_t epoch) {
		auto& r=*static_cast<NativeTranslatedDma*>(cookie);
		return r.fAttached && r.epoch()==epoch && r.workAllowed()
			&& r.fRegisters.state()==VtdRegisterLease::Active && r.verify(epoch)
			&& r.fScope.scanoutStillHeld(epoch) && !r.fRecoveryLost && !r.fRecoveryDepth;
	};
	const auto restored=[](void* cookie,uint64_t epoch) {
		auto& r=*static_cast<NativeTranslatedDma*>(cookie);
		// drop() has already confirmed restoration, checked the outer
		// owner's release gate and discarded its second-level image.
		return r.fAttached && r.epoch()==epoch && !r.fReturnLost && !r.fPriorLost
			&& !r.fRecoveryLost && (r.fRegisters.state()==VtdRegisterLease::Armed
				|| r.fRegisters.state()==VtdRegisterLease::Restored);
	};
	// Reserve space before sealing. Neither this plan nor pool ownership grants a file.
	// A preinstalled kernel policy reserves one exclusive AVC/HCP pool.
	// Failure before seal must never downgrade or resize an active domain.
	n150_media::NativeVcsBacking::Pool budget{};
	if (!n150_media::NativeVcsBacking::desktopPlan(
		gN150RenderService.allowVideoClient!=nullptr
#ifdef N150_DESKTOP_LIVE_PORTS
		|| (gN150MeasuredPools&2u)
#endif
		,budget)) return fail(B_BAD_VALUE);
	const auto vcs=fVcs.extend({&route,e,route.fOriginalRoot,fDomain.walk,policy,
		route.fPrior,route.fAperture,valid,online,restored},route.fPending,pat,budget);
	if (vcs!=B_OK) return fail(vcs);
	if (!current() || !route.matchPrior()) return fail(B_NOT_ALLOWED);
#endif
#ifdef N150_DESKTOP_IRIS
#if !defined(N150_DESKTOP_RCS) || !defined(N150_DESKTOP_VCS)
#error N150_DESKTOP_IRIS requires the combined desktop profile
#endif
	// Keep the original footprint unless a full provider or both live
	// grants and the independent measurement bank are present.
	if (!hasIrisPoolOwner(gN150RenderService.rcs)
#ifdef N150_DESKTOP_LIVE_PORTS
		&& !(gN150MeasuredPools&1u)
#endif
		) {
		copy.frames=&fDesktop;
		return true;
	}
	// Iris CPU trace 47, including full 1200x1920 RGBA, needs at most
	// 4304 input and 2562 writable pages per serialized submission.
	// Round each span up to a 2 MiB boundary. Keep BCS, the whole VCS
	// interval and the four IOVA guards independent. Reservation alone
	// cannot admit a job or satisfy the execution/retirement checks.
	constexpr unsigned tables=128,inputs=4608,outputs=3072;
	static_assert(inputs>=4304 && outputs>=2562 && !(inputs%512) && !(outputs%512));
	constexpr uint64_t need=(tables+inputs+outputs+4)*kGpuPage;
	constexpr uint64_t step=(need+chunk-1)&~(chunk-1);
	const DmaRange frames{fPlan.pool.tables.device.start-kGpuPage,bytes};
	const auto video=fVcs.reservedRange();
	if (!vtdRange(frames,kVaLimit) || !vtdRange(video,kVaLimit)) return fail(B_BAD_DATA);
	const auto usable=[&](DmaRange g) {
		if (vtdOverlap(g,frames) || vtdOverlap(g,video) || vtdOverlap(g,route.fAperture))
			return false;
		for (size_t j=0;j<policy.host.count;++j)
			if (vtdOverlap(g,policy.host.ranges[j])) return false;
		for (size_t j=0;j<policy.device.count;++j)
			if (vtdOverlap(g,policy.device.ranges[j])) return false;
		for (size_t j=0;j<route.fPrior->count;++j)
			if (intersectsDmaPage(route.fPrior->pages[j].physical,g)) return false;
		for (size_t j=0;j<route.fPending.count;++j) {
			const auto& m=route.fPending.maps[j];
			if (vtdOverlap(g,{m.iova,m.pageCount*kGpuPage})
				|| vtdOverlap(g,{m.physical,m.pageCount*kGpuPage})) return false;
		}
		return true;
	};
	DmaRange selected{};
	for (unsigned j=1;j<=128;++j) {
		const DmaRange g{kVaLimit-step*j,need};
		if (usable(g)) { selected=g; break; }
	}
	if (!selected.bytes) return fail(B_NO_MEMORY);
	const auto active=[](void* c,uint64_t epoch) {
		return static_cast<NativeTranslatedDma*>(c)->irisHeld(epoch);
	};
	const auto retired=[](void* c,uint64_t epoch,const rcs_file::Ticket& t) {
		auto& r=*static_cast<NativeTranslatedDma*>(c);
		auto& b=r.fIrisBorrow;
		return r.irisHeld(epoch) && b.retired(b.executor,epoch,t) && r.irisHeld(epoch);
	};
	const auto iris=fIris.reserve({&route,e,selected,route.fAperture,policy,
		route.fPrior,fDomain.walk,valid,active,restored,retired},
		route.fPending,tables,inputs,outputs,pat);
	if (iris!=B_OK) return fail(iris);
	if (!current() || !route.matchPrior()) return fail(B_NOT_ALLOWED);
#endif
	copy.frames=&fDesktop;
	return true;
}
#endif
status_t NativeFrameArena::stage(uint64_t e,const FrameList& list,FrameKey& key,RingTails& tails)
{
	key={}; tails={};
	if (!fReady || fStaged || e!=fDomain.epoch) return B_NOT_ALLOWED;
	if (!current()) { fReady=false; return B_NOT_ALLOWED; }
	auto* ring=reinterpret_cast<uint32_t*>(fCopy.global[0].cpu);
	if (!fQueue.stage(e,0,list,ring,kGpuPage/4,tails,key)) return B_BAD_VALUE;
	fStaged=true;
	if (current()) return B_OK;
	fReady=false;
	cancel(key);
	key={}; tails={};
	return B_NOT_ALLOWED;
}
bool NativeFrameArena::cancel(FrameKey key)
{
	if (!fStaged || !fQueue.cancel(key)) return false;
	memset(fCopy.global[0].cpu,0,kGpuPage);
	fStaged=false;
	return true;
}
status_t NativeFrameArena::close()
{
	if (fStaged) return B_BUSY;
	fReady=false;
#ifdef N150_DESKTOP_SESSION
#ifdef N150_DESKTOP_VCS
#ifdef N150_DESKTOP_IRIS
	if (fIris.discard()!=B_OK) return B_BUSY;
#endif
	if (fVcs.discard()!=B_OK) return B_BUSY;
#endif
#ifdef N150_DESKTOP_RCS
	if (fRcs.discard()!=B_OK) return B_BUSY;
#endif
	if (fShadow>=0) {
		if (delete_area(fShadow)!=B_OK) return B_BUSY;
		fShadow=-1;
		fDesktop={};
	}
#endif
	if (fImage.discard()!=B_OK) return B_BUSY;
	for (unsigned i=3;i>0;--i) {
		auto& a=fAreas[i-1];
		if (a<0) continue;
		if (delete_area(a)!=B_OK) return B_BUSY;
		a=-1;
	}
	return releaseUnpublishedCopy(fCopy);
}
}
