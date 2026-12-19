// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <kernel.h>
#include <lock.h>
#include "CandidateBootExercise.h"
#include "CandidateBootProfile.h"
#include "util/kernel_cpp.h"

using namespace n150_copy;
namespace {
mutex sLock;
bool sTried=false;
n150_candidate_result sResult{};
n150_candidate_boot_profile* sProvider=nullptr;
CandidateEngineOwner* sOwner=nullptr;

JobStatus verifyOperation(CandidateEngineOwner& owner,uint64_t client,Pattern p,Check& evidence)
{
	auto r=owner.prepare(client,p);
	if (r!=JobStatus::Ready) return r;
	const uint64_t start=uint64_t(system_time());
	if (start>UINT64_MAX-90000 || gKernelShutdown) {
		owner.cancel(client);
		return JobStatus::Cancelled;
	}
	r=owner.submit(client,start+90000);
	if (r!=JobStatus::Submitted) return r;
	for (unsigned i=0;i<1000;++i) {
		r=owner.poll(evidence);
		if (r!=JobStatus::Pending && r!=JobStatus::Busy) return r;
		snooze(100);
	}
	// The driver keeps custody of the command. Do not mask an unretired
	// job as cancelled or proceed to fill if the clock stopped advancing.
	return JobStatus::Quarantine;
}
status_t launch()
{
	mutex_lock(&sLock);
	if (sTried || gKernelShutdown) {
		mutex_unlock(&sLock);
		return B_NOT_ALLOWED;
	}
	sTried=true;
	sResult.phase=1;
	mutex_unlock(&sLock);
	n150_candidate_result result{};
	result.phase=2;
	result.copy=result.fill=uint32_t(JobStatus::Blocked);
	result.copyResult=result.fillResult=uint32_t(Result::BadInput);
	const uint64_t started=uint64_t(system_time());
	CandidateBootProfile profile{};
	result.startup=get_module(RENKU_N150_BOOT_PROFILE,reinterpret_cast<module_info**>(&sProvider));
	if (result.startup==B_OK) result.startup=sProvider->qualified(profile);
	if (result.startup==B_OK) {
		sOwner=new(std::nothrow) CandidateEngineOwner(profile.vtd,profile.power,profile.hardware,
			profile.context,profile.authority);
		result.startup=sOwner ? sOwner->start(profile.registers,profile.allowed,profile.wake)
			: B_NO_MEMORY;
	}
	if (result.startup==B_OK) {
		Check evidence{Result::BadInput,0,0};
		const auto copy=verifyOperation(*sOwner,1,{},evidence);
		result.copy=uint32_t(copy);
		result.copyResult=uint32_t(evidence.result);
		if (copy==JobStatus::Verified) {
			evidence={Result::BadInput,0,0};
			result.fill=uint32_t(verifyOperation(*sOwner,2,{true,0x71a4d639,true},evidence));
			result.fillResult=uint32_t(evidence.result);
		}
	}
	result.teardown=sOwner ? sOwner->close() : B_OK;
	if (result.teardown==B_OK) {
		delete sOwner; sOwner=nullptr;
		if (sProvider) { put_module(RENKU_N150_BOOT_PROFILE); sProvider=nullptr; }
	} else {
		// Module flag KEEP_LOADED prevents the add-on going away after the
		// display node closes. Do not drop the profiled authority on loss.
		result.phase=3;
	}
	const uint64_t stopped=uint64_t(system_time());
	result.elapsedUs=stopped>=started ? stopped-started : 0;
	mutex_lock(&sLock);
	sResult=result;
	mutex_unlock(&sLock);
	return result.teardown==B_OK ? result.startup : B_BUSY;
}
status_t report(n150_candidate_result* out)
{
	if (!out) return B_BAD_VALUE;
	mutex_lock(&sLock);
	*out=sResult;
	out->version=RENKU_N150_BOOT_RESULT_VERSION; out->size=sizeof(*out);
	mutex_unlock(&sLock);
	return B_OK;
}
status_t exerciseOps(int32 op,...)
{
	if (op==B_MODULE_INIT) { mutex_init(&sLock,"n150 boot exercise"); return B_OK; }
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	if (sOwner || sProvider) return B_BUSY;
	mutex_destroy(&sLock);
	return B_OK;
}
}
n150_candidate_boot_exercise gN150BootExercise={{RENKU_N150_BOOT_EXERCISE,B_KEEP_LOADED,exerciseOps},
	launch,report};
