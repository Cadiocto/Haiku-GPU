// SPDX-License-Identifier: MIT
// Same process fixtures and the real CLI, with deterministic monotonic time.
// The CLI can only read the ledger. A separate virtual timeline owns progress.
#include <cstdio>
#include <inttypes.h>
#include <ctime>
#include <unistd.h>
#define __wrap_open fixtureOpen
#define __wrap_ioctl fixtureIoctl
#define __wrap_close fixtureClose
#include "cli.cpp"
#undef __wrap_open
#undef __wrap_ioctl
#undef __wrap_close

namespace {
const char* trigger=nullptr;
uint64_t timeUs=0;
unsigned opens=0,closes=0,bootReads=0,views=0,scans=0,waits=0,writes=0;
bool crossed=false;
bool fault(const char* type) { return !strcmp(trigger,type); }
constexpr uint64_t kSecond=1000000,kDuration=8009491,kStart=5*kSecond;

struct CheckCounts {
	~CheckCounts()
	{
		assert(opens==1 && closes==1 && writes==1);
		fprintf(stderr,"TIMELINE opens=%u closes=%u boot=%u views=%u scans=%u waits=%u t=%"
			PRIu64 "\n",opens,closes,bootReads,views,scans,waits,timeUs);
	}
} counters;

int fail(int error) { errno=error; return -1; }
bool idle() { return fault("never") || (fault("race") ? !crossed : timeUs<kStart); }

n150_candidate_result ledger()
{
	n150_candidate_result sample{};
	sample.version=RENKU_N150_BOOT_RESULT_VERSION;
	sample.size=sizeof(sample);
	if (idle()) sample.outcome=N150_NOT_RUN;
	else if (fault("rollback") && timeUs>=6*kSecond) sample.outcome=N150_NOT_RUN;
	else if (fault("forever") || timeUs<kStart+kDuration) sample.outcome=N150_RUNNING;
	else {
		sample=r;
		if (fault("terminal_change") && scans) ++sample.elapsedUs;
	}
	return sample;
}
}

extern "C" int __wrap_open(const char* path,int flags,...)
{
	assert(++opens==1);
	trigger=getenv("N150_TIME_CASE");
	assert(trigger);
	const int fd=fixtureOpen(path,flags);
	r.elapsedUs=kDuration;
	if (fault("late93")) {
		// Shape of the historical pre-submission refusal. The actual
		// hardware cause was ambiguous. This is a synthetic CLI fixture.
		r.startup=0;
		r.outcome=N150_BLOCKED;
		r.submitted=r.verified=0;
		r.copy=r.fill=1; r.copyResult=r.fillResult=1;
		v.v1.phase=N150_UNPARK; v.v1.restored=0; v.v1.engines=0x17;
		v.dmaTransition=N150_DMA_NOT_STARTED;
		v.gpuSubmission=N150_GPU_NONE; v.verification=N150_VERIFY_NONE;
		v.outcome=N150_REPORT_BLOCKED;
		firstFailure(N150_FAIL_STAGE_ACQUIRE_POLICY,N150_FAIL_MEMORY_POLICY_REJECTED,
			INT32_MIN+15);
	}
	return fd;
}
extern "C" int __wrap_close(int fd)
{
	assert(++closes==1);
	return fixtureClose(fd);
}
extern "C" ssize_t __wrap_write(int fd,const void* ptr,size_t n)
{
	assert(fd==3 && ++writes==1 && n<96);
	if (fault("full")) return fail(ENOSPC);
	fprintf(stderr,"EARLY %.*s",int(n),static_cast<const char*>(ptr));
	return ssize_t(n);
}
extern "C" int __wrap_clock_gettime(clockid_t id,struct timespec* ts)
{
	assert(id==CLOCK_MONOTONIC);
	if (fault("clock_error")) return fail(EIO);
	ts->tv_sec=time_t(timeUs/kSecond);
	ts->tv_nsec=long(timeUs%kSecond)*1000;
	if (fault("backwards") && waits==3) ts->tv_sec=0;
	return 0;
}
extern "C" unsigned __wrap_sleep(unsigned seconds)
{
	assert(++waits<=64 && seconds==1);
	if ((fault("eintr") && waits==4) || fault("signal_storm")) {
		errno=EINTR;
		return 1;
	}
	if (!fault("frozen")) timeUs+=seconds*kSecond;
	return 0;
}

extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd==87 && opens==1 && !closes);
	va_list a; va_start(a,op);
	auto* p=va_arg(a,void*); const auto n=va_arg(a,size_t); va_end(a);
	auto send=[&](const auto& data) {
		assert(n==sizeof(data)); memcpy(p,&data,n); return 0;
	};
	if (op==RENKU_N150_READ_BOOT_RESULT) {
		++bootReads;
		if (fault("lost_boot") && bootReads==2) return fail(EIO);
		if (fault("lost_first")) return fail(ENOTTY);
		if (fault("bad_boot")) {
			auto b=ledger(); b.version=99; return send(b);
		}
		if (fault("lost_recheck") && scans) return fail(EBADF);
		return send(ledger());
	}
	if (op==RENKU_N150_READ_SUBMISSION) return fail(ENOTTY); // pre-TL11 fixture
	if (op==RENKU_N150_READ_SCANOUT) ++scans; else ++views;
	// The separate display changes state exactly after V1 of the first join.
	if (fault("race") && op==RENKU_N150_READ_PLATFORM_V2 && !crossed) {
		crossed=true;
		return fail(EAGAIN);
	}
	if (op==RENKU_N150_READ_PLATFORM && (fault("missing") || fault("lost_v1"))) return fail(EBUSY);
	if (op==RENKU_N150_READ_PLATFORM_V2 && (fault("missing") || fault("lost_v2"))) return fail(EIO);
	if (op==RENKU_N150_READ_PLATFORM_V3 && (fault("missing") || fault("lost_v3"))) return fail(EFAULT);
	if (op==RENKU_N150_READ_PLATFORM_V4 && (fault("missing") || fault("lost_v4"))) return fail(ENOTTY);
	if (op==RENKU_N150_READ_SCANOUT && fault("lost_scanout")) return fail(EPERM);
	if (idle() || (fault("race") && ledger().outcome==N150_RUNNING)) {
		n150_platform_status_v4 empty{};
		empty.version=4; empty.size=sizeof(empty);
		empty.snapshot.version=3; empty.snapshot.size=sizeof(empty.snapshot);
		auto& z=empty.snapshot.snapshot;
		z.version=2; z.size=sizeof(z); z.cleanupStatus=N150_NATIVE_STATUS_UNSET;
		z.v1.version=1; z.v1.modules=0x7f; z.v1.liveBoot=1;
		assert(n150_merge_candidate_report(z,ledger()));
		if (op==RENKU_N150_READ_PLATFORM) return send(z.v1);
		if (op==RENKU_N150_READ_PLATFORM_V2) return send(z);
		if (op==RENKU_N150_READ_PLATFORM_V3) return send(empty.snapshot);
		assert(op==RENKU_N150_READ_PLATFORM_V4); return send(empty);
	}
	assert(ledger().outcome!=N150_RUNNING);
	if (fault("invalid_v4") && op==RENKU_N150_READ_PLATFORM_V4) {
		auto q=x; q.version=3; return send(q);
	}
	if (fault("mismatch") && op==RENKU_N150_READ_PLATFORM_V4) {
		auto q=x; ++q.snapshot.snapshot.v1.cap; return send(q);
	}
	if (fault("cleanup_conflict") && op==RENKU_N150_READ_PLATFORM_V3) {
		auto q=x.snapshot; q.cleanupReported=0; return send(q);
	}
	return fixtureIoctl(fd,op,p,n);
}
