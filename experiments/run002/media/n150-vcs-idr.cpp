// SPDX-License-Identifier: MIT
// Optional native qualification client. Never started at boot.
#include "N150AvcIdrProbe.h"
#include <fcntl.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>

int main(int argc,char** argv)
{
	using Probe=n150_media::AvcIdrProbe;
	if (argc!=2 || strcmp(argv[1],"--require-vcs-idr")) return 64;
	const int fd=open("/dev/misc/n150_render",O_RDWR|O_CLOEXEC);
	if (fd<0) {
		puts("N150_VCS_IDR=NO_DEVICE");
		return 2;
	}
	Probe probe;
	const auto result=probe.run([&](renku_vld_control& q) {
		return ioctl(fd,RENKU_N150_MEDIA_VLD,&q,sizeof(q))==0;
	});
	if (close(fd)!=0) {
		puts("N150_VCS_IDR=CLOSE_FAILURE");
		return 1;
	}
	if (result!=Probe::Passed) {
		printf("N150_VCS_IDR=FAILED stage=%u",unsigned(result));
		if (result==Probe::Pixels)
			printf(" Y_mismatch=%u UV_mismatch=%u",probe.errorsY,probe.errorsUv);
		puts("");
		return result==Probe::Unavailable ? 2:1;
	}
	puts("N150_VCS_IDR=VISIBLE width=144 height=48 Y=6912/6912 UV=3456/3456 playback=UNTESTED");
	return 0;
}
