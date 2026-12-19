// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_FRAME_CLOCK_H
#define RENKU_RUN002_FRAME_CLOCK_H

#include <stdint.h>

// Absolute software pacing only. No reported timestamp here denotes a
// hardware vblank. Re-anchor after long stalls so a stale deadline cannot
// cause a burst of immediate presents. Nominal timings are in microseconds.
inline int64_t
Run002TimerDue(int64_t beforeWait, int64_t next, int64_t interval,
	bool justLostRetrace, bool timedOut)
{
	if (beforeWait < 0 || interval <= 0 || beforeWait > INT64_MAX - interval)
		return 0;
	if ((justLostRetrace || timedOut) && next < beforeWait + interval)
		return beforeWait + interval;
	return next;
}

inline int64_t
Run002NextTimerFrame(int64_t due, int64_t now, int64_t interval)
{
	if (now < 0 || interval <= 0 || now > INT64_MAX - interval)
		return 0;
	// Normal scheduler jitter does not move the clock's phase. Time spent
	// late by half a frame or more re-anchors at the actual wake.
	if (due > 0 && due <= now && now - due < interval - interval/2
		&& due <= INT64_MAX - interval)
		return due + interval;
	return now + interval;
}
#endif
