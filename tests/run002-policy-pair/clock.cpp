// SPDX-License-Identifier: MIT
// Compile the actual one-shot loop with a synthetic owner. Time changes at
// named transitions, never by counting internal calls to system_time().
#include "CandidateBootExercise.cpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>

bool gKernelShutdown;
static uint64_t now;
uint64_t system_time() { return now; }
namespace {
struct Owner {
	uint64_t submitTime=200,entry=220,next=230,deadline=0;
	JobStatus first=JobStatus::Pending,cancelStatus=JobStatus::Cancelled;
	unsigned polls=0,submits=0,cancels=0,prepares=0;
	const char* reason=nullptr;
	bool stalled=false;
	void traceBoot(uint64_t floor) { assert(floor==now); }
	JobStatus prepare(uint64_t,Pattern) {
		++prepares;
		now=submitTime;
		return JobStatus::Ready;
	}
	void rejectStart(const char* why,int32_t error) {
		assert(!reason && error!=B_OK);
		reason=why;
	}
	JobStatus cancel(uint64_t) {
		assert(reason && !submits && !polls);
		++cancels;
		return cancelStatus;
	}
	JobStatus submit(uint64_t,uint64_t limit,uint64_t floor) {
		assert(limit==submitTime+90000 && floor==submitTime);
		deadline=limit;
		++submits;
		now=entry;
		return JobStatus::Submitted;
	}
	JobStatus poll(Check&,const uint64_t* observed) {
		assert(observed && *observed==now);
		++polls;
		if (first!=JobStatus::Busy && (*observed<submitTime || *observed>=deadline))
			return JobStatus::Quarantine;
		if (stalled || polls==1) {
			now=next;
			return first;
		}
		assert(polls==2 && *observed==next);
		return JobStatus::Verified;
	}
};
unsigned cases;
JobStatus run(Owner& owner,uint64_t prepare=150,uint64_t started=100) {
	now=prepare;
	PhaseTimes t{};
	t.start=started;
	Check check{};
	bool submitted=false;
	const auto result=verifyPair(owner,1,{},check,submitted,t);
	assert(submitted==(owner.submits==1) && owner.submits<=1);
	++cases;
	return result;
}
}

int main()
{
	for (auto bad:{uint64_t(0),uint64_t(99),uint64_t(INT64_MAX)+1,UINT64_MAX}) {
		Owner o;
		assert(run(o,bad)==JobStatus::Blocked && o.reason && !o.prepares && !o.submits);
	}
	for (auto stamp:{uint64_t(149),uint64_t(INT64_MAX)-89999,UINT64_MAX}) {
		for (auto status:{JobStatus::Cancelled,JobStatus::CleanupPending,JobStatus::Busy}) {
			Owner o;
			o.submitTime=stamp;
			o.cancelStatus=status;
			assert(run(o)==status && o.cancels==1 && !strcmp(o.reason,"submit_clock"));
		}
	}
	{
		Owner o;
		gKernelShutdown=true;
		assert(run(o)==JobStatus::Cancelled && o.cancels==1 && !strcmp(o.reason,"shutdown"));
		gKernelShutdown=false;
	}
	for (auto retry:{JobStatus::Busy,JobStatus::Pending}) {
		for (auto scenario:{0,1,2,3,4}) {
			Owner o;
			o.first=retry;
			if (scenario==1) o.next=o.entry-1;
			if (scenario==2) o.entry=o.submitTime+90000;
			if (scenario==3) o.entry=o.submitTime-1;
			if (scenario==4) { o.stalled=true; o.next=o.entry; }
			assert(run(o)==(scenario ? JobStatus::Quarantine:JobStatus::Verified));
			assert(o.polls==(scenario==4 ? 1000u : scenario ? 1u:2u));
		}
	}
	for (auto delta:{89999,90000,90001}) {
		PhaseTimes t{100,150,200,215,200000,200+uint64_t(delta)};
		assert(t.validProof(300000)==(delta==89999));
		++cases;
	}
	for (auto scenario:{0,1,2,3,4}) {
		PhaseTimes t{100,150,200,215,900,450};
		uint64_t stop=901;
		if (scenario==0) stop=899;
		if (scenario==1) t.returned=449;
		if (scenario==2) t.proved=t.poll=t.submit;
		if (scenario==3) t.proved=0;
		if (scenario==4) stop=UINT64_MAX;
		assert(!t.validProof(stop));
		++cases;
	}
	assert(cases==32);
	// The production receipt predicate requires both views of the grant
	// even when neither the caller nor the report supplied an index.
	PrepareDiagnostic ok{};
	ok.preflight="ready";
	auto& w=ok.windows;
	w.allowed=w.tried=w.ranges=1;
	w.first=w.selected=w.observations[0].index=8;
	w.source="kernel";
	w.allocation="issued";
	w.reserve="held";
	w.inventory=512; w.eligible=w.pages=7;
	w.observations[0].stats=ok.window={GgttProbe::Ready,512,7,505,0,0,4,0};
	ok.receipt={1,7,8,127};
	GgttOffer grant{};
	grant.epoch=71; grant.serial=1; grant.count=1; grant.index[0]=8;
	grant.inventory=512; grant.eligible=7; grant.until=500000; grant.remainingUs=1;
	assert(ok.matchesGrant(grant,127));
	for (unsigned i=0;i<24;++i) {
		auto d=ok;
		auto o=grant;
		switch (i) {
			case 0: d.windows.selected=0; break;
			case 1: d.windows.pages=0; break;
			case 2: d.windows.pages=6; break;
			case 3: d.windows.source=nullptr; break;
			case 4: d.windows.allocation="no_owner"; break;
			case 5: d.windows.ranges=0; break;
			case 6: d.windows.observations[0].index=9; break;
			case 7: d.receipt.restored=6; break;
			case 8: d.receipt.loads=0; break;
			case 9: d.receipt.loads=2; break;
			case 10: d.receipt.index=9; break;
			case 11: d.receipt.limit=8; break;
			case 12: o.serial=0; break;
			case 13: o.remainingUs=0; break;
			case 14: d.windows.eligible=o.eligible=511; break;
			case 15: d.windows.inventory=o.inventory=1024; break;
			case 16: d.windows.selected=d.receipt.index=0; break;
			case 17: d.windows=decltype(d.windows){}; break;
			case 18: d.windows.observations[0].stats.metadata=1; break;
			case 19: d.window.unstable=1; break;
			case 20: d.windows.reserve="retained"; break;
			case 21: o.epoch=0; break;
			case 22: d.reason="stale_grant"; break;
			case 23: d.receipt=decltype(d.receipt){}; break;
		}
		assert(!d.matchesGrant(o,127));
	}
	printf("PASS TL08 kernel receipt 24/24 missing or contradictory fields refused\n");
	printf("TL07 candidate clock %u/%u: prepare, submit, cancel, busy, pending, proof, cleanup. Host only.\n",cases,cases);
}
