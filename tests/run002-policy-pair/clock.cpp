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
	printf("TL07 candidate clock %u/%u: prepare, submit, cancel, busy, pending, proof, cleanup. Host only.\n",cases,cases);
}
