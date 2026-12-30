// SPDX-License-Identifier: MIT
#ifndef N150_AV_MINUTE_H
#define N150_AV_MINUTE_H
#include "N150AVStats.h"

namespace n150_av {

// Use the output clock for media times. CPU and elapsed times come from
// separate kernel observations around the steady portion. Both are kept.
struct MinuteBounds {
	int64_t fps=-1, open=-1, begin=-1, end=-1, wall=-1, team=-1, busy=-1, cpus=-1;
	bool invalid=false;
	void operator()(const char* type, int64_t source, int64_t pts, int64_t duration,
		int64_t observed, int64_t detail)
	{
		if (!strcmp(type,"RATE_OPEN")) {
			if (open>=0 || pts<0) invalid=true;
			open=pts;
			fps=source;
		} else if (!strcmp(type,"RATE_START")) {
			if (begin>=0 || open<0 || pts<open || pts>INT64_MAX-60000000
				|| source<1 || source>64 || duration<0 || observed<0 || detail<0)
				invalid=true;
			begin=pts;
			cpus=source;
			wall=duration;
			team=observed;
			busy=detail;
		} else if (!strcmp(type,"RATE_END")) {
			if (begin<0 || end>=0 || pts<=begin || duration<wall || observed<team
				|| detail<busy || cpus!=source || invalid) {
				invalid=true;
				return;
			}
			end=pts;
			wall=duration-wall;
			team=observed-team;
			busy=detail-busy;
			if (wall<60000000 || wall>90000000 || team>wall*cpus+1000000
				|| busy>wall*cpus+1000000) invalid=true;
		}
	}
	bool ready() const { return !invalid && begin>=0 && end>begin; }
};

// The private AVC capture must be a single contiguous worker. Each
// numbered bitmap at the view must have a preceding retired copy. Count
// repeated or skipped views separately in Minute, never synthesize them.
struct VldMinute {
	int64_t pid=0,frames=0;
	bool closed=false,bad=false;
	static constexpr int64_t bytes=1920*1080*3/2;
	void operator()(const char* type,int64_t source,int64_t pts,int64_t size,
		int64_t observed,int64_t detail)
	{
		if (!strcmp(type,"VIEW_SYNC")) {
			if (detail<0 || detail>=frames) bad=true;
			return;
		}
		if (strncmp(type,"VLD_",4)) return;
		if (closed || source<=0 || observed<0) bad=true;
		if (!strcmp(type,"VLD_OPEN")) {
			if (pid || pts || size || detail) bad=true;
			pid=source;
		} else if (!strcmp(type,"VLD_FRAME")) {
			if (source!=pid || detail!=frames || frames>=3900 || size!=bytes
				|| pts!=((frames*1000+30)/60)*1000) bad=true;
			++frames;
		} else if (!strcmp(type,"VLD_CLOSE")) {
			if (source!=pid || detail!=frames || pts || size!=frames*bytes) bad=true;
			closed=true;
		} else bad=true;
	}
	bool complete() const { return !bad && closed && frames>3480 && frames<=3900; }
};

struct MinuteSeries {
	int64_t values[4096];
	unsigned n=0;
	int64_t maximum=0;
	void add(int64_t v)
	{
		if (n<4096) values[n++]=v;
		if (v>maximum) maximum=v;
	}
	long long percentile(unsigned level)
	{
		if (!n) return -1;
		std::sort(values,values+n);
		return values[(n*level-1)/100];
	}
};

// Replay the bounded node trace only after the workers have stopped.
// Pre-roll audio may already cover the first video timestamp in the window.
// Never match a span reserved after the corresponding view callback.
struct Minute {
	MinuteBounds bounds;
	struct Span { int64_t at, end, frame; } audio[32768];
	MinuteSeries cadence, late, skew;
	const int64_t clock;
	const unsigned fps;
	unsigned views=0, issued=0, next=0, samples=0, skipped=0, repeats=0, bad=0;
	unsigned missed=0, streak=0, longest=0, losses=0, misses=0;
	unsigned stages=0, shared=0, clocks=0, opens=0, phase=0;
	unsigned deadlines=0, lateRun=0, longestLate=0;
	int64_t firstPair=-1, lastPair=-1, covered=0, maxAudioGap=0, audioEnd=0;
	int64_t previous=-1, priorFrame=-1, first=-1, start=-1, finish=-1;
	int64_t lastClock=-1, lastReal=-1, maxClockGap=0, lastStage=-1, copied=0;
	bool invalid=false;
	Minute(int64_t id,unsigned rate) : clock(id),fps(rate) {}

