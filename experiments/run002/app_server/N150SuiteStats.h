// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <new>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>

// Read one complete stdout stream from n150_run::report for a moving
// 960x640 window. Only Sync return times and team CPU deltas are available.
namespace n150_suite_stats {
using U=unsigned long long;
constexpr unsigned maxCount=4096;

// Match exact ASCII tokens including separators and the final LF. fscanf
// would accept whitespace changes, signs and partial records. Keep one
// byte of lookahead so truncated lines or an appended run cannot pass.
struct Input {
	FILE* file;
	int next;
	explicit Input(FILE* input):file(input),next(fgetc(file)) {}
	bool take(const char* token) {
		while (*token) {
			if (next!=*token++) return false;
			next=fgetc(file);
		}
		return true;
	}
	bool digit() const { return next>='0' && next<='9'; }
	bool number(U& value) {
		if (!digit()) return false;
		value=0;
		do {
			const unsigned d=next-'0';
			if (value>(U(INT64_MAX)-d)/10) return false;
			value=value*10+d;
			next=fgetc(file);
			if (!value) return !digit();
		} while (digit());
		return true;
	}
	bool exact(U expected) {
		U value;
		return number(value) && value==expected;
	}
};

struct Times {
	U p50,p95,p99;
};
inline Times distribution(U* values,unsigned n)
{
	std::sort(values,values+n);
	return {values[(n*50+99)/100-1],values[(n*95+99)/100-1],values[(n*99+99)/100-1]};
}

struct Samples {
	U work[maxCount],gaps[maxCount-1],chronological[maxCount];
};
struct Result {
	const char* route;
	unsigned count,misses,late,longest;
	U period,duration,app,server,begin;
	Times all,returns,copy,fill,batch,initial,steady;
	U maxSync,maxGap,maxInitial,maxSteady;

	int print() const {
		// Thousandths, rounded to the nearest integer. Preserve a period
		// as decimal separator even when the desktop locale uses commas.
		const auto scaled=[&](U value,U factor) {
			return (__int128(value)*factor+duration/2)/duration;
		};
		const auto appPct=scaled(app,100000),serverPct=scaled(server,100000);
		if (appPct>UINT64_MAX || serverPct>UINT64_MAX) return 1;
		const U fps=scaled(count,1000000000),a=appPct,s=serverPct;
		const int written=printf("N150_STATS route=%s count=%u period_us=%llu duration_us=%llu "
			"fps=%llu.%03llu p95_us=%llu p99_us=%llu app_cpu_us=%llu server_cpu_us=%llu "
			"app_cpu_pct=%llu.%03llu server_cpu_pct=%llu.%03llu deadline_misses=%u "
			"late_gaps=%u gap_p95_us=%llu gap_p99_us=%llu moves=%u bad_rgb=0 "
			"copy_n=%u copy_p95_us=%llu copy_p99_us=%llu "
			"fill_n=%u fill_p95_us=%llu fill_p99_us=%llu "
			"batch_n=%u batch_p95_us=%llu batch_p99_us=%llu\n",
			route,count,period,duration,fps/1000,fps%1000,all.p95,all.p99,app,server,
			a/1000,a%1000,s/1000,s%1000,misses,late,returns.p95,returns.p99,count,
			count/2,copy.p95,copy.p99,count/4,fill.p95,fill.p99,count/4,batch.p95,batch.p99);
		return written>0 && !fflush(stdout) ? 0:1;
	}
};

inline bool parse(FILE* file,Samples& samples,Result& result)
{
	Input in(file);
	if (!in.take("TL18_RUN route=")) return false;
	result.route=in.next=='v' ? "view":"cpu_bitmap";
	U count;
	if (!in.take(result.route) || !in.take(" w=960 h=640 count=") || !in.number(count)
		|| count<480 || count>maxCount || count%8 || !in.take(" period_us=")
		|| !in.number(result.period) || result.period<1000 || result.period>100000
		|| !in.take("\n")) return false;
	const unsigned n=result.count=unsigned(count);
	U previous=0;
	unsigned streak=0;
	for (unsigned i=0;i<n;++i) {
		const bool copy=i%2==0,fill=i%4==1;
		const U pixels=copy ? 959*639:fill ? 256*128:379*32+923*48;
		U start,end;
		if (!in.take("TL18_STEP n=") || !in.exact(i)
			|| !in.take(copy ? " op=copy":fill ? " op=fill":" op=batch")
			|| !in.take(" pixels=") || !in.exact(pixels)
			|| !in.take(" start_us=") || !in.number(start) || start<previous
			|| !in.take(" end_us=") || !in.number(end) || end<start
			|| !in.take("\n")) return false;
		if (!i) result.begin=start;
		else {
			const U gap=samples.gaps[i-1]=end-previous;
			if (gap>result.period+result.period/2) {
				++result.late;
				result.longest=std::max(result.longest,++streak);
			} else streak=0;
		}
		previous=end;
		// Store the three groups contiguously, then reuse the same
		// samples to compute the distribution across all operations.
		const unsigned index=copy ? i/2:(fill ? n/2:3*n/4)+i/4;
		samples.chronological[i]=samples.work[index]=end-start;
		if (end-start>result.period) ++result.misses;
	}
	if (previous==result.begin || !in.take("TL18_DONE app_cpu_us=") || !in.number(result.app)
		|| !in.take(" server_cpu_us=") || !in.number(result.server)
		|| !in.take(" bad_rgb=0 moves=") || !in.exact(n)
		|| !in.take(" scanout=UNMEASURED\n") || in.next!=EOF || ferror(file)) return false;
	result.duration=previous-result.begin;
	// Separate the first 32 operations (eight complete command groups)
	// from steady operation without reordering the all-route distributions.
	result.initial=distribution(samples.chronological,32);
	result.steady=distribution(samples.chronological+32,n-32);
	result.maxInitial=samples.chronological[31];
	result.maxSteady=samples.chronological[n-1];
	result.copy=distribution(samples.work,n/2);
	result.fill=distribution(samples.work+n/2,n/4);
	result.batch=distribution(samples.work+3*n/4,n/4);
	result.all=distribution(samples.work,n);
	result.returns=distribution(samples.gaps,n-1);
	result.maxSync=samples.work[n-1];
	result.maxGap=samples.gaps[n-2];
	return true;
}

template<class Parser>
inline bool readLog(const char* path,Parser parser)
{
	struct stat info{};
	if (!path || !*path || lstat(path,&info) || !S_ISREG(info.st_mode)
		|| info.st_size<=0 || info.st_size>32*1024*1024) return false;
	FILE* file=fopen(path,"rb");
	if (!file) return false;
	const bool ok=parser(file) && !ferror(file);
	return !fclose(file) && ok;
}

inline bool window(const char* path,Result& result)
{
	return readLog(path,[&](FILE* file) {
		auto* samples=new(std::nothrow) Samples;
		const bool ok=samples && parse(file,*samples,result);
		delete samples;
		return ok;
	});
}
} // namespace n150_suite_stats

// --suite-stats LOG returns 0 with one ASCII record, or 1 for invalid
// input or an I/O failure. Do not emit partial metrics on a bad input.
inline int n150SuiteStats(const char* logPath)
{
	n150_suite_stats::Result result{};
	return n150_suite_stats::window(logPath,result) ? result.print():1;
}
