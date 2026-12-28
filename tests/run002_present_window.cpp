// SPDX-License-Identifier: MIT
#include "../experiments/run002/media/Run002PresentWindow.h"
#include <assert.h>
#include <stdio.h>

static constexpr int64_t kHorizon=1LL<<23;

static void queueTimeTests()
{
	// Use a wider independent reference so even sums beyond INT64_MAX
	// are defined. INT64_MAX is the reserved infinite time.
	const int64_t edge[]={INT64_MIN,-1,0,1,500,8000,kHorizon-1,kHorizon,
		kHorizon+1,2*kHorizon,INT64_MAX-kHorizon,INT64_MAX-1,INT64_MAX};
	int cases=0,starts=0;
	for (auto pts:edge) for (auto now:edge)
	for (auto event:edge) for (auto scheduling:edge) {
		const __int128 wake=__int128(pts)+event+scheduling;
		const bool valid=pts>=0 && now>=0 && event>=0 && scheduling>=0
			&& wake<INT64_MAX && wake>__int128(now)-kHorizon
			&& wake<__int128(now)+kHorizon;
		int64_t out=-1;
		const bool accepted=Run002QueueTime(pts,now,event,scheduling,out);
		assert(accepted==valid && out==(valid ? wake : -1));
		++cases;
	}
	for (auto real:edge) for (auto video:edge) for (auto audio:edge)
	for (auto initial:edge) for (auto scheduling:edge) {
		const __int128 lead=__int128(video>audio ? video : audio)+initial+scheduling;
		const bool valid=real>=0 && video>=0 && audio>=0 && initial>=0
			&& scheduling>=0 && lead<kHorizon && real+lead<INT64_MAX;
		int64_t out=-9;
		assert(Run002StartTime(real,video,audio,initial,scheduling,out)==valid);
		assert(out==(valid ? real+lead : -9));
		++starts;
	}
	// A second-stage refusal must not leak the intermediate start time.
	int64_t alias=1;
	assert(!Run002StartTime(alias,10,20,30,kHorizon-50,alias) && alias==1);
	assert(Run002StartTime(alias,10,20,30,kHorizon-51,alias) && alias==kHorizon);
	printf("PASS queue horizon %d keys, %d starts, outputs stable on refusal\n",
		cases,starts);
}

int main()
{
	queueTimeTests();
	using D=Run002PresentDecision;
	int64_t wait=-1;
	constexpr int64_t pts=100000;
	int64_t wake=0;
	assert(Run002QueueTime(pts,0,500,8000,wake) && wake==108500);
	assert(!Run002QueueTime(pts,-1,0,0,wake));
	assert(!Run002QueueTime(INT64_MIN,0,0,0,wake));
	assert(!Run002QueueTime(pts,0,-1,0,wake));
	assert(!Run002QueueTime(pts,0,0,-1,wake));
	assert(!Run002QueueTime(pts,0,INT64_MAX,0,wake));
	assert(!Run002QueueTime(INT64_MAX-8,INT64_MAX-20,4,4,wake));
	assert(Run002QueueTime(INT64_MAX-9,INT64_MAX-20,4,4,wake) && wake==INT64_MAX-1);
	assert(!Run002QueueTime(1<<23,0,0,0,wake));
	assert(Run002QueueTime((1<<23)-1,0,0,0,wake));
	assert(Run002StartTime(pts,5000,35000,3000,8000,wake) && wake==146000);
	assert(Run002StartTime(pts,35000,5000,3000,8000,wake) && wake==146000);
	assert(!Run002StartTime(pts,35000,-1,0,0,wake));
	assert(!Run002StartTime(INT64_MAX-2,1,1,1,1,wake));
	assert(Run002PresentWindow(pts,pts-3001,20000,false,wait)==D::Early);
	assert(Run002PresentWindow(pts,pts-3000,20000,false,wait)==D::Wait && wait==3000);
	assert(Run002PresentWindow(pts,pts-1,20000,false,wait)==D::Wait && wait==1);
	assert(Run002PresentWindow(pts,pts,20000,false,wait)==D::OnTime && wait==0);
	assert(Run002PresentWindow(pts,pts+19999,20000,false,wait)==D::OnTime);
	assert(Run002PresentWindow(pts,pts+20000,20000,false,wait)==D::Late);
	assert(Run002PresentWindow(INT64_MAX,0,20000,false,wait)==D::Early);
	assert(Run002PresentWindow(INT64_MIN,INT64_MAX,20000,false,wait)==D::Invalid);
	assert(Run002PresentWindow(INT64_MIN,0,0,true,wait)==D::OnTime && wait==0);
	for (int i=1;i<=36000;++i) {
		const int64_t t=(int64_t(i)*1001000000+30000)/60000;
		assert(Run002PresentWindow(t,t-1,20000,false,wait)==D::Wait);
		assert(Run002PresentWindow(t,t,20000,false,wait)==D::OnTime);
		assert(Run002PresentWindow(t,t+20000,20000,false,wait)==D::Late);
	}
	puts("PASS: MediaPlayer early/on-time/late decisions, resampling bounds and offline mode");
}
