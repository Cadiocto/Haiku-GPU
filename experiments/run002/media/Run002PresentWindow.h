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

// MediaEventLooper subtracts both latencies in RealTimeFor(). Compensate
// in the queue key only. Keep real-time input within half of the 24-bit
// delta supported by a drifting BTimeSource (the other half is headroom
// for the age of the last clock publication). Offline bypasses this path.
inline bool Run002QueueTime(int64_t at, int64_t now, int64_t event,
	int64_t scheduling, int64_t& wake)
{
	if (at<0 || now<0 || event<0 || scheduling<0
		|| event>INT64_MAX-at || scheduling>=INT64_MAX-at-event)
		return false;
	// A stale buffer can cross the same horizon in the other direction.
	// Both values are nonnegative, so signed subtraction cannot overflow.
	const int64_t candidate=at+event+scheduling;
	const int64_t delta=candidate-now;
	constexpr int64_t horizon=int64_t(1)<<23;
	if (delta<=-horizon || delta>=horizon)
		return false;
	wake=candidate;
	return true;
}

inline bool Run002StartTime(int64_t real, int64_t video, int64_t audio,
	int64_t initial, int64_t scheduling, int64_t& start)
{
	if (real<0 || audio<0 || video<0 || initial<0 || scheduling<0)
		return false;
	int64_t base;
	return Run002QueueTime(real,real,video>audio ? video : audio,initial,base)
		&& Run002QueueTime(base,real,0,scheduling,start);
}
#endif
