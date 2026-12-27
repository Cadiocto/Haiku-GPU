// SPDX-License-Identifier: MIT
// consumer.inc is generated from the pinned in-tree consumer test and patch.
#include "consumer.inc"

static constexpr int64_t kHorizon=1LL<<23;

static void boundaries(bool original)
{
	// Use a wider independent reference so even sums beyond INT64_MAX
	// are defined. INT64_MAX is the reserved infinite time.
	const int64_t edge[]={INT64_MIN,-1,0,1,500,8000,kHorizon-1,kHorizon,
		kHorizon+1,2*kHorizon,INT64_MAX-kHorizon,INT64_MAX-1,INT64_MAX};
	int cases=0,stale=0,changed=0;
	for (auto pts:edge) for (auto now:edge)
	for (auto event:edge) for (auto scheduling:edge) {
		const __int128 wake=__int128(pts)+event+scheduling;
		const bool valid=pts>=0 && now>=0 && event>=0 && scheduling>=0
			&& wake<INT64_MAX && wake>__int128(now)-kHorizon
			&& wake<__int128(now)+kHorizon;
		int64_t out=-1;
		const bool accepted=Run002QueueTime(pts,now,event,scheduling,out);
		if (accepted && !valid) {
			assert(original && wake<=__int128(now)-kHorizon);
			++stale;
		} else assert(accepted==valid);
		if (accepted) assert(out==wake);
		else if (out!=-1) ++changed;
		++cases;
	}
	assert(original ? stale>0 && changed>0 : stale==0 && changed==0);
	printf("QueueTime cases=%d stale_admitted=%d changed_on_failure=%d\n",
		cases,stale,changed);

	int64_t start=-1;
	assert(!Run002StartTime(1,10,20,30,kHorizon-50,start));
	assert(start==(original ? kHorizon+1 : -1));
	assert(Run002StartTime(1,10,20,30,kHorizon-51,start));
	assert(start==kHorizon);
}

static void consumer(bool original)
{
	VideoConsumer v;
	BBuffer b;
	const auto lead=v.eventLatency+estimate_max_scheduling_latency();
	const int64_t now=3*kHorizon;
	v.source.time=now;
	int stale=0;
	for (const int64_t delta:{-2*kHorizon,-kHorizon,-kHorizon+1,int64_t(0),
			kHorizon-1,kHorizon,kHorizon+1}) {
		const auto at=now+delta-lead;
		const auto releases=b.releases, drops=v.manager.drops;
		v.BufferReceived(b.claim(9,at));
		const bool queued=delta<kHorizon && (original || delta>-kHorizon);
		assert(v.pending.events.size()==size_t(queued) && b.held==queued);
		assert(b.header.start_time==at && v.manager.drops==drops+!queued);
		assert(b.releases==releases+!queued);
		if (queued) {
			const auto& e=v.pending.events.front();
			assert(e.event_time==now+delta && e.pointer==&b && e.data==0);
			if (delta<=-kHorizon) ++stale;
			v.pending.FlushEvents(0,BTimedEventQueue::B_ALWAYS,true,
				BTimedEventQueue::B_HANDLE_BUFFER);
		}
		assert(!b.held && b.releases==releases+1);
	}
	assert(!v.target.shown && stale==(original ? 2 : 0));
	// Offline mode still accepts arbitrary timestamps without a clock.
	v.mode=B_OFFLINE;
	v.clock=nullptr;
	v.BufferReceived(b.claim(9,-1));
	assert(v.pending.events.size()==1 && v.pending.events.front().event_time==-1);
	v.DeleteBuffers();
	assert(!b.held && b.releases==8 && v.pending.events.empty());
	printf("BufferReceived stale_queued=%d recycled=%d drops=%d\n",
		stale,b.releases,v.manager.drops);
}

int main(int argc,char** argv)
{
	assert(argc==2);
	const bool original=!strcmp(argv[1],"original");
	assert(original || !strcmp(argv[1],"candidate"));
	boundaries(original);
	consumer(original);
}
