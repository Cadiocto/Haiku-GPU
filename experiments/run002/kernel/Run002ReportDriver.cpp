// SPDX-License-Identifier: MIT
#include <Drivers.h>
#include <KernelExport.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "Run002Probe.h"
#include <boot/n150_efi_reservations.h>
#include <boot_item.h>
#include "CandidateBootExercise.h"
#include "CandidateBootResult.h"
#include "CandidatePlatformContract.h"
#include "NativeAmlVtd.h"
#include "NativePciLease.h"
#include "CandidateBootProfile.h"

namespace {
constexpr char kName[] = "misc/n150_run002";
status_t openProbe(const char*, uint32 flags, void** cookie)
{
	if ((flags & O_ACCMODE) != O_RDONLY || geteuid() != 0) return B_NOT_ALLOWED;
	auto* report = static_cast<n150_probe_snapshot*>(malloc(sizeof(n150_probe_snapshot)));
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
status_t reportControl(void* cookie,uint32 op,void* out,size_t bytes)
{
	if (op==RENKU_N150_READ_PLATFORM_V2) {
		if (geteuid()!=0 || !cookie || !out || bytes!=sizeof(n150_platform_status_v2))
			return B_BAD_VALUE;
		n150_platform_contract_info* c=nullptr;
		status_t status=get_module(RENKU_N150_PLATFORM_CONTRACT,reinterpret_cast<module_info**>(&c));
		if (status!=B_OK) return status;
		n150_platform_status_v2 details{};
		status=c && c->diagnosticsV2 ? c->diagnosticsV2(&details) : B_NOT_SUPPORTED;
		put_module(RENKU_N150_PLATFORM_CONTRACT);
		if (status!=B_OK) return status;
		if (details.version!=2 || details.size!=sizeof(details))
			return B_BAD_DATA;

		// Read-only query: this never starts the candidate exercise.
		n150_candidate_result result{};
		n150_candidate_boot_exercise* exercise=nullptr;
		const status_t found=get_module(RENKU_N150_BOOT_EXERCISE,
			reinterpret_cast<module_info**>(&exercise));
		if (found==B_OK) {
			status=exercise && exercise->report ? exercise->report(&result) : B_BAD_DATA;
			put_module(RENKU_N150_BOOT_EXERCISE);
			if (status!=B_OK || !n150_valid_outcome(result)) return B_BAD_DATA;
			switch (result.outcome) {
				case N150_NOT_RUN: details.outcome=N150_REPORT_NOT_RUN; break;
				case N150_RUNNING: details.outcome=N150_REPORT_RUNNING; break;
				case N150_BLOCKED: details.outcome=N150_REPORT_BLOCKED; break;
				case N150_FAILED: details.outcome=N150_REPORT_FAILED; break;
				case N150_QUARANTINED: details.outcome=N150_REPORT_QUARANTINED; break;
				case N150_HARDWARE_PASSED: details.outcome=N150_REPORT_HARDWARE_PASSED; break;
				default: return B_BAD_DATA;
			}
			details.verification=result.outcome==N150_NOT_RUN ? N150_VERIFY_NOT_RUN
				: result.verified==N150_EXEC_BOTH ? N150_VERIFY_COMPLETE
				: result.verified ? N150_VERIFY_PARTIAL : N150_VERIFY_NONE;
			if (result.outcome==N150_HARDWARE_PASSED && result.verified==N150_EXEC_BOTH
				&& result.teardown==B_OK)
				details.gpuSubmission=N150_GPU_RETIRED;
			else if (result.outcome==N150_QUARANTINED && result.submitted)
				details.gpuSubmission=N150_GPU_UNCERTAIN;
			else if (result.submitted)
				details.gpuSubmission=N150_GPU_PUBLISHED;
			else
				details.gpuSubmission=N150_GPU_NONE;
		} else if (found==B_ENTRY_NOT_FOUND) {
			details.outcome=N150_REPORT_NOT_RUN;
			details.gpuSubmission=N150_GPU_NONE;
			details.verification=N150_VERIFY_NOT_RUN;
		} else {
			return found;
		}
		if (!n150_valid_platform_status_v2(details)) return B_BAD_DATA;
		return user_memcpy(out,&details,sizeof(details));
	}
	if (op==RENKU_N150_READ_PLATFORM) {
		if (geteuid()!=0 || !cookie || !out || bytes!=sizeof(n150_platform_status)) return B_BAD_VALUE;
		const auto& sample=*static_cast<const n150_probe_snapshot*>(cookie);
		n150_platform_status s{};
		n150_platform_contract_info* c=nullptr;
		if (get_module(RENKU_N150_PLATFORM_CONTRACT,reinterpret_cast<module_info**>(&c))==B_OK) {
			if (c && c->diagnostics && c->diagnostics(&s)==B_OK) {
				s.modules=1;
				n150_copy::NativeTranslatedHandoff h{};
				if (c->describe && c->retain && c->check && c->release && c->translation
					&& c->translation(&h)==B_OK && h.complete()) s.modules|=2;
			}
			put_module(RENKU_N150_PLATFORM_CONTRACT);
		}
		const char* names[]={RENKU_N150_BOOT_PROFILE,RENKU_N150_PCI_LEASE,RENKU_N150_AML_VTD,
			RENKU_N150_DISPLAY_OWNER,RENKU_N150_BOOT_EXERCISE};
		for (unsigned i=0;i<5;++i) {
			module_info* m=nullptr;
			if (get_module(names[i],&m)==B_OK) {
				if (m && strcmp(m->name,names[i])==0) s.modules|=4u<<i;
				put_module(names[i]);
			}
		}
		if (!s.cap) { s.cap=sample.cap; s.ecap=sample.ecap; }
		s.version=1;
		return user_memcpy(out,&s,bytes);
	}
	if (op==RENKU_N150_READ_EFI_INVENTORY) {
		if (geteuid()!=0 || !out || bytes!=sizeof(n150_efi_inventory_status))
			return B_BAD_VALUE;
		size_t length=0;
		const auto* item=get_boot_item(N150_EFI_INVENTORY_ITEM,&length);
		n150_efi_inventory_status info{1,item ? 2u : 0u,0,0};
		if (item && length==sizeof(n150_efi::Inventory)
			&& reinterpret_cast<uintptr_t>(item)%alignof(n150_efi::Inventory)==0) {
			const auto& map=*static_cast<const n150_efi::Inventory*>(item);
			if (n150_efi::valid(map)) info={1,1,map.count,uint32_t(length)};
		}
		return user_memcpy(out,&info,sizeof(info));
	}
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
