// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <kernel.h>
#include <lock.h>
#include "CandidateBootExercise.h"
#include "CandidateBootProfile.h"
#include "CandidatePlatformContract.h"
#include "CandidateBootLifecycle.h"
#include "CandidateReportState.h"
#include "util/kernel_cpp.h"

using namespace n150_copy;
static_assert(uint32_t(JobStatus::Verified)==N150_EXEC_JOB_VERIFIED);
static_assert(uint32_t(JobStatus::Mismatch)==N150_EXEC_JOB_MISMATCH);
static_assert(uint32_t(JobStatus::Quarantine)==N150_EXEC_JOB_QUARANTINE);
static_assert(uint32_t(JobStatus::CleanupPending)==N150_EXEC_JOB_CLEANUP_PENDING);
static_assert(uint32_t(JobStatus::PublicationUncertain)==N150_EXEC_JOB_PUBLICATION_UNCERTAIN);
static_assert(uint32_t(Result::Passed)==N150_EXEC_DATA_PASSED);
namespace {
mutex sLock;
bool sTried=false,sPutLost=false;
n150_candidate_result sResult{};
struct PhaseTimes {
	uint64_t start=0,prepare=0,submit=0,poll=0,returned=0;
};
struct FinalTrace {
	PhaseTimes times{};
	PrepareDiagnostic prepare{};
	n150_platform_status_v4 platform{};
	n150_scanout_detail scanout{};
	bool haveV3=false,haveV4=false,haveScanout=false;
};
FinalTrace sTrace{};
unsigned sPending=0;
n150_candidate_boot_profile* sProvider=nullptr;
CandidateEngineOwner* sOwner=nullptr;

void latchCandidateFailure(uint32_t stage,uint32_t code,int32_t nativeStatus)
{
	n150_platform_contract_info* contract=nullptr;
	if (get_module(RENKU_N150_PLATFORM_CONTRACT,
			reinterpret_cast<module_info**>(&contract))!=B_OK)
		return;
	if (contract && contract->latchFailure)
		contract->latchFailure(stage,code,nativeStatus);
	put_module(RENKU_N150_PLATFORM_CONTRACT);
}
bool platformCleanupFailed()
{
	n150_platform_contract_info* contract=nullptr;
	if (get_module(RENKU_N150_PLATFORM_CONTRACT,
			reinterpret_cast<module_info**>(&contract))!=B_OK)
		return true; // An unavailable provider cannot confirm a clean release.
	n150_platform_status_v2 status{};
	const status_t result=contract && contract->diagnosticsV2
		? contract->diagnosticsV2(&status) : B_NOT_SUPPORTED;
	put_module(RENKU_N150_PLATFORM_CONTRACT);
	// In particular, legacy v2 refuses an ambiguous raw cleanup INT32_MIN.
	if (result!=B_OK || status.version!=2 || status.size!=sizeof(status)) return true;
	return status.cleanupStatus!=N150_NATIVE_STATUS_UNSET && status.cleanupStatus!=B_OK;
}

JobStatus verifyPair(CandidateEngineOwner& owner,uint64_t client,Pattern p,Check& evidence,
	bool& submitted,PhaseTimes& times)
{
	times.prepare=uint64_t(system_time());
	auto r=owner.prepare(client,p);
	if (r!=JobStatus::Ready) return r;
	const uint64_t start=times.submit=uint64_t(system_time());
	if (start>UINT64_MAX-90000 || gKernelShutdown) {
		owner.cancel(client);
		return JobStatus::Cancelled;
	}
	r=owner.submit(client,start+90000);
	if (r!=JobStatus::Submitted) return r;
	submitted=true;
	times.poll=uint64_t(system_time());
	for (unsigned i=0;i<1000;++i) {
		r=owner.poll(evidence);
		if (r!=JobStatus::Pending && r!=JobStatus::Busy) return r;
		snooze(100);
	}
	// The driver keeps custody of the command. Do not mask an unretired
	// pair as cancelled if the clock stopped advancing.
	return JobStatus::Quarantine;
}
// No exercise lock here. Each provider copies its saved state under its
// own mutex. Never borrow CandidateVendorProfile's sContract after release.
void captureFinal(FinalTrace& t)
{
	auto& x=t.platform;
	auto& v3=x.snapshot;
	n150_platform_report_v4_info* v4=nullptr;
	if (get_module(RENKU_N150_PLATFORM_REPORT_V4,reinterpret_cast<module_info**>(&v4))==B_OK) {
		t.haveV4=v4 && v4->snapshot && v4->snapshot(&x)==B_OK
			&& n150_valid_platform_status_v4(x);
		put_module(RENKU_N150_PLATFORM_REPORT_V4);
	}
	t.haveV3=t.haveV4;
	if (!t.haveV3) {
		n150_platform_report_info* prior=nullptr;
		if (get_module(RENKU_N150_PLATFORM_REPORT_V3,reinterpret_cast<module_info**>(&prior))==B_OK) {
			t.haveV3=prior && prior->snapshot && prior->snapshot(&v3)==B_OK
				&& n150_valid_platform_status_v3(v3);
			put_module(RENKU_N150_PLATFORM_REPORT_V3);
		}
	}
	n150_platform_contract_info* c=nullptr;
	auto& detail=t.scanout;
	if (get_module(RENKU_N150_PLATFORM_CONTRACT,reinterpret_cast<module_info**>(&c))==B_OK) {
		t.haveScanout=c && c->scanoutDetail && c->scanoutDetail(&detail)==B_OK
			&& detail.version==1 && detail.size==sizeof(detail) && !detail.reserved && detail.cause<=6;
		put_module(RENKU_N150_PLATFORM_CONTRACT);
	}
}

status_t traceOps(int32 op,...)
{
	return op==B_MODULE_INIT || op==B_MODULE_UNINIT ? B_OK:B_BAD_VALUE;
}
void emitFinal()
{
	// A zero pending flag is safe even if the exercise was never loaded.
	// Once pending, both objects are immutable in the B_KEEP_LOADED image.
	if (!__atomic_exchange_n(&sPending,0u,__ATOMIC_ACQUIRE)) return;
	const auto& r=sResult;
	const auto& t=sTrace;
	const auto& p=t.prepare;
	const auto& g=p.window;
	dprintf("n150_final outcome=%u startup=%d teardown=%d elapsed_us=%llu submitted=%u "
		"verified=%u copy=%u/%u fill=%u/%u\n",unsigned(r.outcome),int(r.startup),int(r.teardown),
		static_cast<unsigned long long>(r.elapsedUs),unsigned(r.submitted),unsigned(r.verified),
		unsigned(r.copy),unsigned(r.copyResult),unsigned(r.fill),unsigned(r.fillResult));
	dprintf("n150_prepare reason=%s preflight=%s ggtt=%s checked=%u zero=%u occupied=%u "
		"unstable=%u unavailable=%u longest=%u metadata=%u\n",p.reason ? p.reason:"not_run",
		p.preflight,g.name(),unsigned(g.checked),unsigned(g.zero),unsigned(g.occupied),
		unsigned(g.unstable),unsigned(g.unavailable),unsigned(g.longest),unsigned(g.metadata));
	const auto& x=t.platform;
	if (t.haveV3) {
		auto v=x.snapshot.snapshot;
		const bool reported=x.snapshot.cleanupReported!=0;
		const bool joined=n150_merge_candidate_report(v,r,reported);
		dprintf("n150_platform_final first=%s stage=%s native=%d phase=%s dma=%s picture=%u\n",
			n150_failure_name(v.firstFailure),n150_failure_stage_name(v.failureStage),
			int(v.nativeStatus),n150_phase_name(v.v1.phase),n150_dma_transition_name(v.dmaTransition),
			unsigned(v.v1.picture));
		if (reported) dprintf("n150_cleanup_final cleanupReported=1 status=%d\n",int(v.cleanupStatus));
		else dprintf("n150_cleanup_final cleanupReported=0 status=unavailable\n");
		dprintf("n150_execution_final merged=%u gpu=%s verification=%s\n",unsigned(joined),
			joined ? n150_gpu_submission_name(v.gpuSubmission):"unavailable",
			joined ? n150_verification_name(v.verification):"unavailable");
	} else {
		dprintf("n150_platform_final unavailable=1\n");
		dprintf("n150_cleanup_final cleanupReported=unavailable status=unavailable\n");
		dprintf("n150_execution_final merged=0 gpu=unavailable verification=unavailable\n");
	}
	if (t.haveV4)
		dprintf("n150_cache_final v4=1 valid_flags=%08x reason=%s stage=%s\n",unsigned(x.cache.validFlags),
			cachePolicyReasonName(x.cache.reason),cachePolicyStageName(x.cache.stage));
	else dprintf("n150_cache_final v4=unavailable\n");
	if (t.haveScanout) dprintf("n150_scanout_final cause=%u\n",unsigned(t.scanout.cause));
	else dprintf("n150_scanout_final cause=unavailable\n");
	const auto& m=t.times;
	dprintf("n150_timing start_us=%llu prepare_us=%llu submit_us=%llu poll_us=%llu "
		"return_us=%llu budget_us=90000\n",static_cast<unsigned long long>(m.start),
		static_cast<unsigned long long>(m.prepare),static_cast<unsigned long long>(m.submit),
		static_cast<unsigned long long>(m.poll),static_cast<unsigned long long>(m.returned));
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
	result.version=RENKU_N150_BOOT_RESULT_VERSION;
	result.size=sizeof(result);
	PrepareDiagnostic prepare{};
	bool blocked=false,retained=false;
	result.copy=result.fill=uint32_t(JobStatus::Blocked);
	result.copyResult=result.fillResult=uint32_t(Result::BadInput);
	const uint64_t started=sTrace.times.start=uint64_t(system_time());
	CandidateBootProfile profile{};
	result.startup=get_module(RENKU_N150_BOOT_PROFILE,reinterpret_cast<module_info**>(&sProvider));
	if (result.startup==B_OK) result.startup=sProvider->qualified(profile);
	blocked=result.startup!=B_OK;
	if (result.startup!=B_OK) {
		// Provider-specific first cause, when present, remains immutable.
		latchCandidateFailure(N150_FAIL_STAGE_ACQUIRE_PROFILE,
			N150_FAIL_HANDOFF_INCOMPLETE,result.startup);
		retained=platformCleanupFailed();
	}
	if (result.startup==B_OK) {
		sOwner=new(std::nothrow) CandidateEngineOwner(profile.vtd,profile.power,profile.hardware,
			profile.context,profile.authority,profile.translated);
		if (!sOwner) {
			result.startup=B_NO_MEMORY;
			latchCandidateFailure(N150_FAIL_STAGE_ACQUIRE_PROFILE,
				N150_FAIL_PROFILE_INCOMPLETE,B_NO_MEMORY);
		} else {
			result.startup=sOwner->start(profile.registers,profile.allowed,profile.wake);
		}
		blocked=result.startup==B_NOT_ALLOWED || result.startup==B_NOT_SUPPORTED
			|| result.startup==B_BAD_DATA;
		if (result.startup!=B_OK) {
			// Catch owner-level refusals that occur before NativeCopySession
			// can invoke its own first-failure callback. An earlier, more
			// precise provider/session cause remains immutable.
			latchCandidateFailure(N150_FAIL_STAGE_ACQUIRE_PROFILE,
				result.startup==B_NOT_ALLOWED ? N150_FAIL_ROUTE_LEASE_LOST
					: N150_FAIL_PROFILE_MISMATCH,result.startup);
			retained=platformCleanupFailed();
		}
	}
	if (result.startup==B_OK) {
		Check evidence{Result::BadInput,0,0};
		bool submitted=false;
		sOwner->traceBoot();
		const auto pair=verifyPair(*sOwner,1,{false,0x71a4d639,true,true},evidence,submitted,sTrace.times);
		sTrace.times.returned=uint64_t(system_time());
		prepare=sOwner->diagnostic();
		if (!prepare.reason) {
			prepare.reason=pair==JobStatus::PublicationUncertain ? "publication_uncertain"
				: pair==JobStatus::Cancelled ? "submit_cancelled"
				: pair==JobStatus::Busy ? "busy"
				: submitted ? "ready":"unclassified";
		}
		blocked=pair==JobStatus::Blocked;
		retained=pair==JobStatus::Quarantine || pair==JobStatus::PublicationUncertain;
		if (submitted) result.submitted=N150_EXEC_BOTH;
		if (pair==JobStatus::PublicationUncertain) {
			latchCandidateFailure(N150_FAIL_STAGE_DMA_TRANSITION,
				N150_FAIL_GPU_SUBMISSION_UNCERTAIN,B_BUSY);
		} else if (pair==JobStatus::Quarantine && submitted) {
			latchCandidateFailure(N150_FAIL_STAGE_DMA_TRANSITION,
				N150_FAIL_GPU_RETIREMENT_UNCERTAIN,B_BUSY);
		} else if (pair==JobStatus::Quarantine) {
			latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,
				N150_FAIL_CLEANUP_FAILED,B_BUSY);
		} else if (pair==JobStatus::Mismatch) {
			latchCandidateFailure(N150_FAIL_STAGE_GPU_VERIFICATION,
				N150_FAIL_GPU_DATA_MISMATCH,B_BAD_DATA);
		} else if (pair==JobStatus::Blocked || pair==JobStatus::StageFailed) {
			// A typed native/prepare failure was already latched before unwind.
			// Never infer a cache refusal from the shared job status.
			latchCandidateFailure(pair==JobStatus::Blocked ? N150_FAIL_STAGE_ACQUIRE_PROFILE
				: N150_FAIL_STAGE_DMA_TRANSITION,pair==JobStatus::Blocked
				? N150_FAIL_PROFILE_MISMATCH:N150_FAIL_REGISTER_TRANSITION_REFUSED,B_NOT_ALLOWED);
		} else if (pair==JobStatus::CleanupPending) {
			latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,
				N150_FAIL_CLEANUP_FAILED,B_BUSY);
		} else if (pair==JobStatus::Cancelled) {
			latchCandidateFailure(N150_FAIL_STAGE_DMA_TRANSITION,
				N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
		} else if (pair==JobStatus::Busy || pair==JobStatus::Exhausted) {
			latchCandidateFailure(N150_FAIL_STAGE_ACQUIRE_LEASE,
				N150_FAIL_LEASE_BUSY,B_BUSY);
		}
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
	if (sOwner) {
		const status_t localClose=sOwner->close();
		result.teardown=n150_candidate_close_status(localClose,retained,B_BUSY);
		retained=result.teardown!=B_OK;
	} else {
		result.teardown=retained ? B_BUSY : B_OK;
	}
	if (n150_candidate_release_handles(result.teardown)) {
		delete sOwner; sOwner=nullptr;
		if (sProvider) {
			const auto put=put_module(RENKU_N150_BOOT_PROFILE);
			if (put==B_OK) sProvider=nullptr;
			else {
				retained=true;
				result.teardown=B_BUSY;
				latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_PLATFORM_RELEASE_FAILED,put);
			}
		}
	}
	// A quarantined module stays resident even after the display closes.
	const uint64_t stopped=uint64_t(system_time());
	result.elapsedUs=stopped>=started ? stopped-started : 0;
	result.outcome=n150_finish_outcome(result,blocked,retained);
	// Both jobs may have retired before an emergency or the last panel
	// comparison. Only the complete release proof can certify both bits.
	if (result.outcome==N150_HARDWARE_PASSED) {
		n150_platform_contract_info* c=nullptr;
		n150_platform_status_v2 proof{};
		bool clean=false;
		if (get_module(RENKU_N150_PLATFORM_CONTRACT,reinterpret_cast<module_info**>(&c))==B_OK) {
			clean=c && c->diagnosticsV2 && c->diagnosticsV2(&proof)==B_OK
				&& n150_candidate_clean_return(proof);
			const auto put=put_module(RENKU_N150_PLATFORM_CONTRACT);
			if (put!=B_OK) {
				sPutLost=true;
				result.outcome=N150_QUARANTINED;
				result.teardown=B_BUSY;
				latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_PLATFORM_RELEASE_FAILED,put);
			}
		}
		if (!clean && !sPutLost) {
			result.outcome=N150_FAILED;
			result.verified=0; // no end-to-end pass when the panel changed
			latchCandidateFailure(N150_FAIL_STAGE_DMA_RESTORE,
				N150_FAIL_SCANOUT_REVALIDATION,B_BAD_DATA);
		}
	}
	// Only the winning launch writes this storage, before publishing
	// the terminal ledger. Never keep an owner or a provider pointer.
	sTrace.prepare=prepare;
	captureFinal(sTrace);
	mutex_lock(&sLock);
	sResult=result;
	mutex_unlock(&sLock);
	__atomic_store_n(&sPending,1u,__ATOMIC_RELEASE);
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
	if (sOwner || sProvider || sPutLost) return B_BUSY;
	mutex_destroy(&sLock);
	return B_OK;
}
}
n150_candidate_boot_exercise gN150BootExercise={{RENKU_N150_BOOT_EXERCISE,B_KEEP_LOADED,exerciseOps},
	launch,report};
n150_candidate_boot_trace gN150BootTrace={{RENKU_N150_BOOT_TRACE,0,traceOps},emitFinal};