	void operator()(const char* type,int64_t source,int64_t pts,int64_t duration,
		int64_t observed,int64_t detail)
	{
		if (!bounds.ready()) return;
		const auto from=bounds.begin;
		const auto to=from+60000000;
		if (!strcmp(type,"RATE_START")) phase=1;
		if (!strcmp(type,"RATE_END")) phase=2;
		if (!strcmp(type,"OPEN_RESULT") && !detail && pts>=0) ++opens;
		if (!strcmp(type,"SEEK") || !strcmp(type,"PAUSE_REQUEST")
			|| !strcmp(type,"REPLAY") || !strcmp(type,"DIRECT_RETURN")) invalid=true;
		if (phase==1) {
			if (!strcmp(type,"VIDEO_SKIP") || !strcmp(type,"BITMAP_DROP")
				|| !strcmp(type,"VIEW_MISS") || !strcmp(type,"VIDEO_ERROR")) ++losses;
			if (!strcmp(type,"AUDIO_CACHE_MISS") || !strcmp(type,"AUDIO_DROP")
				|| !strcmp(type,"AUDIO_MISS") || !strcmp(type,"AUDIO_SILENCE")) ++misses;
		}
		if (!strcmp(type,"OUTPUT_CLOCK")) {
			if (source!=clock || pts<=lastClock || duration<=lastReal || duration<=0
				|| observed<duration || observed-duration>250000 || detail!=int64_t(6+phase))
				invalid=true;
			if (lastReal>0 && duration-lastReal>maxClockGap) maxClockGap=duration-lastReal;
			lastReal=duration;
			lastClock=pts;
			if (phase==1) ++clocks;
			return;
		}
		if (source!=clock || pts<0 || observed<0) {
			if (!strcmp(type,"AUDIO_SAMPLE") || !strcmp(type,"VIEW_SYNC")
				|| !strcmp(type,"BITMAP_STAGE"))
				invalid=true;
			return;
		}
		if (!strcmp(type,"AUDIO_SAMPLE")) {
			if (duration<=0 || duration>1000000 || pts>INT64_MAX-duration
				|| detail<0 || detail>=3120000 || issued>=32768
				|| (issued && pts<audio[issued-1].end)) invalid=true;
			else {
				audio[issued++]={pts,pts+duration,detail};
				if (pts<to && pts+duration>from) {
					const int64_t left=pts>from ? pts-from : 0;
					const int64_t right=pts+duration<to ? pts+duration-from : 60000000;
					if (left-audioEnd>maxAudioGap) maxAudioGap=left-audioEnd;
					covered+=right-left;
					audioEnd=right;
					++samples;
				}
			}
			return;
		}
		if (!strcmp(type,"VIEW_SYNC") && first<0) first=observed;
		if (pts<from || pts>=to) return;
		if (!strcmp(type,"BITMAP_STAGE")) {
			if (duration<1920*1080*2 || duration>16*1024*1024 || (detail!=0 && detail!=1))
				invalid=true;
			else {
				++stages;
				lastStage=pts;
				if (detail) ++shared;
				else copied+=duration;
			}
			return;
		}
		if (strcmp(type,"VIEW_SYNC")) return;
		if (lastStage!=pts || observed<previous || views>=4096) {
			invalid=true;
			return;
		}
		lastStage=-1;
		++views;
		if (start<0) start=observed;
		if (previous>=0) {
			const auto gap=observed-previous;
			cadence.add(gap);
			if (gap>1500000/fps) {
				++missed;
				if (++streak>longest) longest=streak;
			} else streak=0;
		}
		finish=previous=observed;
		const auto delay=observed>pts ? observed-pts : 0;
		late.add(delay);
		if (delay>=(1000000+fps-1)/fps) {
			++deadlines;
			if (++lateRun>longestLate) longestLate=lateRun;
		} else lateRun=0;
		if (detail<0 || detail>=int64_t(65*fps) || detail<priorFrame) {
			++bad;
			return;
		}
		if (detail==priorFrame) ++repeats;
		if (priorFrame>=0 && detail>priorFrame+1) skipped+=unsigned(detail-priorFrame-1);
		priorFrame=detail;
		while (next<issued && audio[next].end<=pts) ++next;
		if (next<issued && audio[next].at<=pts) {
			if (firstPair<0) firstPair=pts;
			lastPair=pts;
			const auto& a=audio[next];
			const int64_t delta=detail*1000000/fps-(a.frame*1000000/48000+pts-a.at);
			skew.add(delta<0 ? -delta : delta);
		}
	}

