// SPDX-License-Identifier: MIT
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "CandidateBootResult.h"
#include "PlatformEvidence.h"
int main()
{
	const int fd=open("/dev/misc/n150_run002",O_RDONLY);
	if (fd<0) { puts("candidate_execution=unavailable"); return 1; }
	n150_candidate_result r{};
	const int ret=ioctl(fd,RENKU_N150_READ_BOOT_RESULT,&r,sizeof(r));
	n150_platform_status p{};
	const bool details=ioctl(fd,RENKU_N150_READ_PLATFORM,&p,sizeof(p))==0 && p.version==1;
	n150_platform_status_v2 v2{};
	const bool detailsV2=ioctl(fd,RENKU_N150_READ_PLATFORM_V2,&v2,sizeof(v2))==0
		&& n150_valid_platform_status_v2(v2);
	close(fd);
	if (ret<0 || !n150_valid_outcome(r)) {
		puts("candidate_execution=invalid_or_unavailable");
		return 1;
	}
	if (details) {
		printf("platform_v1=%s modules=%02x live_usb=%u phase=%s engine_mask=%02x failed_engine=%u "
			"parked=%u domain_restored=%u picture=%s\n",
			!(p.modules&1)?"missing":!(p.modules&2)?"incomplete":"loaded",p.modules,p.liveBoot,
			n150_phase_name(p.phase),p.engines,p.failedEngine,p.parked,p.restored,
			p.picture==1?"equal":p.picture==2?"changed_or_unreadable":"not_checked");
		if (p.cap)
			printf("IGD CAP=%016" PRIx64 " ECAP=%016" PRIx64 " SAGAW=%02x MGAW=%u ",
				p.cap,p.ecap,unsigned((p.cap>>8)&31),unsigned((p.cap>>16)&63)+1);
		else printf("IGD CAP=unknown ECAP=unknown SAGAW=unknown MGAW=unknown ");
		printf("prior_AW=%s selected_AW=%s\n",!p.formatKnown?"unknown":
			p.priorAw==1?"1":p.priorAw==2?"2":"absent",
			p.selectedAw==1?"1":p.selectedAw==2?"2":"unknown");
	} else puts("platform_v1=unavailable");
	if (detailsV2) {
		printf("platform_v2=valid first_failure=%s failure_stage=%s native_status=%" PRId32 " ",
			n150_failure_name(v2.firstFailure),n150_failure_stage_name(v2.failureStage),
			v2.nativeStatus);
		if (v2.cleanupStatus==N150_NATIVE_STATUS_UNSET)
			printf("cleanup_status=NOT_REPORTED ");
		else if (v2.cleanupStatus==0)
			printf("cleanup_status=OK ");
		else
			printf("cleanup_status=%" PRId32 " ",v2.cleanupStatus);
		printf("dma_transition=%s gpu_submission=%s verification=%s outcome=%s\n",
			n150_dma_transition_name(v2.dmaTransition),
			n150_gpu_submission_name(v2.gpuSubmission),
			n150_verification_name(v2.verification),
			n150_report_outcome_name(v2.outcome));
	} else {
		puts("platform_v2=unavailable first_failure=unavailable failure_stage=unavailable native_status=unavailable "
			"cleanup_status=unavailable dma_transition=unavailable gpu_submission=unavailable");
	}
	// Keep the v2 candidate ledger compatible with the strict text validator.
	// NOT_RUN and RUNNING are exact states; their zero/current masks are recorded
	// on a separate line so historical v2 consumers remain compatible.
	if (r.outcome==N150_NOT_RUN || r.outcome==N150_RUNNING) {
		printf("candidate_masks submitted_mask=%" PRIu32 " verified_mask=%" PRIu32 "\n",
			r.submitted,r.verified);
		puts(r.outcome==N150_NOT_RUN ? "candidate_execution=NOT_RUN" : "candidate_execution=RUNNING");
		return r.outcome==N150_RUNNING ? 2 : 0;
	}
	printf("candidate_execution=%s startup=%" PRId32 " teardown=%" PRId32
		" copy_status=%" PRIu32 " copy_result=%" PRIu32 " color_fill_status=%" PRIu32
		" color_fill_result=%" PRIu32 " submitted_mask=%" PRIu32 " verified_mask=%" PRIu32
		" elapsed_us=%" PRIu64 "\n",
		n150_outcome_name(r.outcome),r.startup,r.teardown,r.copy,r.copyResult,
		r.fill,r.fillResult,r.submitted,r.verified,r.elapsedUs);
	return 0;
}
