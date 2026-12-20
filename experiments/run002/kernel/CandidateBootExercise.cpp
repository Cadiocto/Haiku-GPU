// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <kernel.h>
#include <lock.h>
#include "CandidateBootExercise.h"
#include "CandidateBootProfile.h"
#include "CandidatePlatformContract.h"
#include "util/kernel_cpp.h"

using namespace n150_copy;
static_assert(uint32_t(JobStatus::Verified)==N150_EXEC_JOB_VERIFIED);
static_assert(uint32_t(Result::Passed)==N150_EXEC_DATA_PASSED);
namespace {
mutex sLock;
bool sTried=false;
n150_candidate_result sResult{};
n150_candidate_boot_profile* sProvider=nullptr;
CandidateEngineOwner* sOwner=nullptr;

JobStatus verifyOperation(CandidateEngineOwner& owner,uint64_t client,Pattern p,Check& evidence,bool& submitted)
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
	submitted=true;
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
	sResult.outcome=N150_RUNNING;
	mutex_unlock(&sLock);
	n150_candidate_result result{};
	bool blocked=false,retained=false;
	result.copy=result.fill=uint32_t(JobStatus::Blocked);
	result.copyResult=result.fillResult=uint32_t(Result::BadInput);
	const uint64_t started=uint64_t(system_time());
	CandidateBootProfile profile{};
	result.startup=get_module(RENKU_N150_BOOT_PROFILE,reinterpret_cast<module_info**>(&sProvider));
	if (result.startup==B_OK) result.startup=sProvider->qualified(profile);
	blocked=result.startup!=B_OK;
	if (result.startup==B_OK) {
		sOwner=new(std::nothrow) CandidateEngineOwner(profile.vtd,profile.power,profile.hardware,
			profile.context,profile.authority,profile.translated);
		result.startup=sOwner ? sOwner->start(profile.registers,profile.allowed,profile.wake)
			: B_NO_MEMORY;
		blocked=result.startup==B_NOT_ALLOWED || result.startup==B_NOT_SUPPORTED
			|| result.startup==B_BAD_DATA;
	}
	if (result.startup==B_OK) {
		Check evidence{Result::BadInput,0,0};
		bool submitted=false;
		const auto pair=verifyOperation(*sOwner,1,{false,0x71a4d639,true,true},evidence,submitted);
		blocked=pair==JobStatus::Blocked;
		retained=pair==JobStatus::Quarantine;
		if (submitted) result.submitted|=N150_EXEC_COPY|N150_EXEC_FILL;
		result.copy=result.fill=uint32_t(pair);
		result.copyResult=uint32_t(evidence.result);
		result.fillResult=uint32_t(evidence.fillResult);
		// Only interpret component checks after proven retirement and cleanup.
		if (submitted && (pair==JobStatus::Verified || pair==JobStatus::Mismatch)) {
			result.copy=uint32_t(evidence.result==Result::Passed ? JobStatus::Verified : JobStatus::Mismatch);
			result.fill=uint32_t(evidence.fillResult==Result::Passed ? JobStatus::Verified : JobStatus::Mismatch);
			if (evidence.result==Result::Passed) result.verified|=N150_EXEC_COPY;
			if (evidence.fillResult==Result::Passed) result.verified|=N150_EXEC_FILL;
		}
	}
	result.teardown=retained ? B_BUSY : sOwner ? sOwner->close() : B_OK;
	if (result.teardown==B_OK) {
		delete sOwner; sOwner=nullptr;
		if (sProvider) { put_module(RENKU_N150_BOOT_PROFILE); sProvider=nullptr; }
	}
	// A quarantined module stays resident even after the display closes.
	const uint64_t stopped=uint64_t(system_time());
	result.elapsedUs=stopped>=started ? stopped-started : 0;
	result.outcome=n150_finish_outcome(result,blocked,retained);
	if (result.outcome==N150_HARDWARE_PASSED) {
		n150_platform_contract_info* c=nullptr;
		n150_platform_status detail{};
		if (get_module(RENKU_N150_PLATFORM_CONTRACT,reinterpret_cast<module_info**>(&c))==B_OK) {
			if (c && c->diagnostics) c->diagnostics(&detail);
			put_module(RENKU_N150_PLATFORM_CONTRACT);
		}
		if (!detail.liveBoot || !detail.parked || !detail.restored || detail.picture!=1
			|| !detail.formatKnown || !detail.selectedAw || detail.phase!=N150_COMPLETE) {
			result.outcome=N150_FAILED;
			result.verified=0; // no end-to-end pass when the panel changed
		}
	}
	mutex_lock(&sLock);
	sResult=result;
	mutex_unlock(&sLock);
	if (result.outcome==N150_HARDWARE_PASSED) return B_OK;
	if (result.outcome==N150_QUARANTINED) return B_BUSY;
	return result.startup!=B_OK ? result.startup
		: result.outcome==N150_BLOCKED ? B_NOT_ALLOWED : B_ERROR;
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