	bool report()
	{
		if (!bounds.ready() || invalid || bounds.fps!=fps || first<bounds.open) return false;
		printf("N150_AV_MINUTE fps=%u clock=%lld publications=%u max_clock_gap_us=%lld "
			"startup_us=%lld warmup_us=%lld window_us=60000000 media_us=%lld real_us=%lld "
			"cpus=%lld player_cpu_us=%lld system_busy_us=%lld player_milli_cores=%lld "
			"system_busy_permille=%lld expected=%u views=%u view_span_us=%lld "
			"skipped_ids=%u repeated_ids=%u bad_ids=%u video_events_lost=%u "
			"audio_misses=%u samples=%u paired=%u abs_av_p95_us=%lld abs_av_p99_us=%lld "
			"sync_late_p95_us=%lld sync_late_p99_us=%lld cadence_p50_us=%lld "
			"cadence_p95_us=%lld cadence_p99_us=%lld cadence_max_us=%lld "
			"long_intervals=%u longest_run=%u bitmap_stages=%u shared_stages=%u "
			"bitmap_copy_bytes=%lld audio_covered_us=%lld audio_max_gap_us=%lld "
			"pair_span_us=%lld late_syncs=%u longest_late_sync_run=%u\n",
			fps,(long long)clock,clocks,(long long)maxClockGap,
			(long long)(first-bounds.open),(long long)(bounds.begin-bounds.open),
			(long long)(bounds.end-bounds.begin),(long long)bounds.wall,
			(long long)bounds.cpus,(long long)bounds.team,(long long)bounds.busy,
			(long long)(1000*bounds.team/bounds.wall),
			(long long)(1000*bounds.busy/(bounds.wall*bounds.cpus)),
			fps*60,views,(long long)(finish-start),skipped,repeats,bad,losses,misses,
			samples,skew.n,skew.percentile(95),skew.percentile(99),late.percentile(95),
			late.percentile(99),cadence.percentile(50),cadence.percentile(95),
			cadence.percentile(99),(long long)cadence.maximum,missed,longest,stages,
			shared,(long long)copied,(long long)covered,
			(long long)std::max(maxAudioGap,60000000-audioEnd),
			(long long)(lastPair-firstPair),deadlines,longestLate);
		// Completeness only. Preserve every delay, skip and repeated ID.
		return opens==1 && clocks>=100 && phase==2 && lastClock>=bounds.begin+60000000
			&& bounds.end-bounds.begin>=59500000 && finish-start>=58000000
			&& first<bounds.begin && skew.n>=100 && lastPair-firstPair>=58000000;
	}
};
}
#endif
