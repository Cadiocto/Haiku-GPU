// SPDX-License-Identifier: MIT
// Execute production ioctl handlers and CLI in this process, without opening a device.
#include "Drivers.h"
#include "Run002Probe.h"
#include "CandidateReportState.h"
#include <cstdio>
#include <cassert>
#include <cstdarg>
#include <unistd.h>
extern "C" device_hooks* find_device(const char*);
extern int candidate_main();
static n150_probe_snapshot sample{};
static int corrupt;
static unsigned queries;
extern "C" uid_t __wrap_geteuid() { return 0; }
extern "C" int __wrap_open(const char* path,int,...) {
	assert(!strcmp(path,"/dev/misc/n150_run002")); return 87;
}
extern "C" int __wrap_close(int fd) { assert(fd==87); return 0; }
extern "C" int __wrap_ioctl(int fd,unsigned long op,...) {
	assert(fd==87);
	va_list a; va_start(a,op);
	void* out=va_arg(a,void*);
	const auto n=va_arg(a,size_t); va_end(a);
	++queries;
	const auto r=find_device("misc/n150_run002")->control(&sample,op,out,n);
	if (op==RENKU_N150_READ_PLATFORM_V4) {
		assert(r==B_OK);
		auto& v=*static_cast<n150_platform_status_v4*>(out);
		if (corrupt==2) v.cache.nativeStatus=-12345;
		if (corrupt==1) v.cache.item=n150_copy::CACHE_ITEM_MOCS3;
		printf("IOCTL first=%s primary=%d policy=%d cleanup=%d cache_cleanup=%d injected_contradiction=%u\n",
			n150_failure_name(v.snapshot.snapshot.firstFailure),v.snapshot.snapshot.nativeStatus,
			v.cache.nativeStatus,v.snapshot.snapshot.cleanupStatus,v.cache.cleanupStatus,unsigned(corrupt));
	}
	return r==B_OK ? 0:-1;
}
int runReport(int invalid) {
	corrupt=invalid; queries=0;
	int result=candidate_main();
	assert(queries==5);
	printf("candidate CLI rc=%d\n",result); fflush(stdout); return result;
}
