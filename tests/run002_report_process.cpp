// SPDX-License-Identifier: MIT
// Build the actual production main() with process-local syscall substitutions.
// The executable never opens a device. Each subprocess supplies one scenario.
#include <cassert>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "CandidateReportState.h"
#include "FirstFailure.h"

namespace {
n150_candidate_result boot{};
n150_platform_status v1{};
n150_platform_status_v3 data{};
n150_platform_status_v4 v4{};
bool opened=false;
unsigned reads=0;
bool scenario(const char* name)
{
	const char* value=getenv("N150_MOCK_CASE");
	return value && !strcmp(value,name);
}
int mockOpen(const char* path,int flags)
{
	assert(!strcmp(path,"/dev/misc/n150_run002") && flags==O_RDONLY && !opened);
	if (scenario("open_error")) { errno=ENOENT; return -1; }
	opened=true;
	boot.version=RENKU_N150_BOOT_RESULT_VERSION; boot.size=sizeof(boot);
	boot.outcome=N150_NOT_RUN;
	v1.version=1; v1.liveBoot=1; v1.modules=0x7f; v1.phase=N150_NO_OWNER;
	data.version=3; data.size=sizeof(data);
	auto& v=data.snapshot;
	v.version=2; v.size=sizeof(v); v.v1=v1;
	v.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	bool oom=scenario("cleanup_oom");
	if (scenario("prior_tree") || scenario("cleanup") || scenario("first_oom") || oom) {
		boot.startup=scenario("first_oom") ? INT32_MIN : -7;
		assert(n150_latch_first_failure(v,N150_FAIL_STAGE_PRIOR_TREE_RECHECK,
			N150_FAIL_TREE_CHANGED,boot.startup));
		data.cleanupReported=1;
		v.cleanupStatus=oom ? INT32_MIN : scenario("cleanup") ? -8 : 0;
		boot.teardown=oom ? -9 : v.cleanupStatus;
		boot.outcome=boot.teardown ? N150_QUARANTINED : N150_BLOCKED;
		if (boot.teardown)
			assert(!n150_latch_first_failure(v,N150_FAIL_STAGE_CLEANUP,
				N150_FAIL_CLEANUP_FAILED,v.cleanupStatus));
	}
	if (scenario("running")) boot.outcome=N150_RUNNING;
	assert(n150_merge_candidate_report(v,boot,data.cleanupReported!=0));
	v4={};
	v4.version=4; v4.size=sizeof(v4);
	v4.snapshot=data; // cache subrecord defaults to a valid no-attempt state
	if (scenario("v4_invalid")) v4.cache.reason=n150_copy::CACHE_POLICY_REASON_LIMIT;
	if (scenario("v4_snapshot_mismatch"))
		v4.snapshot.snapshot.firstFailure=N150_FAIL_ROUTE_LEASE_LOST;
	if (scenario("invalid_v1")) v1.version=0;
	if (scenario("v1_mismatch")) v1.modules=0x3f;
	if (scenario("v2_reserved")) v.reserved=1;
	if (scenario("v2_reserved2")) v.reserved2=1;
	if (scenario("v2_version")) v.version=1;
	if (scenario("v2_size")) --v.size;
	if (scenario("boot_size")) --boot.size;
	if (scenario("v2_outcome")) v.outcome=N150_REPORT_FAILED;
	if (scenario("publication")) v.gpuSubmission=N150_GPU_PUBLISHED;
	if (scenario("unexpected_mask")) boot.submitted=1;
	if (scenario("v3_no_presence")) {
		data.cleanupReported=0;
		data.snapshot.cleanupStatus=0;
	}
	if (scenario("v3_reserved")) data.reserved=1;
	if (scenario("v3_bad_version")) data.version=4;
	return 42;
}
int mockIoctl(int fd,uint32_t op,void* out,size_t size)
{
	assert(opened && fd==42 && out);
	++reads;
	if (op==RENKU_N150_READ_SUBMISSION) {
		assert(reads==6 && size==sizeof(n150_submission_record));
		errno=ENOTTY; return -1; // historical provider
	}
	if (op==RENKU_N150_READ_SCANOUT) {
		assert(reads==7 && size==sizeof(n150_scanout_detail));
		errno=ENOTTY; return -1; // historical provider
	}
	if (op==RENKU_N150_READ_BOOT_RESULT) {
		assert(reads==1 && size==sizeof(boot));
		if (scenario("missing_boot")) { errno=ENOTTY; return -1; }
		memcpy(out,&boot,size);
	} else if (op==RENKU_N150_READ_PLATFORM) {
		assert(reads==2 && size==sizeof(v1));
		if (scenario("missing_v1")) { errno=ENOTTY; return -1; }
		memcpy(out,&v1,size);
	} else if (op==RENKU_N150_READ_PLATFORM_V2) {
		assert(reads==3 && size==sizeof(data.snapshot));
		if (scenario("missing_v2") || (boot.teardown && data.snapshot.cleanupStatus==INT32_MIN)) {
			errno=ENOTTY; return -1;
		}
		memcpy(out,&data.snapshot,size);
	} else if (op==RENKU_N150_READ_PLATFORM_V3) {
		assert(reads==4 && size==sizeof(data));
		if (scenario("v3_missing")) { errno=ENOTTY; return -1; }
		memcpy(out,&data,size);
	} else {
		assert(reads==5 && op==RENKU_N150_READ_PLATFORM_V4 && size==sizeof(v4));
		if (scenario("v4_missing")) {
			errno=ENOTTY; return -1;
		}
		memcpy(out,&v4,size);
	}
	return 0;
}
int mockClose(int fd)
{
	assert(opened && fd==42 && (reads==5 || reads==7));
	opened=false;
	return 0;
}
struct CheckClose { ~CheckClose() { assert(!opened); } } check;
}
#define open mockOpen
#define ioctl mockIoctl
#define close mockClose
#include "../experiments/run002/kernel/n150-candidate-report.cpp"
