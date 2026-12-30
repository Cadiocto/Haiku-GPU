// SPDX-License-Identifier: MIT
#ifndef N150_AV_STATS_H
#define N150_AV_STATS_H
#include <algorithm>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace n150_av {

// Read the actual binary frame label from the decoded 1080p plane. The
// transport fixture uses ten bits and the minute fixtures use twelve.
inline int label(const uint8_t* bits, int64_t bytes, int64_t pitch, int stride, unsigned fps=0)
{
	if (!bits || (stride != 2 && stride != 4) || pitch < 1920*stride
		|| bytes <= 0 || pitch > bytes/1080)
		return -1;
	if (fps && fps!=24 && fps!=30 && fps!=60)
		return -1;
	int value = 0;
	for (int i=0; i<(fps ? 12 : 10); ++i) {
		const int luma = bits[48*pitch + stride*(48+96*i)];
		if (luma > 192)
			value |= 1<<i;
		else if (luma >= 64)
			return -1;
	}
	return value < (fps ? int(fps)*65 : 600) ? value : -1;
}

struct Samples {
	int64_t values[2048];
	unsigned n=0;
	void add(int64_t value) { if (n<2048) values[n++]=value; }
	long long percentile(unsigned level)
	{
		if (!n) return -1;
		std::sort(values, values+n);
		return values[(n*level-1)/100];
	}
};

// Post-process only after the Media Kit nodes and controller are gone.
// Never join across new items, activation frames, or different time sources.
struct Stats {
	struct Span {
		int64_t at, end, frame;
		unsigned epoch;
	};
	Span audio[16384];
	unsigned n=0, epoch=0, nextAudio=0, skipped=0, dropped=0, repeated=0;
	unsigned views=0, bad=0, misses=0, paused=0, seeks=0, opens=0, clocks=0;
	int64_t base=-1, floor=-1, first=-1, last=-1, prior=-1, priorFrame=-1;
	int64_t clockFirst=-1, clockLast=-1, realFirst=-1, realLast=-1;
	int64_t item=0, firstItem=0, clock;
	bool reopened=false, primary=false, invalid=false, second=false, requested=false;
	Samples cadence, skew, late;
	explicit Stats(int64_t id): clock(id) {}

	void operator()(const char* type, int64_t source, int64_t pts, int64_t duration,
		int64_t observed, int64_t detail)
	{
		if (!strcmp(type,"OPEN_REQUEST") || !strcmp(type,"SEEK")
			|| !strcmp(type,"CLOSE") || !strcmp(type,"STATE")) {
			++epoch;
			floor=prior=priorFrame=-1;
			nextAudio=n;
			if (!strcmp(type,"OPEN_REQUEST")) {
				item=detail;
				base=-1;
				primary=opens==0;
			} else if (!strcmp(type,"STATE") && base>=0 && detail==1
				&& pts>=0 && pts<=INT64_MAX-base)
				floor=base+pts;
			else if (!strcmp(type,"SEEK") || !strcmp(type,"CLOSE"))
				primary=false;
		} else if (!strcmp(type,"OPEN_RESULT") && !detail && pts>=0) {
			base=pts;
			if (!opens) firstItem=item;
			else if (item!=firstItem) second=true;
			else if (second && firstItem>0) reopened=true;
			++opens;
		} else if (!strcmp(type,"PAUSE_REQUEST")) {
			requested=true;
			primary=false;
		} else if (!strcmp(type,"VIDEO_STATE") && source==clock && detail==0 && requested) {
			requested=false;
			++paused;
			primary=false;
		} else if (!strcmp(type,"SEEK_HANDLED")) ++seeks;
		else if (!strcmp(type,"VIDEO_SKIP") || !strcmp(type,"BITMAP_DROP")
			|| !strcmp(type,"VIEW_MISS") || !strcmp(type,"VIDEO_ERROR")) ++dropped;
		else if (!strcmp(type,"AUDIO_CACHE_MISS") || !strcmp(type,"AUDIO_DROP")
			|| !strcmp(type,"AUDIO_MISS") || !strcmp(type,"AUDIO_SILENCE")) ++misses;
		else if (!strcmp(type,"OUTPUT_CLOCK")) {
			if (source!=clock || pts<0 || duration<=0 || observed<duration
				|| observed-duration>250000 || pts<=clockLast || duration<=realLast)
				invalid=true;
			else {
				if (!clocks) { clockFirst=pts; realFirst=duration; }
				clockLast=pts; realLast=duration;
				++clocks;
			}
		} else if (floor>=0 && source==clock && pts>=floor && observed>=0) {
			if (!strcmp(type,"AUDIO_SAMPLE")) {
				if (duration<=0 || duration>1000000 || pts>INT64_MAX-duration
					|| detail<0 || detail>=1152000 || n>=16384
					|| (n && audio[n-1].epoch==epoch && pts<audio[n-1].end))
					invalid=true;
				else
					audio[n++]={pts,pts+duration,detail,epoch};
			} else if (!strcmp(type,"VIEW_SYNC")) {
				if (detail<0 || detail>=600 || observed<prior || views>=2048) {
					++bad;
					return;
				}
				if (primary) {
					if (first<0) first=observed;
					last=observed;
				}
				if (prior>=0) {
					cadence.add(observed-prior);
					if (detail>priorFrame+1) skipped+=unsigned(detail-priorFrame-1);
					if (detail==priorFrame) ++repeated;
					if (detail<priorFrame) ++bad;
				}
				priorFrame=detail;
				prior=observed;
				late.add(observed>pts ? observed-pts : 0);
				++views;
				// Compare actual source offsets of the already submitted
				// PCM span and decoded video label, on the same timeline.
				while (nextAudio<n && audio[nextAudio].end<=pts) ++nextAudio;
				if (nextAudio<n && audio[nextAudio].at<=pts) {
					const auto& a=audio[nextAudio];
					const int64_t delta=detail*40000-(a.frame*1000000/48000+(pts-a.at));
					skew.add(delta<0 ? -delta : delta);
				}
			}
		}
	}

	bool report()
	{
		const auto span=last-first;
		const auto elapsed=clockLast-clockFirst;
		const auto wall=realLast-realFirst;
		printf("N150_AV_METRICS clock=%lld publications=%u media_us=%lld real_us=%lld "
			"clock_delta_us=%lld primary_us=%lld samples=%u views=%u skipped_ids=%u "
			"repeated_ids=%u bad_ids=%u video_events_lost=%u audio_misses=%u "
			"paired=%u abs_av_p95_us=%lld abs_av_p99_us=%lld sync_late_p95_us=%lld "
			"cadence_p50_us=%lld cadence_p95_us=%lld cadence_p99_us=%lld "
			"paused=%u seeks=%u opens=%u reopened=%u\n",
			(long long)clock,clocks,(long long)elapsed,(long long)wall,(long long)(elapsed-wall),
			(long long)span,n,views,skipped,repeated,bad,dropped,misses,skew.n,
			skew.percentile(95),skew.percentile(99),late.percentile(95),cadence.percentile(50),
			cadence.percentile(95),cadence.percentile(99),paused,seeks,opens,unsigned(reopened));
		// Completeness only. Poor cadence, losses or large skew are
		// preserved for review. This is not a quality threshold.
		return !invalid && clocks>=100 && elapsed>=12000000 && wall>=12000000
			&& span>=12000000 && skew.n>=100 && paused && seeks && reopened;
	}
};
}
#endif
