// SPDX-License-Identifier: MIT
#include <fcntl.h>
#include <errno.h>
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
// V2 has no cleanupReported bit; its legacy sentinel is the only
// representation of an unreported cleanup result.
static const char* cleanupNameV2(int32_t value)
{
	if (value==N150_NATIVE_STATUS_UNSET) return "NOT_REPORTED";
	return value==0 ? "OK" : "FAILED";
}
// V3 carries an explicit presence bit. INT32_MIN is therefore a reportable
// failure value whenever cleanupReported is set.
static const char* cleanupNameV3(int32_t value,bool reported)
{
	if (!reported) return "NOT_REPORTED";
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
		v.nativeStatus,cleanupNameV2(v.cleanupStatus),v.cleanupStatus,
		n150_dma_transition_name(v.dmaTransition),n150_gpu_submission_name(v.gpuSubmission),
		n150_verification_name(v.verification),n150_report_outcome_name(v.outcome));
}
static void printV3(const n150_platform_status_v3& x)
{
	const auto& v=x.snapshot;
	printf("platform_v3=valid version=%u size=%u cleanup_reported=%u reserved=%u "
		"first_failure=%s failure_stage=%s native_status=%" PRId32
		" cleanup_status=%s cleanup_native_status=%" PRId32
		" dma_transition=%s gpu_submission=%s verification=%s outcome=%s\n",
		x.version,x.size,x.cleanupReported,x.reserved,
		n150_failure_name(v.firstFailure),n150_failure_stage_name(v.failureStage),
		v.nativeStatus,cleanupNameV3(v.cleanupStatus,x.cleanupReported!=0),v.cleanupStatus,
		n150_dma_transition_name(v.dmaTransition),n150_gpu_submission_name(v.gpuSubmission),
		n150_verification_name(v.verification),n150_report_outcome_name(v.outcome));
}
static void printV4(const n150_platform_status_v4& x)
{
	const auto& d=x.cache;
	const auto& a=d.samples[0];
	const auto& b=d.samples[1];
	printf("cache_policy_v4=valid version=%u size=%u reason=%s stage=%s item=%s "
		"valid_flags=%08" PRIx32 " native_status=%" PRId32
		" map_mocs_pat_status=%" PRId32 " map_l3cc_status=%" PRId32
		" owner_state=%u sample_stability=%u selected_pat=%u "
		"vm_mocs_pat_state=%u vm_l3cc_state=%u "
		"sample0_mocs3=%08" PRIx32 " sample1_mocs3=%08" PRIx32
		" sample0_pat=%08" PRIx32 "/%08" PRIx32 "/%08" PRIx32 "/%08" PRIx32
		" sample1_pat=%08" PRIx32 "/%08" PRIx32 "/%08" PRIx32 "/%08" PRIx32
		" sample0_l3_pair=%08" PRIx32 " sample1_l3_pair=%08" PRIx32
		" cleanup_status=%" PRId32 " cleanup_first_error=%" PRId32 "\n",
		x.version,x.size,n150_copy::cachePolicyReasonName(d.reason),
		n150_copy::cachePolicyStageName(d.stage),n150_copy::cachePolicyItemName(d.item),
		d.validFlags,d.nativeStatus,d.mapMocsPatStatus,d.mapL3ccStatus,
		d.ownerState,d.sampleStability,d.selectedPat,d.vmStateMocsPat,d.vmStateL3cc,
		a.mocs3,b.mocs3,a.pat[0],a.pat[1],a.pat[2],a.pat[3],
		b.pat[0],b.pat[1],b.pat[2],b.pat[3],a.l3Pair,b.l3Pair,
		d.cleanupStatus,d.cleanupFirstError);
}
#ifdef RENKU_N150_READ_SCANOUT
static void printScanout(bool available,const n150_scanout_detail& detail)
{
	static const char* const names[]={"none","writer","unknown_alias",
		"ownership_lost","read_error","changed","unavailable"};
	if (available)
		printf("scanout_detail_v1=valid version=1 cause=%s\n",names[detail.cause]);
	else
		puts("scanout_detail_v1=unavailable");
}
#endif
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
	n150_platform_status_v3 v3{};
	n150_platform_status_v4 v4{};
	const bool haveResult=readBootResult(fd,result);
	const bool haveV1=ioctl(fd,RENKU_N150_READ_PLATFORM,&v1,sizeof(v1))==0;
	const bool haveV2=ioctl(fd,RENKU_N150_READ_PLATFORM_V2,&v2,sizeof(v2))==0;
	const bool haveV3=ioctl(fd,RENKU_N150_READ_PLATFORM_V3,&v3,sizeof(v3))==0;
	errno=0;
	const bool haveV4=ioctl(fd,RENKU_N150_READ_PLATFORM_V4,&v4,sizeof(v4))==0;
	const int v4Error=errno;
