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
#ifdef N150_M2_LIVE
#include "CandidateM2Module.h"
#endif
#include "CandidateBootResult.h"
#include "CandidatePlatformContract.h"
#include "CandidateReportState.h"
#include "PlatformReportAccess.h"
#include "NativeAmlVtd.h"
#include "NativePciLease.h"
#include "CandidateBootProfile.h"

namespace {
constexpr char kName[] = "misc/n150_run002";

status_t readPlatformV1(const n150_probe_snapshot& sample,n150_platform_status& out)
{
	n150_platform_contract_info* contract=nullptr;
	status_t status=get_module(RENKU_N150_PLATFORM_CONTRACT,
		reinterpret_cast<module_info**>(&contract));
	if (status!=B_OK) return status;
	if (!contract || !contract->diagnostics || !contract->describe
		|| !contract->retain || !contract->check || !contract->release
		|| !contract->translation || !contract->diagnosticsV2
		|| !contract->latchFailure) {
		put_module(RENKU_N150_PLATFORM_CONTRACT);
		return B_NOT_SUPPORTED;
	}
	n150_platform_status snapshot{};
	status=contract->diagnostics(&snapshot);
	if (status==B_OK) {
		n150_copy::NativeTranslatedHandoff handoff{};
		status=contract->translation(&handoff);
		if (status==B_OK && !handoff.complete()) status=B_BAD_DATA;
	}
	put_module(RENKU_N150_PLATFORM_CONTRACT);
	if (status!=B_OK) return status;

	const char* names[]={RENKU_N150_BOOT_PROFILE,RENKU_N150_PCI_LEASE,
		RENKU_N150_AML_VTD,RENKU_N150_DISPLAY_OWNER,RENKU_N150_BOOT_EXERCISE};
	uint32_t modules=UINT32_C(0x3);
	for (unsigned i=0;i<5;++i) {
		module_info* module=nullptr;
		status=get_module(names[i],&module);
		if (status==B_ENTRY_NOT_FOUND) continue;
		if (status!=B_OK) return status;
		const bool exact=module && module->name && strcmp(module->name,names[i])==0;
		put_module(names[i]);
		if (!exact) return B_BAD_DATA;
		modules|=UINT32_C(4)<<i;
	}
	if (!snapshot.cap) snapshot.cap=sample.cap;
	if (!snapshot.ecap) snapshot.ecap=sample.ecap;
	snapshot.version=1;
	snapshot.modules=modules;
	if (!n150_valid_platform_status_v1(snapshot)) return B_BAD_DATA;
	out=snapshot;
	return B_OK;
}

status_t openProbe(const char*,uint32 flags,void** cookie)
{
	if ((flags&O_ACCMODE)!=O_RDONLY || geteuid()!=0) return B_NOT_ALLOWED;
	auto* snapshot=static_cast<n150_probe_snapshot*>(malloc(sizeof(n150_probe_snapshot)));
	if (!snapshot) return B_NO_MEMORY;
	n150_probe_module_info* api=nullptr;
	status_t status=get_module(RENKU_N150_NO_SUBMIT_MODULE,
		reinterpret_cast<module_info**>(&api));
	if (status==B_OK) {
		status=api && api->probe ? api->probe(snapshot,sizeof(*snapshot)) : B_BAD_DATA;
		put_module(RENKU_N150_NO_SUBMIT_MODULE);
	}
	if (status!=B_OK) { free(snapshot); return status; }
	*cookie=snapshot;
	return B_OK;
}
status_t closeProbe(void*) { return B_OK; }
status_t freeProbe(void* cookie) { free(cookie); return B_OK; }

status_t readCandidateResult(n150_candidate_result& result)
{
	n150_candidate_boot_exercise* exercise=nullptr;
	const status_t status=get_module(RENKU_N150_BOOT_EXERCISE,
		reinterpret_cast<module_info**>(&exercise));
	if (status!=B_OK) return status;
	const status_t reportStatus=exercise && exercise->report
		? exercise->report(&result) : B_BAD_DATA;
	put_module(RENKU_N150_BOOT_EXERCISE);
	if (reportStatus!=B_OK || !n150_valid_outcome(result)) return B_BAD_DATA;
	return B_OK;
}

status_t readPlatformV2(const n150_probe_snapshot& sample,n150_platform_status_v2& out,
	n150_platform_status_v3* extended=nullptr)
{
	n150_platform_status_v2 details{};
	status_t status;
	if (extended) {
		n150_platform_report_info* view=nullptr;
		status=get_module(RENKU_N150_PLATFORM_REPORT_V3,reinterpret_cast<module_info**>(&view));
		if (status!=B_OK) return status;
		status=view && view->snapshot ? view->snapshot(extended) : B_NOT_SUPPORTED;
		put_module(RENKU_N150_PLATFORM_REPORT_V3);
		if (status!=B_OK) return status;
		if (!n150_valid_presence(*extended)) return B_BAD_DATA;
		details=extended->snapshot;
	} else {
		n150_platform_contract_info* contract=nullptr;
		status=get_module(RENKU_N150_PLATFORM_CONTRACT,reinterpret_cast<module_info**>(&contract));
		if (status!=B_OK) return status;
		status=contract && contract->diagnosticsV2
			? contract->diagnosticsV2(&details) : B_NOT_SUPPORTED;
		put_module(RENKU_N150_PLATFORM_CONTRACT);
		if (status!=B_OK) return status;
	}
	if (details.version!=2 || details.size!=sizeof(details)
		|| details.reserved || details.reserved2)
		return B_BAD_DATA;

	// Both public ABIs carry the same provider snapshot. The standalone v1
	// record adds only the live module inventory and the same no-submit CAP
	// sample; it may not hide a missing provider or synthesize NOT_RUN.
	n150_platform_status v1{};
	status=readPlatformV1(sample,v1);
	if (status!=B_OK) return status;
	if (!details.v1.cap) details.v1.cap=sample.cap;
	if (!details.v1.ecap) details.v1.ecap=sample.ecap;
	// Only the inventory is supplied by readPlatformV1. Do not mask a
	// provider version or live-boot disagreement by copying those fields.
	details.v1.modules=v1.modules;
	if (!n150_same_platform_status_v1(details.v1,v1)) return B_BAD_DATA;
	details.v1=v1;

	n150_candidate_result result{};
	status=readCandidateResult(result);
	if (status!=B_OK) return status;
	const bool reported=extended ? extended->cleanupReported!=0
		: details.cleanupStatus!=N150_NATIVE_STATUS_UNSET;
	if (!n150_merge_candidate_report(details,result,reported)
		|| !n150_valid_platform_status_v2(details,reported))
		return B_BAD_DATA;
	out=details;
	return B_OK;
}

struct PlatformReportV4ModuleLease {
	n150_platform_report_v4_info* provider=nullptr;
	bool held=false;
};
status_t acquirePlatformReportV4(void* cookie,
	int32_t (**snapshot)(n150_platform_status_v4*))
{
	auto& lease=*static_cast<PlatformReportV4ModuleLease*>(cookie);
	if (!snapshot || lease.held) return B_BAD_VALUE;
	const status_t status=get_module(RENKU_N150_PLATFORM_REPORT_V4,
		reinterpret_cast<module_info**>(&lease.provider));
	if (status!=B_OK) return status;
	lease.held=true;
	*snapshot=lease.provider ? lease.provider->snapshot : nullptr;
	return B_OK;
}
status_t releasePlatformReportV4(void* cookie)
{
	auto& lease=*static_cast<PlatformReportV4ModuleLease*>(cookie);
	if (!lease.held) return B_BAD_VALUE;
	const status_t status=put_module(RENKU_N150_PLATFORM_REPORT_V4);
	if (status==B_OK) {
		lease.provider=nullptr;
		lease.held=false;
	}
	return status;
}

status_t readPlatformV4(const n150_probe_snapshot& sample,n150_platform_status_v4& out)
{
	PlatformReportV4ModuleLease lease{};
	const n150_platform_report_v4_access access{&lease,
		acquirePlatformReportV4,releasePlatformReportV4};
	const status_t providerStatus=n150_read_platform_v4_snapshot(
		access,out,B_BAD_VALUE,B_NOT_SUPPORTED,B_BAD_DATA);
	if (providerStatus!=B_OK) return providerStatus;

	n150_platform_status v1{};
	status_t status=readPlatformV1(sample,v1);
	if (status!=B_OK) return status;
	auto& base=out.snapshot.snapshot;
	if (!base.v1.cap) base.v1.cap=sample.cap;
	if (!base.v1.ecap) base.v1.ecap=sample.ecap;
	base.v1.modules=v1.modules;
	if (!n150_same_platform_status_v1(base.v1,v1)) return B_BAD_DATA;
	base.v1=v1;

	n150_candidate_result result{};
	status=readCandidateResult(result);
	if (status!=B_OK) return status;
	if (!n150_merge_candidate_report(base,result,out.snapshot.cleanupReported!=0)
		|| !n150_validate_candidate_report_v4(result,v1,out))
		return B_BAD_DATA;
	return B_OK;
}

status_t reportControl(void* cookie,uint32 op,void* out,size_t bytes)
{
	if (geteuid()!=0 || !cookie || !out) return B_BAD_VALUE;
	const auto& sample=*static_cast<const n150_probe_snapshot*>(cookie);
	if (op==RENKU_N150_READ_SESSION) {
		n150_capture_session session{};
		if (bytes!=sizeof(session)) return B_BAD_VALUE;
		if (!n150_read_session(session)) return B_BAD_DATA;
		return user_memcpy(out,&session,bytes);
	}
#ifdef N150_M2_LIVE
	if (op==RENKU_N150_READ_M2) {
		if (bytes!=sizeof(n150_m2_record)) return B_BAD_VALUE;
		module_info* module=nullptr;
		const auto acquired=get_module(RENKU_N150_BOOT_M2,&module);
		if (acquired!=B_OK) return acquired;
		const auto* view=reinterpret_cast<n150_candidate_boot_m2*>(module);
		n150_m2_record record{};
		const auto read=view && view->snapshot ? view->snapshot(&record) : B_NOT_SUPPORTED;
		const auto released=put_module(RENKU_N150_BOOT_M2);
		if (read!=B_OK) return read;
		if (released!=B_OK) return released;
		if (!n150_valid_m2(record)) return B_BAD_DATA;
		return user_memcpy(out,&record,bytes);
	}
#endif
	if (op==RENKU_N150_READ_SUBMISSION) {
		if (bytes!=sizeof(n150_submission_record)) return B_BAD_VALUE;
		module_info* module=nullptr;
		const auto acquired=get_module(RENKU_N150_BOOT_SUBMISSION,&module);
		if (acquired!=B_OK) return acquired;
		const auto* view=reinterpret_cast<n150_candidate_boot_submission*>(module);
		n150_submission_record record{};
		const auto read=view && view->snapshot ? view->snapshot(&record) : B_NOT_SUPPORTED;
		const auto released=put_module(RENKU_N150_BOOT_SUBMISSION);
		if (read!=B_OK) return read;
		if (released!=B_OK) return released;
		if (!n150_valid_outcome(record.ledger) || !n150_valid_submission(record))
			return B_BAD_DATA;
		return user_memcpy(out,&record,bytes);
	}
	if (op==RENKU_N150_READ_SCANOUT) {
		if (bytes!=sizeof(n150_scanout_detail)) return B_BAD_VALUE;
		n150_platform_contract_info* api=nullptr;
		status_t r=get_module(RENKU_N150_PLATFORM_CONTRACT,reinterpret_cast<module_info**>(&api));
		if (r!=B_OK) return r;
		n150_scanout_detail detail{};
		r=api && api->scanoutDetail ? api->scanoutDetail(&detail) : B_NOT_SUPPORTED;
		put_module(RENKU_N150_PLATFORM_CONTRACT);
		if (r!=B_OK) return r;
		if (detail.version!=1 || detail.size!=sizeof(detail) || detail.reserved
			|| detail.cause>6) return B_BAD_DATA;
		return user_memcpy(out,&detail,bytes);
	}
	if (op==RENKU_N150_READ_PLATFORM_V4) {
		if (bytes!=sizeof(n150_platform_status_v4)) return B_BAD_VALUE;
		n150_platform_status_v4 status{};
		const status_t result=readPlatformV4(sample,status);
		return result==B_OK ? user_memcpy(out,&status,sizeof(status)) : result;
	}
	if (op==RENKU_N150_READ_PLATFORM_V3) {
		if (bytes!=sizeof(n150_platform_status_v3)) return B_BAD_VALUE;
		n150_platform_status_v3 x{};
		const status_t result=readPlatformV2(sample,x.snapshot,&x);
		if (result!=B_OK) return result;
		if (!n150_valid_platform_status_v3(x)) return B_BAD_DATA;
		return user_memcpy(out,&x,sizeof(x));
	}
	if (op==RENKU_N150_READ_PLATFORM_V2) {
		if (bytes!=sizeof(n150_platform_status_v2)) return B_BAD_VALUE;
		n150_platform_status_v2 status{};
		const status_t result=readPlatformV2(sample,status);
		return result==B_OK ? user_memcpy(out,&status,sizeof(status)) : result;
	}
	if (op==RENKU_N150_READ_PLATFORM) {
		if (bytes!=sizeof(n150_platform_status)) return B_BAD_VALUE;
		n150_platform_status status{};
		const status_t result=readPlatformV1(sample,status);
		return result==B_OK ? user_memcpy(out,&status,sizeof(status)) : result;
	}
	if (op==RENKU_N150_READ_EFI_INVENTORY) {
		if (bytes!=sizeof(n150_efi_inventory_status)) return B_BAD_VALUE;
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
	if (op==RENKU_N150_READ_BOOT_RESULT) {
		if (bytes!=sizeof(n150_candidate_result)) return B_BAD_VALUE;
		n150_candidate_result result{};
		const status_t status=readCandidateResult(result);
		return status==B_OK ? user_memcpy(out,&result,sizeof(result)) : status;
	}
	return B_NOT_SUPPORTED;
}

status_t readProbe(void* cookie,off_t position,void* user,size_t* length)
{
	const size_t maxBytes=sizeof(n150_probe_report);
	const size_t requested=*length;
	*length=0;
	if (position<0) return B_BAD_VALUE;
	if (uint64(position)>=maxBytes || !requested) return B_OK;
	const size_t available=maxBytes-size_t(position);
	const size_t count=requested<available ? requested : available;
	const status_t status=user_memcpy(user,
		static_cast<const uint8_t*>(cookie)+position,count);
	if (status==B_OK) *length=count;
	return status;
}
status_t noWrite(void*,off_t,const void*,size_t* length)
{
	*length=0;
	return B_NOT_ALLOWED;
}
device_hooks sHooks={openProbe,closeProbe,freeProbe,reportControl,readProbe,noWrite,
	nullptr,nullptr,nullptr,nullptr};
}
extern "C" {
int32 api_version=B_CUR_DRIVER_API_VERSION;
status_t init_hardware() { return B_OK; }
status_t init_driver() { return B_OK; }
void uninit_driver() {}
const char** publish_devices()
{
	static const char* names[]={kName,nullptr};
	return names;
}
device_hooks* find_device(const char* name)
{
	return name && !strcmp(name,kName) ? &sHooks : nullptr;
}
}
