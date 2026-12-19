// SPDX-License-Identifier: MIT
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "CandidateBootResult.h"
int main()
{
	const int fd=open("/dev/misc/n150_run002",O_RDONLY);
	if (fd<0) { puts("candidate_execution=unavailable"); return 1; }
	n150_candidate_result r{};
	const int ret=ioctl(fd,RENKU_N150_READ_BOOT_RESULT,&r,sizeof(r));
	close(fd);
	if (ret<0 || r.version!=RENKU_N150_BOOT_RESULT_VERSION || r.size!=sizeof(r) || r.phase>3 || r.reserved) {
		puts("candidate_execution=invalid_or_unavailable");
		return 1;
	}
	if (!r.phase) { puts("candidate_execution=not_run"); return 0; }
	if (r.phase==1) { puts("candidate_execution=running"); return 2; }
	printf("candidate_execution=%s startup=%" PRId32 " teardown=%" PRId32
		" copy_status=%" PRIu32 " copy_result=%" PRIu32 " color_fill_status=%" PRIu32
		" color_fill_result=%" PRIu32 " elapsed_us=%" PRIu64 "\n",
		r.phase==2 ? "complete" : "retained",r.startup,r.teardown,r.copy,r.copyResult,
		r.fill,r.fillResult,r.elapsedUs);
	return 0;
}
