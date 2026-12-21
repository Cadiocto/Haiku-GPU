// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <kernel.h>
#include <lock.h>
#include <stdlib.h>
#include <string.h>
#include <new>
#include <util/kernel_cpp.h>
#include "NativeRenderService.h"
#include "CandidateBootProfile.h"

using namespace n150_copy;
namespace {
mutex sLock;
CandidateEngineOwner* sOwner=nullptr;
n150_candidate_boot_profile* sProvider=nullptr;
bool sAttempted=false,sQuarantined=false;
status_t sLastStatus=B_NOT_ALLOWED;

status_t ensureOwner()
{
	if (sOwner) return sQuarantined ? B_BUSY : B_OK;
	if (sAttempted) return sLastStatus;
	sAttempted=true;
	n150_candidate_boot_profile* provider=nullptr;
	status_t result=get_module(RENKU_N150_BOOT_PROFILE,
		reinterpret_cast<module_info**>(&provider));
	if (result!=B_OK) { sLastStatus=result; return result; }
	CandidateBootProfile profile{};
	result=provider && provider->qualified ? provider->qualified(profile) : B_NOT_SUPPORTED;
	if (result!=B_OK) {
		put_module(RENKU_N150_BOOT_PROFILE);
		sLastStatus=result;
		return result;
	}
	auto* owner=new(std::nothrow) CandidateEngineOwner(profile.vtd,profile.power,
		profile.hardware,profile.context,profile.authority,profile.translated);
	if (!owner) {
		put_module(RENKU_N150_BOOT_PROFILE);
		sLastStatus=B_NO_MEMORY;
		return sLastStatus;
	}
	result=owner->start(profile.registers,profile.allowed,profile.wake);
	if (result!=B_OK) {
		const status_t cleanup=owner->close();
		if (cleanup==B_OK) {
			delete owner;
			put_module(RENKU_N150_BOOT_PROFILE);
		} else {
			sOwner=owner;
			sProvider=provider;
			sQuarantined=true;
		}
		sLastStatus=result;
		return result;
	}
	sOwner=owner;
	sProvider=provider; // provider reference protects the exact native contract
	sLastStatus=B_OK;
	return B_OK;
}

status_t execute(uint64_t client,const n150_render_blt* request,
	const void* source,void* destination)
{
	if (!client || !request || !destination) return B_BAD_VALUE;
	BltRequest blt{};
	static_assert(sizeof(blt)==sizeof(*request));
	memcpy(&blt,request,sizeof(blt));
	if (!validBltRequest(blt)
		|| (blt.operation==uint32_t(BltOperation::Copy) && !source)
		|| (blt.operation==uint32_t(BltOperation::Fill) && source))
		return B_BAD_VALUE;

	mutex_lock(&sLock);
	const auto finish=[&](status_t value) {
		sLastStatus=value;
		mutex_unlock(&sLock);
		return value;
	};
	if (gKernelShutdown) return finish(B_NOT_ALLOWED);
	status_t result=ensureOwner();
	if (result!=B_OK) return finish(result);
	JobStatus state=sOwner->prepareBlt(client,blt,source,destination);
	if (state!=JobStatus::Ready)
		return finish(state==JobStatus::Busy ? B_BUSY : B_NOT_ALLOWED);
	const uint64_t now=uint64_t(system_time());
	if (now>UINT64_MAX-90000 || gKernelShutdown) {
		sOwner->cancel(client);
		return finish(B_NOT_ALLOWED);
	}
	state=sOwner->submit(client,now+90000);
	if (state!=JobStatus::Submitted) {
		if (state==JobStatus::PublicationUncertain || state==JobStatus::Quarantine) {
			sQuarantined=true;
			sLastStatus=B_BUSY;
			return finish(B_BUSY);
		}
		return finish(state==JobStatus::CleanupPending ? B_BUSY : B_NOT_ALLOWED);
	}
	Check evidence{Result::BadInput,0,0};
	for (unsigned i=0;i<1000;++i) {
		if (gKernelShutdown) {
			sQuarantined=true; sLastStatus=B_BUSY;
			return finish(B_BUSY);
		}
		state=sOwner->poll(evidence);
		if (state==JobStatus::Pending || state==JobStatus::Busy) {
			snooze(100);
			continue;
		}
		if (state==JobStatus::Verified) return finish(B_OK);
		if (state==JobStatus::Mismatch) return finish(B_BAD_DATA);
		if (state==JobStatus::Quarantine || state==JobStatus::PublicationUncertain) {
			sQuarantined=true; sLastStatus=B_BUSY;
			return finish(B_BUSY);
		}
		return finish(state==JobStatus::CleanupPending ? B_BUSY : B_ERROR);
	}
	sQuarantined=true;
	sLastStatus=B_BUSY;
	return finish(B_BUSY);
}

status_t query(uint32_t* state,int32_t* nativeStatus)
{
	if (!state || !nativeStatus) return B_BAD_VALUE;
	mutex_lock(&sLock);
	*state=sQuarantined ? N150_RENDER_BACKEND_QUARANTINED
		: sOwner && sLastStatus==B_OK ? N150_RENDER_BACKEND_READY
		: sAttempted ? N150_RENDER_BACKEND_BLOCKED : N150_RENDER_BACKEND_NOT_STARTED;
	*nativeStatus=sLastStatus;
	mutex_unlock(&sLock);
	return B_OK;
}

status_t serviceOps(int32 op,...)
{
	if (op==B_MODULE_INIT) {
		mutex_init(&sLock,"n150 native render owner");
		return B_OK;
	}
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	mutex_lock(&sLock);
	if (sOwner && sOwner->close()!=B_OK) {
		mutex_unlock(&sLock);
		return B_BUSY;
	}
	delete sOwner; sOwner=nullptr;
	if (sProvider) put_module(RENKU_N150_BOOT_PROFILE);
	sProvider=nullptr;
	sAttempted=false; sQuarantined=false; sLastStatus=B_NOT_ALLOWED;
	mutex_unlock(&sLock);
	mutex_destroy(&sLock);
	return B_OK;
}
}
n150_render_service_info gN150RenderService={
	{RENKU_N150_RENDER_SERVICE,B_KEEP_LOADED,serviceOps},execute,query
};
