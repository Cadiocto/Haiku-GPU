// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VTD_MAP_PLAN_H
#define RENKU_RUN002_VTD_MAP_PLAN_H
#include "VtdSecondLevel.h"
namespace n150_copy {
struct VtdMapPlan {
	static constexpr unsigned kCapacity=224;
	VtdSlMap maps[kCapacity]{};
	size_t count=0;
};
inline bool vtdRange(DmaRange r,uint64_t limit)
{
	return r.start && r.bytes && !((r.start|r.bytes)&4095)
		&& r.start<limit && r.bytes<=limit-r.start;
}
inline bool vtdOverlap(DmaRange a,DmaRange b)
{
	return a.start<b.start+b.bytes && b.start<a.start+a.bytes;
}
// Host exclusions (not PTEs) can union overlaps to keep the independent
// BARs, stolen and fragmented scanout reservation within the native limit.
template<size_t Capacity>
inline bool protectVtdRange(DmaRange (&list)[Capacity],size_t& count,DmaRange in,uint64_t limit)
{
	if (!vtdRange(in,limit) || count>Capacity) return false;
	for (size_t j=0;j<count;) {
		const auto r=list[j];
		if (!vtdOverlap(r,in)) { ++j; continue; }
		const auto start=r.start<in.start?r.start:in.start;
		const auto end=r.start+r.bytes>in.start+in.bytes?r.start+r.bytes:in.start+in.bytes;
		in={start,end-start};
		list[j]=list[--count];
		j=0;
	}
	if (count==Capacity) return false;
	list[count++]=in;
	return true;
}
// Previously identity-routed display/RMRR keep the same exact locations.
// Overlap is permitted only for preserved identity mappings and collapsed
// into the union; private job pages are always disjoint, page by page.
inline bool preserveIdentity(VtdMapPlan& p,DmaRange in)
{
	if (!vtdRange(in,kVaLimit) || in.bytes/kGpuPage>UINT32_MAX
		|| p.count>=VtdMapPlan::kCapacity) return false;
	size_t pos=0;
	while (pos<p.count) {
		const auto& m=p.maps[pos];
		if (m.iova!=m.physical || m.access!=VtdAccess::ReadWrite) return false;
		const auto end=m.iova+uint64_t(m.pageCount)*kGpuPage;
		if (end>=in.start) break;
		++pos;
	}
	size_t stop=pos;
	auto end=in.start+in.bytes;
	while (stop<p.count && p.maps[stop].iova<=end) {
		const auto& m=p.maps[stop++];
		if (m.iova!=m.physical || m.access!=VtdAccess::ReadWrite) return false;
		if (m.iova<in.start) in.start=m.iova;
		const auto mEnd=m.iova+uint64_t(m.pageCount)*kGpuPage;
		if (mEnd>end) end=mEnd;
	}
	if ((end-in.start)/kGpuPage>UINT32_MAX) return false;
	if (pos==stop) {
		for (size_t i=p.count;i>pos;--i) p.maps[i]=p.maps[i-1];
		++p.count;
	} else {
		for (size_t i=stop;i<p.count;++i) p.maps[pos+1+i-stop]=p.maps[i];
		p.count-=stop-pos-1;
	}
	p.maps[pos]={in.start,in.start,VtdAccess::ReadWrite,uint32_t((end-in.start)/kGpuPage)};
	return true;
}
inline bool appendVtdPrivate(VtdMapPlan& p,uint64_t iova,uint64_t pa,VtdAccess access=VtdAccess::ReadWrite)
{
	if ((access!=VtdAccess::Read && access!=VtdAccess::ReadWrite)
		|| p.count>=VtdMapPlan::kCapacity || !vtdRange({iova,kGpuPage},kVaLimit)
		|| !vtdRange({pa,kGpuPage},UINT64_C(1)<<52) || iova==pa) return false;
	size_t pos=0;
	for (size_t i=0;i<p.count;++i) {
		const auto& m=p.maps[i];
		const auto bytes=uint64_t(m.pageCount)*kGpuPage;
		if (vtdOverlap({iova,kGpuPage},{m.iova,bytes}) || vtdSlContainsPage(m,pa))
			return false;
		pos+=m.iova<iova;
	}
	for (size_t i=p.count;i>pos;--i) p.maps[i]=p.maps[i-1];
	p.maps[pos]={iova,pa,access};
	++p.count;
	return true;
}
}
#endif
