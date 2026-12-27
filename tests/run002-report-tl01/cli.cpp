// SPDX-License-Identifier: MIT
// Link the unmodified CLI main. The fixtures are synthetic V1..V4 wire data.
// No devices are opened. The native flow suite also uses the same mutations
// after the real report driver's control() has produced its response.
#include "mutations.h"
#include "CopyCheck.h"
#include "FirstFailure.h"
#include <cassert>
#include <cerrno>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>

using namespace n150_copy;
static_assert(uint32_t(Result::WrongDestination)==6 && uint32_t(Result::BadInput)==1);
namespace {
n150_candidate_result r{};
n150_platform_status_v4 x{};
auto& d=x.cache;
auto& v=x.snapshot.snapshot;
const char* scenario;
bool is(const char* name) { return !strcmp(scenario,name); }

// Keep the first cause in the same production latch used by the provider.
// The PCI, cache and exercise payloads here are fixed test inputs.
void firstFailure(uint32_t stage,uint32_t code,int32_t status)
{
	v.firstFailure=v.failureStage=0;
	v.nativeStatus=0;
	assert(n150_latch_first_failure(v,stage,code,status));
}
void retained()
{
	r.outcome=N150_QUARANTINED;
	r.teardown=v.cleanupStatus=-1;
	assert(!n150_latch_first_failure(v,N150_FAIL_STAGE_CLEANUP,N150_FAIL_CLEANUP_FAILED,-1));
}
void pendingPublication()
{
	// Two outcomes of one dispatch. CPU data is untouched if retirement
	// was not proved, even if a device might already have copied one half.
	const bool uncertain=!strncmp(scenario,"post_uncertain",14);
	const bool revoked=is("post_uncertain_lost") || is("post_published_lost");
	v.v1.picture=1; v.v1.phase=N150_ACTIVE; v.v1.restored=0;
	v.dmaTransition=N150_DMA_QUARANTINED;
	const uint32_t cause=uncertain ? N150_FAIL_GPU_SUBMISSION_UNCERTAIN
		: N150_FAIL_GPU_RETIREMENT_UNCERTAIN;
	if (revoked) {
		firstFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ROUTE_LEASE_LOST,-6);
		assert(!n150_latch_first_failure(v,N150_FAIL_STAGE_DMA_TRANSITION,cause,-1));
	} else firstFailure(N150_FAIL_STAGE_DMA_TRANSITION,cause,-1);
	retained();
	r.submitted=uncertain ? 0 : N150_EXEC_BOTH;
	r.copy=r.fill=uncertain ? N150_EXEC_JOB_PUBLICATION_UNCERTAIN : N150_EXEC_JOB_QUARANTINE;
	r.copyResult=r.fillResult=uint32_t(Result::BadInput);
	// The still-live owner has not reached NativeCachePolicy::close().
	d.validFlags&=~(CACHE_VALID_CLEANUP_ATTEMPTED|CACHE_VALID_CLEANUP_COMPLETE);
	d.cleanupStatus=CACHE_POLICY_STATUS_UNSET;
	if (is("post_uncertain_mixed")) r.fill=N150_EXEC_JOB_QUARANTINE;
	if (is("post_uncertain_mask")) r.submitted=N150_EXEC_BOTH;
	if (is("post_uncertain_data")) r.copyResult=uint32_t(Result::Passed);
	if (is("post_uncertain_stage")) v.failureStage=N150_FAIL_STAGE_ACQUIRE_PROFILE;
	if (is("post_uncertain_other")) v.firstFailure=N150_FAIL_PROFILE_INCOMPLETE;
	if (is("post_published_blocked")) r.copy=r.fill=1;
	if (is("post_published_half")) r.submitted=N150_EXEC_FILL;
	if (is("post_published_restored")) v.dmaTransition=N150_DMA_RESTORED;
}
void fixture()
{
	// Wire shape of the pre-submit BootRefuse case (mock B_NOT_ALLOWED=-6).
	r.version=2; r.size=sizeof(r); r.startup=-6; r.elapsedUs=12;
	r.outcome=N150_BLOCKED; r.copy=r.fill=1;
	r.copyResult=r.fillResult=uint32_t(Result::BadInput);
	x.version=4; x.size=sizeof(x);
	x.snapshot.version=3; x.snapshot.size=sizeof(x.snapshot); x.snapshot.cleanupReported=1;
	v.version=2; v.size=sizeof(v); v.v1.version=1; v.v1.modules=0x7f; v.v1.liveBoot=1;
	v.v1.picture=2; v.v1.phase=N150_PICTURE; v.v1.formatKnown=1; v.v1.selectedAw=2;
	v.firstFailure=N150_FAIL_SCANOUT_REVALIDATION;
	v.failureStage=N150_FAIL_STAGE_DMA_TRANSITION; v.nativeStatus=r.startup;
	v.dmaTransition=N150_DMA_NOT_STARTED;
	d.reason=CACHE_POLICY_QUIESCE_FAILED; d.nativeStatus=r.startup;
	d.item=CACHE_ITEM_OWNER; d.stage=CACHE_STAGE_POLICY; d.ownerState=CACHE_OWNER_HELD;
	d.validFlags=0x61ff; d.cleanupStatus=0; d.mapMocsPatStatus=d.mapL3ccStatus=0;
	if (is("stop_lost")) {
		firstFailure(N150_FAIL_STAGE_DMA_TRANSITION,N150_FAIL_ROUTE_LEASE_LOST,-6);
		v.v1.picture=1; v.v1.phase=N150_UNPARK;
	}
	if (!strncmp(scenario,"prior_",6) || !strncmp(scenario,"resume_",7)) {
		// During cache-policy quiesce the DMA owner rechecks its immutable
		// predecessor and resumes engines before open() can report success.
		const bool prior=!strncmp(scenario,"prior_",6);
		v.v1.picture=0; v.v1.parked=1;
		v.v1.phase=prior ? N150_PARKED : N150_UNPARK;
		r.startup=-1;
		d.validFlags=0x1ff; d.cleanupStatus=CACHE_POLICY_STATUS_UNSET;
		if (prior) {
			d.validFlags|=CACHE_VALID_CLEANUP_ATTEMPTED;
			d.cleanupFirstError=d.cleanupStatus=-1;
			const uint32_t reason=is("prior_map") ? N150_FAIL_TABLE_MAP_FAILED
				: is("prior_unmap") ? N150_FAIL_TABLE_UNMAP_FAILED
				: is("prior_null") ? N150_FAIL_TABLE_MAP_NULL
				: is("prior_efi") ? N150_FAIL_EFI_INVALID
				: is("prior_wrong") ? N150_FAIL_PROFILE_INCOMPLETE : N150_FAIL_TREE_CHANGED;
			d.nativeStatus=is("prior_map") || is("prior_unmap") ? -1 : -4;
			firstFailure(N150_FAIL_STAGE_PRIOR_TREE_RECHECK,reason,d.nativeStatus);
		} else {
			d.nativeStatus=-1;
			firstFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_CLEANUP_FAILED,d.nativeStatus);
		}
		retained();
		if (is("resume_status")) d.nativeStatus=-6;
		if (is("resume_stage")) v.failureStage=N150_FAIL_STAGE_PRIOR_TREE_RECHECK;
		if (is("resume_clean") || is("prior_clean")) {
			r.startup=v.nativeStatus; r.outcome=N150_BLOCKED;
			r.teardown=v.cleanupStatus=d.cleanupStatus=0;
			d.validFlags|=CACHE_VALID_CLEANUP_ATTEMPTED|CACHE_VALID_CLEANUP_COMPLETE;
			d.cleanupFirstError=CACHE_POLICY_STATUS_UNSET;
		}
	}
	if (is("legacy")) d={}; // No policy progress was recorded.
	if (is("cleanup") || is("lost_first_error")) {
		r.startup=r.teardown=v.cleanupStatus=-1; r.outcome=N150_QUARANTINED;
		d.validFlags&=~CACHE_VALID_CLEANUP_COMPLETE; d.cleanupStatus=-1;
		if (is("cleanup")) d.cleanupFirstError=-1;
	}
	if (is("no_bar")) d.validFlags&=~CACHE_VALID_BAR;
	if (is("no_vm0")) d.validFlags&=~CACHE_VALID_VM_MOCS_PAT;
	if (is("no_vm1")) d.validFlags&=~CACHE_VALID_VM_L3CC;
	if (is("no_map0")) { d.validFlags&=~CACHE_VALID_MAP_MOCS_PAT; d.mapMocsPatStatus=CACHE_POLICY_STATUS_UNSET; }
	if (is("no_map1")) { d.validFlags&=~CACHE_VALID_MAP_L3CC; d.mapL3ccStatus=CACHE_POLICY_STATUS_UNSET; }
	if (is("no_view0")) d.validFlags&=~CACHE_VALID_VIEW_MOCS_PAT;
	if (is("no_view1")) d.validFlags&=~CACHE_VALID_VIEW_L3CC;
	if (is("sample0")) { d.validFlags|=CACHE_VALID_SAMPLE0|CACHE_VALID_SAMPLE_STABILITY; d.sampleStability=CACHE_SAMPLE_STABLE; }
	if (is("wrong_phase")) v.v1.phase=N150_COMPLETE;
	if (is("wrong_picture")) v.v1.picture=1;
	if (is("wrong_stage")) v.failureStage=N150_FAIL_STAGE_PRIOR_ALLOCATION;
	if (is("wrong_startup")) r.startup=-77;
	if (is("copy_passed")) { r.copy=N150_EXEC_JOB_VERIFIED; r.copyResult=0; }
	if (is("fill_passed")) { r.fill=N150_EXEC_JOB_VERIFIED; r.fillResult=0; }
	if (is("bad_data")) r.fillResult=UINT32_MAX;
	if (is("bad_copy_result")) r.copyResult=0;
	if (is("bad_fill_result")) r.fillResult=0;
	if (is("writer") || is("alias") || is("absent") || is("early_changed")) {
		d={}; v.v1.phase=N150_PANEL; v.v1.picture=0; v.failureStage=N150_FAIL_STAGE_ACQUIRE_PROFILE;
	}
	if (!strncmp(scenario,"post_",5)) {
		v.v1.phase=N150_UNPARK; v.v1.parked=v.v1.restored=1;
		v.dmaTransition=N150_DMA_RESTORED; v.failureStage=N150_FAIL_STAGE_DMA_RESTORE;
		r.startup=0; r.outcome=N150_FAILED; r.submitted=N150_EXEC_BOTH;
		r.copy=r.fill=N150_EXEC_JOB_VERIFIED; r.copyResult=r.fillResult=0;
		d={}; d.validFlags=CACHE_VALID_FLAGS_MASK; d.ownerState=CACHE_OWNER_HELD;
		d.mapMocsPatStatus=d.mapL3ccStatus=d.cleanupStatus=0;
		d.sampleStability=CACHE_SAMPLE_STABLE; d.selectedPat=3;
		d.samples[0]=d.samples[1]={5,{3,1,2,0},0x00100030};
		if (!strncmp(scenario,"post_uncertain",14) || !strncmp(scenario,"post_published",14))
			pendingPublication();
		if (is("post_retired_cleanup")) {
			v.v1.picture=1; v.v1.restored=0; v.dmaTransition=N150_DMA_QUARANTINED;
			firstFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_CLEANUP_FAILED,-1);
			retained();
			r.copy=r.fill=N150_EXEC_JOB_CLEANUP_PENDING;
			r.fillResult=uint32_t(Result::WrongDestination);
			d.validFlags&=~(CACHE_VALID_CLEANUP_ATTEMPTED|CACHE_VALID_CLEANUP_COMPLETE);
			d.cleanupStatus=CACHE_POLICY_STATUS_UNSET;
		}
		if (is("post_copy") || is("post_fill") || is("post_mismatch_passed")
			|| is("post_copy_cleanup") || is("post_fill_cleanup")
			|| is("post_mismatch_stage") || is("post_missing_bit")) {
			firstFailure(N150_FAIL_STAGE_GPU_VERIFICATION,N150_FAIL_GPU_DATA_MISMATCH,-4);
			v.v1.picture=1;
			const bool copy=is("post_copy") || is("post_copy_cleanup");
			if (is("post_copy_cleanup") || is("post_fill_cleanup") || is("post_mismatch_stage"))
				retained();
			if (is("post_mismatch_stage")) v.failureStage=N150_FAIL_STAGE_ACQUIRE_POLICY;
			(copy ? r.copy:r.fill)=N150_EXEC_JOB_MISMATCH;
			(copy ? r.copyResult:r.fillResult)=uint32_t(Result::WrongDestination);
			r.verified=copy ? N150_EXEC_FILL:N150_EXEC_COPY;
			if (is("post_mismatch_passed")) r.fillResult=0;
			if (is("post_missing_bit")) r.verified=0;
		}
		if (is("post_drift") || is("post_fake_drift")) {
			// A later live() sample can invalidate PAT3 after open(). The
			// historical selection remains known despite a failed resample.
			r.outcome=N150_QUARANTINED; r.teardown=v.cleanupStatus=-1;
			r.submitted=0; r.copy=r.fill=1; r.copyResult=r.fillResult=uint32_t(Result::BadInput);
			v.v1.picture=1; v.v1.restored=0; v.dmaTransition=N150_DMA_NOT_STARTED;
			v.firstFailure=N150_FAIL_MEMORY_POLICY_REJECTED;
			v.failureStage=N150_FAIL_STAGE_ACQUIRE_POLICY;
			d.reason=CACHE_POLICY_SAMPLE_UNSTABLE_PAT_INDEX;
			d.stage=CACHE_STAGE_SAMPLE; d.item=CACHE_ITEM_PAT3; d.nativeStatus=-6;
			d.sampleStability=CACHE_SAMPLE_UNSTABLE;
			d.validFlags&=~CACHE_VALID_CLEANUP_COMPLETE;
			d.cleanupStatus=d.cleanupFirstError=-1;
			if (is("post_drift")) d.samples[1].pat[3]=3;
		}
		if (is("post_ok") || is("post_wrong_phase") || is("post_pass_lost")) {
			r.outcome=N150_HARDWARE_PASSED; r.verified=N150_EXEC_BOTH;
			v.v1.picture=1; v.firstFailure=N150_FAIL_NONE; v.failureStage=N150_FAIL_STAGE_NONE;
			v.nativeStatus=0;
			if (!is("post_wrong_phase")) v.v1.phase=N150_COMPLETE;
		}
		if (is("post_no_dma")) v.dmaTransition=N150_DMA_NOT_STARTED;
		if (is("post_no_submit")) r.submitted=N150_EXEC_COPY;
		if (is("post_bad_data")) r.copyResult=uint32_t(Result::BadInput);
		if (is("post_one_bit")) r.verified=N150_EXEC_COPY;
		if (is("post_stale_pat")) d.selectedPat=0;
		if (is("post_bad_pat")) d.samples[0].pat[3]=3;
		if (is("post_bad_mocs")) d.samples[0].mocs3=d.samples[1].mocs3=0x31;
		if (is("post_bad_l3")) d.samples[1].l3Pair^=1;
		if (is("post_bad_owner")) d.ownerState=CACHE_OWNER_UNKNOWN;
		if (is("post_no_sample1")) { d.samples[1]={}; d.validFlags&=~CACHE_VALID_SAMPLE1; }
	}
	v.outcome=n150_candidate_platform_outcome(r.outcome);
	v.verification=n150_candidate_verification(r);
	v.gpuSubmission=n150_candidate_gpu_submission(r);
}
}
extern "C" int __wrap_open(const char* path,int flags,...)
{
	assert(!strcmp(path,"/dev/misc/n150_run002") && flags==O_RDONLY);
	scenario=getenv("N150_REPORT_CASE"); assert(scenario); fixture();
	return 87;
}
extern "C" int __wrap_close(int fd) { assert(fd==87); return 0; }
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd==87);
	va_list a; va_start(a,op);
	auto* p=va_arg(a,void*); const auto n=va_arg(a,size_t); va_end(a);
	auto send=[&](const auto& data) {
		assert(n==sizeof(data)); memcpy(p,&data,n); mutateReport(atoi(scenario),op,p); return 0;
	};
	switch (op) {
		case RENKU_N150_READ_BOOT_RESULT: return send(r);
		// These are the historical V1..V4 fixtures.
		case RENKU_N150_READ_SUBMISSION: errno=ENOTTY; return -1;
		case RENKU_N150_READ_PLATFORM: return send(v.v1);
		case RENKU_N150_READ_PLATFORM_V2: return send(v);
		case RENKU_N150_READ_PLATFORM_V3: return send(x.snapshot);
		case RENKU_N150_READ_PLATFORM_V4: return send(x);
#ifdef RENKU_N150_READ_SCANOUT
		case RENKU_N150_READ_SCANOUT: {
			if (is("legacy")) { errno=ENOTTY; return -1; }
			n150_scanout_detail detail{1,sizeof(detail),4,0};
			if (is("writer")) detail.cause=1;
			if (is("alias")) detail.cause=2;
			if (is("lost")) detail.cause=3;
			if (is("absent")) detail.cause=6;
			if (is("early_changed") || is("post_panel")) detail.cause=5;
			if (v.v1.picture==1 || v.failureStage==N150_FAIL_STAGE_PRIOR_TREE_RECHECK
				|| v.failureStage==N150_FAIL_STAGE_CLEANUP) detail.cause=0;
			if (is("post_pass_lost") || v.firstFailure==N150_FAIL_ROUTE_LEASE_LOST)
				detail.cause=3;
			if (is("bad_detail")) detail.reserved=1;
			if (is("bad_cause")) detail.cause=7;
			if (is("bad_writer")) detail.cause=1;
			return send(detail);
		}
#endif
		default: assert(false); return -1;
	}
}
