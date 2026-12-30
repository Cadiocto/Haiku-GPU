// SPDX-License-Identifier: MIT
#ifndef N150_PLAYBACK_TRACE_H
#define N150_PLAYBACK_TRACE_H

#include <OS.h>
#include <Referenceable.h>
#include <new>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

// One optional trace per controller. Nodes acquire a reference before
// registration. No I/O, allocation, or lock in the real-time callbacks.
// The final owner prints only after every producer has released its lease.
class N150PlaybackTrace : public BReferenceable {
public:
	static N150PlaybackTrace* Create()
	{
		const char* value = getenv("RENKU_N150_AV_TRACE");
		if (!value || strcmp(value, "1") != 0)
			return NULL;
		const uint64_t limit = Rate() ? 65536 : 16384;
		auto* rows = new (std::nothrow) Row[limit];
		if (!rows)
			return NULL;
		auto* trace = new (std::nothrow) N150PlaybackTrace(rows, limit);
		if (!trace)
			delete[] rows;
		return trace;
	}

	// Set once before creating any media nodes in the isolated --suite-av process.
	static unsigned& Rate() { static unsigned rate = 0; return rate; }
	static bool& Suite() { static bool active = false; return active; }
	static int64_t& AudioFrame() { static thread_local int64_t frame = -1; return frame; }
	static int64_t& VideoPTS() { static thread_local int64_t pts = -1; return pts; }

	template<typename Visitor>
	bool ReadFinal(Visitor& visitor) const
	{
		// The caller joined the controller and no other reader or node
		// may still be using this object.
		if (CountReferences() != 1)
			return false;
		const uint64_t count = __atomic_load_n(&fCount, __ATOMIC_ACQUIRE);
		if (count > kLimit)
			return false;
		for (uint64_t i = 0; i < count; ++i) {
			const auto& row = fRows[i];
			visitor(row.type, row.source, row.pts, row.duration, row.observed, row.detail);
		}
		return true;
	}

	// The private resampler/adapter chain reads the track synchronously
	// on the audio producer thread. A cache miss can pad only part of
	// one output buffer, so exclude the complete span from correlation.
	static bool& CacheMiss()
	{
		static thread_local bool missing = false;
		return missing;
	}

	void Record(const char* type, int64_t source = -1, int64_t pts = -1,
		int64_t duration = 0, int64_t observed = -1, int64_t detail = 0)
	{
		const uint64_t slot = __atomic_fetch_add(&fCount, 1, __ATOMIC_RELAXED);
		if (slot < kLimit)
			fRows[slot] = {type, system_time(), source, pts, duration, observed, detail};
	}

	~N150PlaybackTrace()
	{
		const uint64_t count = __atomic_load_n(&fCount, __ATOMIC_ACQUIRE);
		const uint64_t kept = count < kLimit ? count : kLimit;
		const long pid = getpid();
		for (uint64_t i = 0; i < kept; ++i) {
			const Row& r = fRows[i];
			fprintf(stderr, "N150_TIMING_V1_ROW %ld %llu %llu %s %lld %lld %lld %lld %lld %lld\n",
				pid, (unsigned long long)fSerial, (unsigned long long)i, r.type,
				(long long)r.local, (long long)r.source, (long long)r.pts,
				(long long)r.duration, (long long)r.observed, (long long)r.detail);
		}
		fprintf(stderr, "N150_TIMING_V1_END %ld %llu %llu %llu\n", pid,
			(unsigned long long)fSerial, (unsigned long long)kept,
			(unsigned long long)(count - kept));
		delete[] fRows;
	}

private:
	const uint64_t kLimit;
	struct Row {
		const char* type;
		int64_t local, source, pts, duration, observed, detail;
	};
	N150PlaybackTrace(Row* rows, uint64_t limit)
		: kLimit(limit), fCount(0), fRows(rows)
	{
		static uint64_t serial = 0;
		fSerial = __atomic_add_fetch(&serial, 1, __ATOMIC_RELAXED);
		// Fault pages in before registering any real-time media nodes.
		memset(fRows, 0, sizeof(Row) * kLimit);
	}
	uint64_t fCount, fSerial;
	Row* fRows;
};
#endif
