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
	close(fd);
	if (ret<0 || !n150_valid_outcome(r)) {
		puts("candidate_execution=invalid_or_unavailable");
		return 1;
	}
	if (details) {
		printf("platform_v2=%s modules=%02x live_usb=%u phase=%s engine_mask=%02x failed_engine=%u "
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
	} else puts("platform_v2=unavailable");
	if (r.outcome==N150_NOT_RUN) { puts("candidate_execution=NOT_RUN"); return 0; }
	if (r.outcome==N150_RUNNING) { puts("candidate_execution=RUNNING"); return 2; }
	printf("candidate_execution=%s startup=%" PRId32 " teardown=%" PRId32
		" copy_status=%" PRIu32 " copy_result=%" PRIu32 " color_fill_status=%" PRIu32
		" color_fill_result=%" PRIu32 " submitted_mask=%" PRIu32 " verified_mask=%" PRIu32
		" elapsed_us=%" PRIu64 "\n",
		n150_outcome_name(r.outcome),r.startup,r.teardown,r.copy,r.copyResult,
		r.fill,r.fillResult,r.submitted,r.verified,r.elapsedUs);
	return 0;
}