#ifdef RENKU_N150_READ_SCANOUT
	// Read one optional extension on the same descriptor. Leave the guest
	// NOT_RUN and observation protocols unchanged, including their output.
	n150_scanout_detail scanout{};
	const bool terminal=haveResult && haveV4
		&& result.outcome!=N150_NOT_RUN && result.outcome!=N150_RUNNING;
	const bool haveScanout=terminal
		&& ioctl(fd,RENKU_N150_READ_SCANOUT,&scanout,sizeof(scanout))==0;
#endif
	close(fd);

#ifdef RENKU_N150_READ_SCANOUT
	if (haveScanout && !n150_valid_scanout_detail(scanout,result,v4)) {
		fprintf(stderr,"candidate_report=INVALID scanout_detail_v1=1\n");
		return 2;
	}
#endif
	// V3 is a normal independent query, including the cleanup sentinel case.
	const bool extendedFailure=!haveV2 && haveV1 && haveResult && haveV3
		&& result.outcome==N150_QUARANTINED
		&& n150_validate_candidate_report_v3(result,v1,v3)
		&& v3.cleanupReported && v3.snapshot.cleanupStatus==INT32_MIN;
	if (extendedFailure) {
		printV1(v1);
		printV3(v3);
		if (haveV4 && n150_validate_candidate_report_v4(result,v1,v4)
			&& n150_same_platform_status_v3(v3,v4.snapshot)) {
			printV4(v4);
#ifdef RENKU_N150_READ_SCANOUT
			printScanout(haveScanout,scanout);
#endif
		} else if (!haveV4)
			printf("cache_policy_v4=unavailable reason=ioctl_failed errno=%d\n",v4Error);
		else
			fprintf(stderr,"candidate_report=INVALID v4=1\n");
		printCandidate(result);
		fprintf(stderr,"candidate_report=INVALID v2_unrepresentable_cleanup=1\n");
		return 2;
	}

	if (!haveResult || !haveV1 || !haveV2 || !haveV3
		|| !n150_validate_candidate_report(haveResult,result,haveV1,v1,haveV2,v2)
		|| !n150_validate_candidate_report_v3(result,v1,v3)
		|| !n150_same_platform_status_v2(v2,v3.snapshot)) {
		fprintf(stderr,"candidate_report=INVALID result=%u v1=%u v2=%u v3=%u\n",
			haveResult?1u:0u,haveV1?1u:0u,haveV2?1u:0u,haveV3?1u:0u);
		return 2;
	}
	if (haveV4 && (!n150_validate_candidate_report_v4(result,v1,v4)
		|| !n150_same_platform_status_v3(v3,v4.snapshot))) {
		fprintf(stderr,"candidate_report=INVALID v4=1 snapshot_mismatch=1\n");
		return 2;
	}

	printV1(v1);
	printV2(v2);
	printV3(v3);
	if (!haveV4) {
		printf("cache_policy_v4=unavailable reason=ioctl_failed errno=%d\n",v4Error);
		printCandidate(result);
		const char* legacy=getenv("N150_ALLOW_LEGACY_REPORT");
		if (legacy && strcmp(legacy,"1")==0) {
			puts("diagnostic_profile=legacy_incomplete v4_required=1");
			return 5;
		}
		fprintf(stderr,"candidate_report=INVALID v4_missing=1 legacy_opt_in=N150_ALLOW_LEGACY_REPORT\n");
		return 2;
	}
	printV4(v4);
#ifdef RENKU_N150_READ_SCANOUT
	if (terminal) printScanout(haveScanout,scanout);
#endif
	printCandidate(result);
	if (result.outcome==N150_RUNNING) return 4;
	return ferror(stdout) ? 3 : 0;
}
