// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <kernel.h>
#include <lock.h>
#include <stdlib.h>
#include <string.h>
#include <new>
#include <util/kernel_cpp.h>
#include "NativeRenderService.h"
#include "RenderTransaction.h"
#include "CandidateBootProfile.h"

#ifdef N150_JOINED_LIVE
#include "LiveRender.h"
#endif
using namespace n150_copy;
namespace {
mutex sLock;
TransitionClock sClock;
RenderOutput sOutput;
CandidateEngineOwner* sOwner=nullptr;
bool sAttempted=false,sQuarantined=false;
#ifndef N150_JOINED_LIVE
n150_candidate_boot_profile* sProvider=nullptr;
bool sProfileMissing=false;
void dropProfile()
{
	// A failed put consumes this reference. Preserve the first failure
	// separately and do not permit another acquisition on this epoch.
	if (put_module(RENKU_N150_BOOT_PROFILE)!=B_OK) sQuarantined=true;
}
#endif
status_t sLastStatus=B_NOT_ALLOWED;
unsigned sReferences=0;
bool sFinished=false;

#ifndef N150_JOINED_LIVE
status_t ensureOwner()
{
	if (sQuarantined) return B_BUSY;
	if (sFinished) return sLastStatus==B_OK ? B_NOT_ALLOWED:sLastStatus;
	if (sOwner) return B_OK;
	if (sAttempted) return sLastStatus;
	sAttempted=true;
	n150_candidate_boot_profile* provider=nullptr;
	status_t result=get_module(RENKU_N150_BOOT_PROFILE,
		reinterpret_cast<module_info**>(&provider));
	if (result!=B_OK) {
		// No provider reference was obtained or profile evaluated. Only a
		// completely new set of clients can retry this discovery failure.
		sProfileMissing=result==B_ENTRY_NOT_FOUND;
		sLastStatus=result;
		return result;
	}
	CandidateBootProfile profile{};
	result=provider && provider->qualified ? provider->qualified(profile) : B_NOT_SUPPORTED;
	if (result!=B_OK) {
		dropProfile();
		sLastStatus=result;
		return result;
	}
	auto* owner=new(std::nothrow) CandidateEngineOwner(profile.vtd,profile.power,
		profile.hardware,profile.context,profile.authority,profile.translated);
	if (!owner) {
		dropProfile();
		sLastStatus=B_NO_MEMORY;
		return sLastStatus;
	}
	result=owner->start(profile.registers,profile.allowed,profile.wake);
	if (result==B_OK && !owner->beginRenewableSeries()) result=B_NOT_ALLOWED;
	if (result!=B_OK) {
		const status_t cleanup=owner->close();
		if (cleanup==B_OK) {
			delete owner;
			dropProfile();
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

#endif

template<class Request,class Wire>
status_t run(uint64_t client,const Wire* request,
	const void* source,void* destination)
{
	if (!client || !request || !destination) return B_BAD_VALUE;
	Request blt{};
	static_assert(sizeof(blt)==sizeof(*request));
	memcpy(&blt,request,sizeof(blt));
	if (!validBltRequest(blt) || needsSource(blt)!=(source!=nullptr))
		return B_BAD_VALUE;

#ifdef N150_JOINED_LIVE
	// A user request cannot enter the publisher's exclusive boot series,
	// including the interval between a LOAD and independent readback.
	return B_NOT_ALLOWED;
#else
	mutex_lock(&sLock);
	const auto finish=[&](status_t value) {
		if (!sFinished) sLastStatus=value;
		if (value!=B_OK) sFinished=true;
		mutex_unlock(&sLock);
		return value;
	};
	if (gKernelShutdown) return finish(B_NOT_ALLOWED);
	status_t result=ensureOwner();
	if (result!=B_OK) return finish(result);
	const auto state=sOutput.execute(blt,source,destination,[&](void* resultBits) {
		return renderTransaction(*sOwner,sClock,client,blt,source,resultBits,
			[] { return system_time(); },[] { return gKernelShutdown; },[] { snooze(100); });
	});
	if (state!=JobStatus::Verified) sOwner->reportRenderFailure(state);
	switch (state) {
		case JobStatus::Verified: return finish(B_OK);
		case JobStatus::Mismatch: return finish(B_BAD_DATA);
		case JobStatus::Busy: return finish(B_BUSY);
		case JobStatus::CleanupPending:
		case JobStatus::PublicationUncertain:
		case JobStatus::Quarantine:
			sQuarantined=true;
			return finish(B_BUSY);
		default: return finish(B_NOT_ALLOWED);
	}
#endif
}

status_t execute(uint64_t client,const n150_render_blt* request,
	const void* source,void* destination)
{
	return run<BltRequest>(client,request,source,destination);
}

status_t executeBatch(uint64_t client,const n150_render_batch* request,
	const void* source,void* destination)
{
	return run<BltBatch>(client,request,source,destination);
}

status_t query(uint32_t* state,int32_t* nativeStatus)
{
	if (!state || !nativeStatus) return B_BAD_VALUE;
	mutex_lock(&sLock);
	*state=sQuarantined ? N150_RENDER_BACKEND_QUARANTINED
#ifndef N150_JOINED_LIVE
		: sOwner && !sFinished && !gKernelShutdown && sLastStatus==B_OK ? N150_RENDER_BACKEND_READY
#endif
		: sAttempted ? N150_RENDER_BACKEND_BLOCKED : N150_RENDER_BACKEND_NOT_STARTED;
	*nativeStatus=*state==N150_RENDER_BACKEND_READY ? B_OK
		: sLastStatus!=B_OK ? sLastStatus : sQuarantined ? B_BUSY:B_NOT_ALLOWED;
	mutex_unlock(&sLock);
	return B_OK;
}

// This provider cannot issue a second boot epoch. Do not retain a
// translated root merely because the service module is B_KEEP_LOADED.
status_t releaseOwner()
{
#ifdef N150_JOINED_LIVE
	// A client reference never owns the panel publisher's lease.
	return sQuarantined ? B_BUSY:B_OK;
#else
	if (sOwner && sOwner->close()!=B_OK) {
		sQuarantined=sFinished=true;
		return B_BUSY;
	}
	delete sOwner; sOwner=nullptr;
	sOutput.clearAfterRetirement();
	auto* held=sProvider;
	sProvider=nullptr;
	if (sProfileMissing && !held && !sQuarantined && !gKernelShutdown) {
		sProfileMissing=sFinished=sAttempted=false;
		sLastStatus=B_NOT_ALLOWED;
	} else if (sAttempted) sFinished=true;
	if (held && put_module(RENKU_N150_BOOT_PROFILE)!=B_OK) {
		sQuarantined=sFinished=true;
		return B_BUSY;
	}
	return B_OK;
#endif
}

status_t reference(bool opening)
{
	mutex_lock(&sLock);
	status_t result=B_OK;
	if (opening && sReferences==UINT32_MAX) result=B_BUSY;
	else if (opening) ++sReferences;
	else if (!sReferences) result=B_BAD_VALUE;
	else if (!--sReferences) result=releaseOwner();
	mutex_unlock(&sLock);
	return result;
}

status_t serviceOps(int32 op,...)
{
	if (op==B_MODULE_INIT) {
		mutex_init(&sLock,"n150 native render owner");
		return B_OK;
	}
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	mutex_lock(&sLock);
	if (sReferences || sQuarantined
#ifdef N150_JOINED_LIVE
		|| sOwner
#endif
		|| releaseOwner()!=B_OK) {
		mutex_unlock(&sLock);
		return B_BUSY;
	}
#ifndef N150_JOINED_LIVE
	sProfileMissing=sFinished=false;
	sAttempted=false; sQuarantined=false; sLastStatus=B_NOT_ALLOWED; sClock={};
#endif
	mutex_unlock(&sLock);
	mutex_destroy(&sLock);
	return B_OK;
}
}
n150_render_service_info gN150RenderService={
	{RENKU_N150_RENDER_SERVICE,B_KEEP_LOADED,serviceOps},execute,query,reference,executeBatch
};
#ifdef N150_JOINED_LIVE
#include "LiveRender.inc"
#endif
