// SPDX-License-Identifier: MIT
#include <Drivers.h>
#include <KernelExport.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "Run002Probe.h"
#include "CandidateBootExercise.h"

namespace {
constexpr char kName[] = "misc/n150_run002";
status_t openProbe(const char*, uint32 flags, void** cookie)
{
	if ((flags & O_ACCMODE) != O_RDONLY || geteuid() != 0) return B_NOT_ALLOWED;
	auto* report = static_cast<n150_probe_report*>(malloc(sizeof(n150_probe_report)));
	if (!report) return B_NO_MEMORY;
	n150_probe_module_info* api = nullptr;
	auto status = get_module(RENKU_N150_NO_SUBMIT_MODULE,reinterpret_cast<module_info**>(&api));
	if (status == B_OK) {
		status = api->probe(report,sizeof(*report));
		put_module(RENKU_N150_NO_SUBMIT_MODULE);
	}
	if (status != B_OK) { free(report); return status; }
	*cookie = report; // immutable, one read-only snapshot per open
	return B_OK;
}
status_t closeProbe(void*) { return B_OK; }
status_t freeProbe(void* cookie) { free(cookie); return B_OK; }
status_t reportControl(void*,uint32 op,void* out,size_t bytes)
{
	if (op!=RENKU_N150_READ_BOOT_RESULT) return B_NOT_SUPPORTED;
	if (geteuid()!=0 || !out || bytes!=sizeof(n150_candidate_result)) return B_BAD_VALUE;
	n150_candidate_boot_exercise* exercise=nullptr;
	auto status=get_module(RENKU_N150_BOOT_EXERCISE,reinterpret_cast<module_info**>(&exercise));
	if (status!=B_OK) return status;
	n150_candidate_result result{};
	status=exercise->report(&result); // never starts a test or submits a command
	put_module(RENKU_N150_BOOT_EXERCISE);
	return status==B_OK ? user_memcpy(out,&result,bytes) : status;
}
status_t readProbe(void* cookie, off_t position, void* user, size_t* length)
{
	const size_t maxBytes = sizeof(n150_probe_report);
	const auto requested = *length;
	*length = 0;
	if (position < 0) return B_BAD_VALUE;
	if (uint64(position) >= maxBytes || !requested) return B_OK;
	const auto available = maxBytes - size_t(position);
	const size_t n = requested < available ? requested : available;
	const auto status = user_memcpy(user,static_cast<const uint8_t*>(cookie) + position,n);
	if (status == B_OK) *length = n;
	return status;
}
status_t noWrite(void*, off_t, const void*, size_t* length)
{
	*length = 0; return B_NOT_ALLOWED;
}
device_hooks sHooks = {openProbe,closeProbe,freeProbe,reportControl,readProbe,noWrite,
	nullptr,nullptr,nullptr,nullptr};
}
extern "C" {
int32 api_version = B_CUR_DRIVER_API_VERSION;
status_t init_hardware() { return B_OK; }
status_t init_driver() { return B_OK; }
void uninit_driver() {}
const char** publish_devices()
{
	static const char* names[] = {kName,nullptr};
	return names;
}
device_hooks* find_device(const char* name)
{
	return name && !strcmp(name,kName) ? &sHooks : nullptr;
}
}
