// SPDX-License-Identifier: MIT
// Host reference only. No MMIO or live device. Candidate != grant.
#include "../experiments/run002/GgttPlan.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;
namespace {
constexpr uint64_t window=512*kGpuPage;
struct Snapshot {
	GgttSpan span;
	uint64_t epoch, a[512], b[512];
};
enum class Status { Candidate, NoFit, Invalid, Stale };
// The trusted owner supplies a bounded, ordered list of read-authorized
// snapshots. A candidate still requires a unique grant and full revalidation.
Status pick(const Snapshot* list, size_t count, uint64_t epoch,
	uint64_t aperture, uint64_t tableBytes, GgttSpan screen,
	const GgttSpan* reserved,size_t n,GgttSpan& choice)
{
	choice={};
	if (!epoch || !list || !count || count>128 || !ggttSpan(screen)
		|| !aperture || aperture>(UINT64_C(1)<<32) || aperture%window
		|| screen.offset+screen.bytes>aperture || !tableBytes
		|| tableBytes>8*1024*1024 || tableBytes%4096
		|| screen.offset+screen.bytes>(tableBytes/8)*kGpuPage
		|| (!reserved && n) || n>64) return Status::Invalid;
	for (size_t j=0;j<n;++j) if (!ggttSpan(reserved[j])) return Status::Invalid;
	for (size_t i=0;i<count;++i) {
		const auto w=list[i].span;
		if (!ggttSpan(w) || !w.offset || w.bytes!=window || w.offset%window
			|| w.offset+window>aperture || w.offset+window>(UINT64_C(1)<<30)
			|| (w.offset+window)/kGpuPage>tableBytes/8 || overlaps(w,screen))
			return Status::Invalid;
		for (size_t j=0;j<i;++j) if (overlaps(w,list[j].span)) return Status::Invalid;
		for (size_t j=0;j<n;++j) if (overlaps(w,reserved[j])) return Status::Invalid;
		if (list[i].epoch!=epoch) return Status::Stale;
	}
	for (size_t i=0;i<count;++i) {
		bool clear[512]{};
		for (unsigned j=0;j<512;++j) {
			if (list[i].a[j]==UINT64_MAX || list[i].a[j]!=list[i].b[j])
				return Status::Stale;
			clear[j]=list[i].a[j]==0;
		}
		GgttPlan plan{};
		if (planGgtt(list[i].span,screen,reserved,n,clear,512,plan)) {
			choice=list[i].span;
			return Status::Candidate;
		}
	}
	return Status::NoFit;
}
}
int main()
{
	static Snapshot s[2]{};
	constexpr GgttSpan screen{0,4800*1920};
	constexpr uint64_t aperture=128*window, table=8u<<20;
	s[0].span={127*window,window}; s[1].span={126*window,window};
	s[0].epoch=s[1].epoch=7;
	for (unsigned i=0;i<512;++i) s[0].a[i]=s[0].b[i]=i*73%512<231?1:2;
	GgttSpan w{};
	auto check=[&](Status expect,size_t count=2) {
		assert(pick(s,count,7,aperture,table,screen,nullptr,0,w)==expect);
		if (expect!=Status::Candidate) assert(!w.offset && !w.bytes);
	};
	check(Status::NoFit,1);
	check(Status::Candidate); assert(w.offset==126*window);
	s[1].a[0]=1; check(Status::Stale);
	s[1].b[0]=s[1].a[0]=UINT64_MAX; check(Status::Stale);
	s[1].b[0]=s[1].a[0]=0;
	s[0].epoch=6; check(Status::Stale); s[0].epoch=7;
	const auto alt=s[1].span;
	assert(pick(s,2,7,aperture,table,screen,&alt,1,w)==Status::Invalid && !w.bytes);
	s[1].span=s[0].span; check(Status::Invalid);
	s[1].span={window,window}; check(Status::Invalid);
	s[1].span={aperture,window}; check(Status::Invalid);
	s[1].span=alt;
	for (unsigned j=0;j<512;++j) s[1].a[j]=s[1].b[j]=j%4==3?2:0;
	check(Status::NoFit);
	for (unsigned j=0;j<512;++j) s[1].a[j]=s[1].b[j]=j<6?0:2;
	check(Status::NoFit);
	s[1].a[511]=s[1].b[511]=0; check(Status::Candidate);
	assert(w.offset==alt.offset);
	s[1].a[511]=s[1].b[511]=2; check(Status::NoFit);
	puts("PASS TL05 13 synthetic selection checks, no lease, no hardware");
}
