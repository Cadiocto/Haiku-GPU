// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PRESENT_WINDOW_H
#define RENKU_RUN002_PRESENT_WINDOW_H
#include <stdint.h>

enum class Run002PresentDecision { OnTime, Wait, Early, Late, Invalid };
inline Run002PresentDecision Run002PresentWindow(int64_t at,int64_t now,int64_t maxLate,
	bool offline,int64_t& wait)
{
	wait=0;
	if (offline) return Run002PresentDecision::OnTime;
	if (now<0 || at<0 || maxLate<=0) return Run002PresentDecision::Invalid;
	if (at<=now)
		return now-at>=maxLate ? Run002PresentDecision::Late : Run002PresentDecision::OnTime;
	wait=at-now;
	// Never present an early buffer as on-time, even inside the scheduling
	// tolerance. The event thread may do only a short bounded wait.
	if (wait>3000) return Run002PresentDecision::Early;
	return Run002PresentDecision::Wait;
}
#endif
