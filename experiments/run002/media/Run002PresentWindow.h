// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PRESENT_WINDOW_H
#define RENKU_RUN002_PRESENT_WINDOW_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// The consumer owns both leases until this synchronous call returns.
// shared=1 means the Media Kit buffer id matches the bitmap's buffer.
// Distinct mappings of that same buffer need not have equal addresses.
using Run002BitmapStage = int (*)(void*, size_t, const void*, size_t, int);

inline int Run002CpuBitmapStage(void* dest, size_t bytes, const void* src,
	size_t used, int shared)
{
	if (!dest || !src || !bytes || used < bytes || bytes > PTRDIFF_MAX)
		return 0;
	if (shared == 1)
		return 1;
	const uintptr_t a = reinterpret_cast<uintptr_t>(dest);
	const uintptr_t b = reinterpret_cast<uintptr_t>(src);
	if (shared != 0 || bytes > UINTPTR_MAX - a || bytes > UINTPTR_MAX - b
		|| (a < b + bytes && b < a + bytes))
		return 0;
	memcpy(dest, src, bytes);
	return 1;
}

#if defined(RUN002_PLAYER_CONSUMER) || defined(RUN002_PLAYER_TEST_DSO)
#include <dlfcn.h>
#if defined(RUN002_PLAYER_CONSUMER)
#include <FindDirectory.h>
#include <Path.h>
#endif

inline Run002BitmapStage Run002FindBitmapStage()
{
#if defined(RUN002_PLAYER_CONSUMER)
	BPath path;
	if (find_directory(B_SYSTEM_LIB_DIRECTORY, &path) != B_OK
		|| path.Append("n150-va-worker.so") != B_OK)
		return Run002CpuBitmapStage;
	const char* name = path.Path();
#else
	// Isolated Linux test directory, never used in MediaPlayer.
	const char* name = "./n150-va-worker.so";
#endif
	void* image = dlopen(name, RTLD_NOW | RTLD_LOCAL);
	if (!image)
		return Run002CpuBitmapStage;
	auto stage = reinterpret_cast<Run002BitmapStage>(
		dlsym(image, "n150_va_stage_bitmap_v1"));
	if (!stage) {
		dlclose(image);
		return Run002CpuBitmapStage;
	}
	// Keep the successful image loaded for the lifetime of the process.
	return stage;
}

inline Run002BitmapStage Run002BitmapWorker()
{
	// Resolve during Connected(), before accepting buffers.
	static const Run002BitmapStage stage = Run002FindBitmapStage();
	return stage;
}
#else
inline Run002BitmapStage Run002BitmapWorker() { return Run002CpuBitmapStage; }
#endif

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
