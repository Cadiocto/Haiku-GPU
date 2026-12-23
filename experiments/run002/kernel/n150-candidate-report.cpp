// SPDX-License-Identifier: MIT
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "CandidateBootResult.h"
#include "CandidateReportState.h"
#include "PlatformEvidence.h"

static const char* pictureName(uint32_t value)
{
	switch (value) {
		case 0: return "not_checked";
		case 1: return "equal";
		case 2: return "changed_or_unreadable";
		default: return "invalid";
	}
}
static const char* awName(uint32_t value,bool known)
{
	if (!known) return "unknown";
	if (value==0) return "absent";
	return value==1 ? "1" : value==2 ? "2" : "invalid";
}
static const char* cleanupName(int32_t value)
{
	if (value==N150_NATIVE_STATUS_UNSET) return "NOT_REPORTED";
	return value==0 ? "OK" : "FAILED";
}
static void printV1(const n150_platform_status& p)
{
	printf("platform_v1=valid version=1 modules=%02x live_usb=%u phase=%s "
		"engine_mask=%02x failed_engine=%u parked=%u domain_restored=%u picture=%s "
		"cap=%016" PRIx64 " ecap=%016" PRIx64 " prior_aw=%s selected_aw=%s format_known=%u\n",
		p.modules,p.liveBoot,n150_phase_name(p.phase),p.engines,p.failedEngine,
		p.parked,p.restored,pictureName(p.picture),p.cap,p.ecap,
		awName(p.priorAw,p.formatKnown),awName(p.selectedAw,p.formatKnown),p.formatKnown);
}
static void printV2(const n150_platform_status_v2& v)
{
	const auto& p=v.v1;
	printf("platform_v2=valid version=2 size=%u reserved=%u/%u "
		"v1_modules=%02x v1_live_usb=%u v1_phase=%s v1_engine_mask=%02x "
		"v1_failed_engine=%u v1_parked=%u v1_domain_restored=%u v1_picture=%s "
		"v1_cap=%016" PRIx64 " v1_ecap=%016" PRIx64 " v1_prior_aw=%s "
		"v1_selected_aw=%s v1_format_known=%u first_failure=%s failure_stage=%s "
		"native_status=%" PRId32 " cleanup_status=%s cleanup_native_status=%" PRId32 " "
		"dma_transition=%s gpu_submission=%s verification=%s outcome=%s\n",
		v.size,v.reserved,v.reserved2,p.modules,p.liveBoot,n150_phase_name(p.phase),
		p.engines,p.failedEngine,p.parked,p.restored,pictureName(p.picture),
		p.cap,p.ecap,awName(p.priorAw,p.formatKnown),awName(p.selectedAw,p.formatKnown),
		p.formatKnown,n150_failure_name(v.firstFailure),n150_failure_stage_name(v.failureStage),
		v.nativeStatus,cleanupName(v.cleanupStatus),v.cleanupStatus,
		n150_dma_transition_name(v.dmaTransition),n150_gpu_submission_name(v.gpuSubmission),
		n150_verification_name(v.verification),n150_report_outcome_name(v.outcome));
}
static void printCandidate(const n150_candidate_result& r)
{
	printf("candidate_execution=%s startup=%" PRId32 " teardown=%" PRId32
		" copy_status=%" PRIu32 " copy_result=%" PRIu32
		" color_fill_status=%" PRIu32 " color_fill_result=%" PRIu32
		" submitted_mask=%" PRIu32 " verified_mask=%" PRIu32
		" elapsed_us=%" PRIu64 "\n",
		n150_outcome_name(r.outcome),r.startup,r.teardown,r.copy,r.copyResult,
		r.fill,r.fillResult,r.submitted,r.verified,r.elapsedUs);
}
// Read the existing exercise ledger on the same descriptor. Each new open
// would run the full probe again. Only the Live capture opts into waiting.
static bool readBootResult(int fd,n150_candidate_result& result)
{
	const char* mode=getenv("N150_OBSERVE_LEDGER");
	const bool observe=mode && strcmp(mode,"1")==0;
	uint32_t first=N150_NOT_RUN;
	bool running=false;
	for (unsigned i=0;;++i) {
		n150_candidate_result next{};
		if (ioctl(fd,RENKU_N150_READ_BOOT_RESULT,&next,sizeof(next))!=0
			|| !n150_valid_outcome(next) || (running && next.outcome==N150_NOT_RUN))
			return false;
		result=next;
		if (!observe) return true;
		if (i==0) first=next.outcome;
		running=running || next.outcome==N150_RUNNING;
		const bool pending=next.outcome==N150_NOT_RUN || next.outcome==N150_RUNNING;
		if (!pending || i==5) {
			printf("candidate_observation=bounded first=%s samples=%u saw_running=%u "
				"last=%s end=%s\n",n150_outcome_name(first),i+1,running?1u:0u,
				n150_outcome_name(next.outcome),pending?"window":"terminal");
			return true;
		}
		if (sleep(1)!=0) return false;
	}
}

int main()
{
	const int fd=open("/dev/misc/n150_run002",O_RDONLY);
	if (fd<0) { perror("/dev/misc/n150_run002"); return 1; }

	n150_candidate_result result{};
	n150_platform_status v1{};
	n150_platform_status_v2 v2{};
	const bool haveResult=readBootResult(fd,result);
	const bool haveV1=ioctl(fd,RENKU_N150_READ_PLATFORM,&v1,sizeof(v1))==0;
	const bool haveV2=ioctl(fd,RENKU_N150_READ_PLATFORM_V2,&v2,sizeof(v2))==0;
	// A v3 diagnostic may explain an unrepresentable v2 cleanup failure.
	// Never turn a missing v2 into a successful report or a NOT_RUN.
	n150_platform_status_v3 x{};
	const bool extendedFailure=!haveV2 && haveV1 && haveResult
		&& result.outcome==N150_QUARANTINED
		&& ioctl(fd,RENKU_N150_READ_PLATFORM_V3,&x,sizeof(x))==0
		&& n150_validate_candidate_report_v3(result,v1,x) && x.cleanupReported
		&& x.snapshot.cleanupStatus==INT32_MIN;
	close(fd);
	if (extendedFailure) {
		const auto& v=x.snapshot;
		printV1(v1);
		printf("platform_v3=valid version=3 size=%u cleanup_reported=1 "
			"first_failure=%s failure_stage=%s native_status=%" PRId32
			" cleanup_status=FAILED cleanup_native_status=%" PRId32
			" dma_transition=%s gpu_submission=%s verification=%s outcome=QUARANTINED\n",
			x.size,n150_failure_name(v.firstFailure),n150_failure_stage_name(v.failureStage),
			v.nativeStatus,v.cleanupStatus,n150_dma_transition_name(v.dmaTransition),
			n150_gpu_submission_name(v.gpuSubmission),n150_verification_name(v.verification));
		printCandidate(result);
		fprintf(stderr,"candidate_report=INVALID v2=0 cleanup_not_representable=1\n");
		return 2;
	}

	if (!n150_validate_candidate_report(haveResult,result,haveV1,v1,haveV2,v2)) {
		fprintf(stderr,"candidate_report=INVALID result=%u v1=%u v2=%u\n",
			haveResult?1u:0u,haveV1?1u:0u,haveV2?1u:0u);
		return 2;
	}
	printV1(v1);
	printV2(v2);
	printCandidate(result);
	if (result.outcome==N150_RUNNING) return 4;
	return ferror(stdout) ? 3 : 0;
}
