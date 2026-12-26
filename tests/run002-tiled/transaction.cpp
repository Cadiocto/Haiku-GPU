// SPDX-License-Identifier: MIT
#include "RenderTransaction.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace n150_copy;
using S=JobStatus;
namespace {
struct Test {
	S ready=S::Ready,posted=S::Submitted,polled=S::Verified,stopped=S::Cancelled;
	uint64_t proof=22;
	unsigned prepare=0,send=0,cancels=0,polls=0,waits=0,busy=0,shutdownAt=0,checks=0;
	uint64_t start=0,lastEntry=0;
	TransitionClock clock;
	S prepareBlt(uint64_t,const BltRequest&,const void*,void*) { ++prepare; return ready; }
	S submit(uint64_t,uint64_t limit,uint64_t floor) {
		assert(++send==1 && floor==clock.last() && limit-floor==90000);
		start=floor;
		return posted;
	}
	S cancel(uint64_t) { assert(++cancels==1); return stopped; }
	S poll(Check&,const uint64_t* entry) {
		assert(entry && *entry>=start && *entry>=lastEntry && *entry<start+90000);
		lastEntry=*entry;
		return ++polls<=busy ? S::Busy:polled;
	}
	uint64_t proofClock() const { return proof; }
	S run(std::vector<int64_t> times={10,20,21,23}) {
		size_t i=0;
		return renderTransaction(*this,clock,1,{},nullptr,nullptr,
			[&] { return times[i<times.size() ? i++:times.size()-1]; },
			[&] { return ++checks==shutdownAt; },[&] { ++waits; });
	}
};
}
int main()
{
	for (auto bad:{-100LL,-1LL,0LL}) {
		Test a;
		assert(a.run({bad})==S::Blocked && !a.prepare);
		Test b;
		assert(b.run({1,bad})==S::Cancelled && !b.send && b.cancels==1);
		Test c;
		assert(c.run({10,20,bad})==S::Quarantine && !c.polls && c.send && c.cancels==1);
	}
	for (int64_t invalid:{int64_t(9),INT64_MAX-89999,INT64_MAX}) {
		Test t;
		assert(t.run({10,invalid})==S::Cancelled && !t.send && t.cancels==1);
	}
	Test lost;
	lost.stopped=S::CleanupPending;
	assert(lost.run({10,1})==S::Quarantine && !lost.send && lost.cancels==1);
	Test first;
	assert(first.run()==S::Verified && first.polls==1 && !first.cancels && first.clock.last()==23);
	assert(first.run({22})==S::Blocked && first.prepare==1);
	for (auto bad:{19,90020,90021}) {
		Test t;
		assert(t.run({10,20,bad})==S::Quarantine && !t.polls && t.cancels==1);
	}
	Test last;
	last.proof=90019;
	assert(last.run({10,20,90019,90022})==S::Verified);
	for (auto bad:{0,19,20,90020,90021}) {
		Test t;
		t.proof=bad;
		assert(t.run()==S::Quarantine && t.polls==1 && !t.cancels);
	}
	Test back;
	assert(back.run({10,20,21,21})==S::Quarantine);
	Test reentrant;
	reentrant.busy=1;
	assert(reentrant.run({10,20,21,20,22})==S::Quarantine && reentrant.polls==1 && reentrant.cancels==1);
	Test retry;
	retry.busy=1;
	assert(retry.run({10,20,21,22,23})==S::Verified && retry.polls==2 && retry.waits==1);
	for (auto state:{S::Busy,S::Pending}) {
		Test t;
		t.polled=state;
		assert(t.run()==S::Quarantine && t.polls==1000 && t.waits==999 && t.cancels==1);
	}
	for (unsigned i=1;i<=4;++i) {
		Test t;
		t.shutdownAt=i;
		assert(t.run()==(i==1?S::Blocked:i==2?S::Cancelled:S::Quarantine));
		assert(t.send==unsigned(i>2) && t.cancels==unsigned(i==2 || i==3));
	}
	Test wrongPhase;
	wrongPhase.ready=S::Verified;
	assert(wrongPhase.run()==S::Quarantine && !wrongPhase.send);
	Test wrongSubmit;
	wrongSubmit.posted=S::Verified;
	assert(wrongSubmit.run()==S::Quarantine && !wrongSubmit.polls);
	Test refused;
	refused.posted=S::Blocked;
	assert(refused.run()==S::Cancelled && refused.cancels==1 && !refused.polls);
	Test ambiguous;
	ambiguous.posted=S::PublicationUncertain;
	assert(ambiguous.run()==S::PublicationUncertain && !ambiguous.polls && !ambiguous.cancels);
	Test mismatch;
	mismatch.polled=S::Mismatch;
	assert(mismatch.run()==S::Mismatch);
	Test late;
	late.polled=S::CleanupPending;
	assert(late.run()==S::CleanupPending && !late.cancels);
	puts("PASS TL09 render service signed clocks, rollback, shutdown, bounded polls, proof, client detach");
}
