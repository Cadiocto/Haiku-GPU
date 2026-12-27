// SPDX-License-Identifier: MIT
#include "../experiments/run002/media/Run002PresentWindow.h"
#include <assert.h>
#include <stdio.h>
int main()
{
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
