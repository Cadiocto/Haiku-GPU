// SPDX-License-Identifier: MIT
#include "../experiments/run002/app_server/Run002FrameClock.h"
#include <cassert>
#include <cstdio>
int main()
{
	constexpr int64_t period = 16667;
	int64_t next = 0, begin = 100000;
	for (unsigned i = 0; i < 3600; ++i) {
		const auto due = Run002TimerDue(begin, next, period, false, false);
		const auto wake = (due ? due : begin) + i%400;
		next = Run002NextTimerFrame(due,wake,period);
		assert(next == 100000 + (i+1)*period && next > wake);
		begin = wake + 6500; // 6.5 ms of compositor work between updates
	}
	auto due = Run002TimerDue(100000,100001,period,true,false);
	assert(due == 100000 + period);
	due = Run002TimerDue(200000,0,period,false,true);
	assert(due == 200000 + period);
	assert(Run002NextTimerFrame(due,due+4,period) == 200000 + 2*period);
	assert(Run002NextTimerFrame(due,due+3*period,period) == due+4*period);
	assert(Run002NextTimerFrame(due,due+period/2+1,period) == due+period/2+1+period);
	assert(Run002NextTimerFrame(0,INT64_MAX,period) == 0);
	assert(Run002TimerDue(INT64_MAX,0,period,true,false) == 0);
	puts("PASS: software timer phase (3600 jittered frames), missed intervals, timeout and retrace fallback");
}
