// SPDX-License-Identifier: MIT
#include "../experiments/run002/media/Run002PresentWindow.h"
#include <assert.h>
#include <stdio.h>
int main()
{
	using D=Run002PresentDecision;
	int64_t wait=-1;
	constexpr int64_t pts=100000;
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
