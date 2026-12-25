// SPDX-License-Identifier: MIT
#ifndef N150_PLATFORM_EVIDENCE_H
#define N150_PLATFORM_EVIDENCE_H
#include <stddef.h>
#include <stdint.h>
#include "CachePolicyEvidence.h"
#define RENKU_N150_READ_PLATFORM UINT32_C(0x4e313503)
#define RENKU_N150_READ_PLATFORM_V2 UINT32_C(0x4e313504)
// Independent, optional detail. Never reinterpret the frozen V1--V4 wires.
// 0 none, 1 writer, 2 alias, 3 revoked, 4 capture, 5 mismatch, 6 no service.
#define RENKU_N150_READ_SCANOUT UINT32_C(0x4e313507)
struct n150_scanout_detail { uint32_t version,size,cause,reserved; };
static_assert(sizeof(n150_scanout_detail)==16);
#define N150_CANDIDATE_BOOT_ITEM "renku/n150/live-boot/v1"
// This sentinel applies only to unreported cleanup on the legacy v2 wire.
// A typed first failure can carry any nonzero native code, including INT32_MIN.
#define N150_NATIVE_STATUS_UNSET INT32_MIN
#define RENKU_N150_READ_PLATFORM_V3 UINT32_C(0x4e313505)
#define RENKU_N150_READ_PLATFORM_V4 UINT32_C(0x4e313506)

enum n150_phase : uint32_t {
	N150_NO_OWNER, N150_LIVE, N150_DMAR, N150_PANEL, N150_PROFILE,
	N150_RETAIN, N150_DOMAIN, N150_EFI, N150_DRHD, N150_PRIOR,
	N150_ARMED, N150_TABLES, N150_PICTURE, N150_GT, N150_GUC,
	N150_MEDIA_WAKE, N150_PARK, N150_PARKED, N150_TRANSLATE, N150_ACTIVE,
	N150_RETURN, N150_RESTORED, N150_UNPARK, N150_COMPLETE
};
inline const char* n150_phase_name(uint32_t n)
{
	static const char* const names[]={"none","live_boot","DMAR","display_lease",
		"profile","retain","domain","EFI_VM","DRHD","prior_tree","armed",
		"tables","scanout_copy","GT","GuC","media_wake","engine_stop",
		"parked","translation","active","rollback","restored","engine_restore","complete"};
	return n<sizeof(names)/sizeof(*names) ? names[n] : "invalid";
}

// ABI v1: frozen at 64 bytes. Existing v1 clients continue to use this
// layout and ioctl unchanged; do not append fields here.
struct n150_platform_status {
	uint64_t cap,ecap;
	uint32_t version,modules,phase,engines;
	uint32_t priorAw,selectedAw,formatKnown,picture;
	uint32_t parked,restored,liveBoot,failedEngine;
};
static_assert(sizeof(n150_platform_status)==64, "platform v1 ABI");
static_assert(offsetof(n150_platform_status,phase)==24, "platform v1 phase offset");
static_assert(offsetof(n150_platform_status,liveBoot)==56, "platform v1 liveBoot offset");

inline bool n150_valid_platform_status_v1(const n150_platform_status& s)
{
	return s.version==1 && !(s.modules&~UINT32_C(0x7f))
		&& s.phase<=N150_COMPLETE && !(s.engines&~UINT32_C(0x1f))
		&& s.priorAw<=2 && s.selectedAw<=2 && s.formatKnown<=1
		&& s.picture<=2 && s.parked<=1 && s.restored<=1
		&& s.liveBoot<=1 && s.failedEngine<=5;
}

inline bool n150_same_platform_status_v1(const n150_platform_status& a,
	const n150_platform_status& b)
{
	return a.cap==b.cap && a.ecap==b.ecap && a.version==b.version
		&& a.modules==b.modules && a.phase==b.phase && a.engines==b.engines
		&& a.priorAw==b.priorAw && a.selectedAw==b.selectedAw
		&& a.formatKnown==b.formatKnown && a.picture==b.picture
		&& a.parked==b.parked && a.restored==b.restored
		&& a.liveBoot==b.liveBoot && a.failedEngine==b.failedEngine;
}
enum n150_failure_stage : uint32_t {
	N150_FAIL_STAGE_NONE,
	N150_FAIL_STAGE_ACQUIRE_LEASE,
	N150_FAIL_STAGE_ACQUIRE_PROFILE,
	N150_FAIL_STAGE_ACQUIRE_GRANT,
	N150_FAIL_STAGE_ACQUIRE_POLICY,
	N150_FAIL_STAGE_DRHD_WINDOW,
	N150_FAIL_STAGE_DRHD_MAPPING,
	N150_FAIL_STAGE_DRHD_ARM,
	N150_FAIL_STAGE_PRIOR_COVERAGE,
	N150_FAIL_STAGE_PRIOR_RESERVATION,
	N150_FAIL_STAGE_PRIOR_EXCLUSION,
	N150_FAIL_STAGE_PRIOR_PRESERVED,
	N150_FAIL_STAGE_PRIOR_ALLOCATION,
	N150_FAIL_STAGE_PRIOR_TABLE_READ,
	N150_FAIL_STAGE_PRIOR_TREE_DECODE,
	N150_FAIL_STAGE_PRIOR_TREE_RECHECK,
	N150_FAIL_STAGE_DMA_TRANSITION,
	N150_FAIL_STAGE_DMA_RESTORE,
	N150_FAIL_STAGE_CLEANUP,
	N150_FAIL_STAGE_GPU_VERIFICATION
};
inline const char* n150_failure_stage_name(uint32_t n)
{
	static const char* const names[]={"none","acquire_lease","acquire_profile","acquire_grant","acquire_policy","drhd_window","drhd_mapping","drhd_arm","prior_efi_inventory","prior_reservation","prior_host_exclusion","prior_preserved_table","prior_allocation","prior_table_read","prior_tree_decode","prior_tree_recheck","dma_transition","dma_restore","cleanup","gpu_verification"};
	return n<sizeof(names)/sizeof(*names) ? names[n] : "invalid";
}
enum n150_failure_code : uint32_t {
	N150_FAIL_NONE,
	N150_FAIL_LEASE_BUSY,
	N150_FAIL_HANDOFF_INCOMPLETE,
	N150_FAIL_IDENTITY_LEASE_REJECTED,
	N150_FAIL_PROFILE_INCOMPLETE,
	N150_FAIL_GRANT_REJECTED,
	N150_FAIL_INVALID_HOST_WINDOW,
	N150_FAIL_INVALID_DOMAIN,
	N150_FAIL_INVALID_APERTURE,
	N150_FAIL_MEMORY_POLICY_REJECTED,
	N150_FAIL_DRHD_WINDOW_INVALID,
	N150_FAIL_ROUTE_LEASE_LOST,
	N150_FAIL_DRHD_VM_OWNED,
	N150_FAIL_DRHD_MAP_FAILED,
	N150_FAIL_DRHD_MAP_NULL,
	N150_FAIL_REGISTER_ARM_REJECTED,
	N150_FAIL_EFI_MISSING,
	N150_FAIL_EFI_INVALID,
	N150_FAIL_WRONG_SCOPE,
	N150_FAIL_DEVICE_OVERLAP,
	N150_FAIL_RMRR_MISSING,
	N150_FAIL_SCANOUT_MISSING,
	N150_FAIL_BAD_SCANOUT,
	N150_FAIL_PRIOR_ROOT_NOT_IN_EFI,
	N150_FAIL_PRIOR_ROOT_OVERLAP,
	N150_FAIL_PRIOR_ROOT_IN_APERTURE,
	N150_FAIL_PRIOR_ROOT_NOT_RESERVED,
	N150_FAIL_PRIOR_ROOT_INVALID_RANGE,
	N150_FAIL_PRIOR_ROOT_EXCLUSION_CAPACITY,
	N150_FAIL_PRIOR_ROOT_ALREADY_PRESERVED,
	N150_FAIL_PREDECESSOR_ALLOCATION,
	N150_FAIL_TABLE_ADDRESS_INVALID,
	N150_FAIL_TABLE_NOT_IN_INVENTORY,
	N150_FAIL_TABLE_NOT_RESERVED,
	N150_FAIL_TABLE_VM_OWNED,
	N150_FAIL_TABLE_MAP_FAILED,
	N150_FAIL_TABLE_MAP_NULL,
	N150_FAIL_TABLE_ROUTE_LOST,
	N150_FAIL_TABLE_UNMAP_FAILED,
	N150_FAIL_PREDECESSOR_READ_FAILED,
	N150_FAIL_ROOT_FOREIGN_ENTRY,
	N150_FAIL_ROOT_POINTER_INVALID,
	N150_FAIL_CONTEXT_FOREIGN_ENTRY,
	N150_FAIL_CONTEXT_POINTER_INVALID,
	N150_FAIL_OLD_AW_UNSUPPORTED,
	N150_FAIL_CONTEXT_RESERVED_BITS,
	N150_FAIL_LARGE_PAGE_UNSUPPORTED,
	N150_FAIL_WALK_ENTRY_INVALID,
	N150_FAIL_TREE_CYCLE_OR_ALIAS,
	N150_FAIL_TOO_MANY_TABLES,
	N150_FAIL_TREE_DEPTH_INVALID,
	N150_FAIL_TREE_CHANGED,
	N150_FAIL_PREDECESSOR_INVALID,
	N150_FAIL_TABLE_IMAGE_PREPARE,
	N150_FAIL_TABLE_SYNC_FAILED,
	N150_FAIL_ENGINE_PARK_REJECTED,
	N150_FAIL_SCANOUT_REVALIDATION,
	N150_FAIL_REGISTER_TRANSITION_REFUSED,
	N150_FAIL_REGISTER_TRANSITION_UNCERTAIN,
	N150_FAIL_REGISTER_RESTORE_FAILED,
	N150_FAIL_CLEANUP_FAILED,
	N150_FAIL_PLATFORM_RELEASE_FAILED,
	N150_FAIL_DMAR_SNAPSHOT_FAILED,
	N150_FAIL_PROFILE_MISMATCH,
	N150_FAIL_SCANOUT_MISMATCH,
	N150_FAIL_SCOPE_MISMATCH,
	N150_FAIL_RMRR_MISMATCH,
	N150_FAIL_APERTURE_UNAVAILABLE,
	N150_FAIL_GPU_SUBMISSION_UNCERTAIN,
	N150_FAIL_GPU_RETIREMENT_UNCERTAIN,
	N150_FAIL_GPU_DATA_MISMATCH
};
inline const char* n150_failure_name(uint32_t n)
{
	static const char* const names[]={"NONE","LEASE_BUSY","HANDOFF_INCOMPLETE","IDENTITY_LEASE_REJECTED","PROFILE_INCOMPLETE","GRANT_REJECTED","INVALID_HOST_WINDOW","INVALID_DOMAIN","INVALID_APERTURE","MEMORY_POLICY_REJECTED","DRHD_WINDOW_INVALID","ROUTE_LEASE_LOST","DRHD_VM_OWNED","DRHD_MAP_FAILED","DRHD_MAP_NULL","REGISTER_ARM_REJECTED","EFI_MISSING","EFI_INVALID","WRONG_SCOPE","DEVICE_OVERLAP","RMRR_MISSING","SCANOUT_MISSING","BAD_SCANOUT","PRIOR_ROOT_NOT_IN_RESERVED_INVENTORY","PRIOR_ROOT_OVERLAP","PRIOR_ROOT_IN_APERTURE","PRIOR_ROOT_NOT_RESERVED","PRIOR_ROOT_INVALID_RANGE","PRIOR_ROOT_EXCLUSION_CAPACITY","PRIOR_ROOT_ALREADY_PRESERVED","PREDECESSOR_ALLOCATION","TABLE_ADDRESS_INVALID","TABLE_NOT_IN_INVENTORY","TABLE_NOT_RESERVED","TABLE_VM_OWNED","TABLE_MAP_FAILED","TABLE_MAP_NULL","TABLE_ROUTE_LOST","TABLE_UNMAP_FAILED","PREDECESSOR_READ_FAILED","ROOT_FOREIGN_ENTRY","ROOT_POINTER_INVALID","CONTEXT_FOREIGN_ENTRY","CONTEXT_POINTER_INVALID","OLD_AW_UNSUPPORTED","CONTEXT_RESERVED_BITS","LARGE_PAGE_UNSUPPORTED","WALK_ENTRY_INVALID","TREE_CYCLE_OR_ALIAS","TOO_MANY_TABLES","TREE_DEPTH_INVALID","TREE_CHANGED","PREDECESSOR_INVALID","TABLE_IMAGE_PREPARE_FAILED","TABLE_SYNC_FAILED","ENGINE_PARK_REJECTED",
		"SCANOUT_REVALIDATION_FAILED","REGISTER_TRANSITION_REFUSED","REGISTER_TRANSITION_UNCERTAIN",
		"REGISTER_RESTORE_FAILED","CLEANUP_FAILED","PLATFORM_RELEASE_FAILED","DMAR_SNAPSHOT_FAILED","PROFILE_MISMATCH",
		"SCANOUT_MISMATCH","SCOPE_MISMATCH","RMRR_MISMATCH","APERTURE_UNAVAILABLE",
		"GPU_SUBMISSION_UNCERTAIN","GPU_RETIREMENT_UNCERTAIN","GPU_DATA_MISMATCH"};
	return n<sizeof(names)/sizeof(*names) ? names[n] : "INVALID";
}
enum n150_dma_transition_state : uint32_t {
	N150_DMA_NOT_STARTED, N150_DMA_ATTEMPTED, N150_DMA_ACTIVE,
	N150_DMA_RESTORED, N150_DMA_QUARANTINED
};
inline const char* n150_dma_transition_name(uint32_t n)
{
	static const char* const names[]={"NOT_STARTED","ATTEMPTED","ACTIVE","RESTORED","QUARANTINED"};
	return n<sizeof(names)/sizeof(*names) ? names[n] : "INVALID";
}
enum n150_gpu_submission_state : uint32_t {
	N150_GPU_NONE, N150_GPU_PUBLISHED, N150_GPU_UNCERTAIN, N150_GPU_RETIRED
};
inline const char* n150_gpu_submission_name(uint32_t n)
{
	static const char* const names[]={"NONE","PUBLISHED","UNCERTAIN","RETIRED"};
	return n<sizeof(names)/sizeof(*names) ? names[n] : "INVALID";
}
enum n150_verification_state : uint32_t {
	N150_VERIFY_NOT_RUN, N150_VERIFY_NONE, N150_VERIFY_PARTIAL, N150_VERIFY_COMPLETE
};
inline const char* n150_verification_name(uint32_t n)
{
	static const char* const names[]={"NOT_RUN","NONE","PARTIAL","COMPLETE"};
	return n<sizeof(names)/sizeof(*names) ? names[n] : "INVALID";
}
enum n150_report_outcome : uint32_t {
	N150_REPORT_NOT_RUN, N150_REPORT_RUNNING, N150_REPORT_BLOCKED,
	N150_REPORT_FAILED, N150_REPORT_QUARANTINED, N150_REPORT_HARDWARE_PASSED
};
inline const char* n150_report_outcome_name(uint32_t n)
{
	static const char* const names[]={"NOT_RUN","RUNNING","BLOCKED","FAILED","QUARANTINED","HARDWARE_PASSED"};
	return n<sizeof(names)/sizeof(*names) ? names[n] : "INVALID";
}

// ABI v2 is a separate ioctl and structure. The first 64 bytes preserve the
// complete v1 payload for diagnostics tooling; v2 fields are appended only
// to this new type. No physical addresses or predecessor table data appear.
struct n150_platform_status_v2 {
	n150_platform_status v1;
	uint32_t version;
	uint32_t size;
	uint32_t failureStage;
	uint32_t firstFailure;
	int32_t nativeStatus;
	int32_t cleanupStatus;
	uint32_t dmaTransition;
	uint32_t gpuSubmission;
	uint32_t verification;
	uint32_t outcome;
	uint32_t reserved;
	uint32_t reserved2;
};
static_assert(sizeof(n150_platform_status_v2)==112, "platform v2 ABI");
static_assert(offsetof(n150_platform_status_v2,version)==64, "platform v2 version offset");
static_assert(offsetof(n150_platform_status_v2,failureStage)==72, "platform v2 stage offset");
static_assert(offsetof(n150_platform_status_v2,firstFailure)==76, "platform v2 failure offset");
static_assert(offsetof(n150_platform_status_v2,nativeStatus)==80, "platform v2 native status offset");
static_assert(offsetof(n150_platform_status_v2,cleanupStatus)==84, "platform v2 cleanup offset");
static_assert(offsetof(n150_platform_status_v2,dmaTransition)==88, "platform v2 DMA offset");
static_assert(offsetof(n150_platform_status_v2,gpuSubmission)==92, "platform v2 GPU offset");
static_assert(offsetof(n150_platform_status_v2,verification)==96, "platform v2 verification offset");
static_assert(offsetof(n150_platform_status_v2,outcome)==100, "platform v2 outcome offset");
static_assert(offsetof(n150_platform_status_v2,reserved)==104, "platform v2 reserved offset");
static_assert(offsetof(n150_platform_status_v2,reserved2)==108, "platform v2 reserved2 offset");

// Diagnostic extension only. Neither old ioctl nor frozen v1/v2 layout changes.
struct n150_platform_status_v3 {
	n150_platform_status_v2 snapshot;
	uint32_t version,size;
	// 1 means a cleanup callback was observed (success or failure); 0 means
	// no cleanup report exists and snapshot.cleanupStatus must remain sentinel.
	uint32_t cleanupReported;
	uint32_t reserved;
};
static_assert(sizeof(n150_platform_status_v3)==128, "platform v3 ABI");
static_assert(offsetof(n150_platform_status_v3,snapshot)==0, "platform v3 snapshot offset");
static_assert(offsetof(n150_platform_status_v3,version)==112, "platform v3 version offset");
static_assert(offsetof(n150_platform_status_v3,size)==116, "platform v3 size offset");
static_assert(offsetof(n150_platform_status_v3,cleanupReported)==120, "platform v3 cleanupReported offset");
static_assert(offsetof(n150_platform_status_v3,reserved)==124, "platform v3 reserved offset");

// Cross-version snapshot equality helpers are placed after V2/V3 are fully
// declared so any translation unit can include this header independently.
inline bool n150_same_platform_status_v2(const n150_platform_status_v2& a,
	const n150_platform_status_v2& b)
{
	return n150_same_platform_status_v1(a.v1,b.v1)
		&& a.version==b.version && a.size==b.size
		&& a.failureStage==b.failureStage && a.firstFailure==b.firstFailure
		&& a.nativeStatus==b.nativeStatus && a.cleanupStatus==b.cleanupStatus
		&& a.dmaTransition==b.dmaTransition && a.gpuSubmission==b.gpuSubmission
		&& a.verification==b.verification && a.outcome==b.outcome
		&& a.reserved==b.reserved && a.reserved2==b.reserved2;
}
inline bool n150_same_platform_status_v3(const n150_platform_status_v3& a,
	const n150_platform_status_v3& b)
{
	return a.version==b.version && a.size==b.size
		&& a.cleanupReported==b.cleanupReported && a.reserved==b.reserved
		&& n150_same_platform_status_v2(a.snapshot,b.snapshot);
}

// ABI v4 appends bounded, read-only cache-policy evidence. V1/V2/V3 layouts
// and meanings remain frozen. No physical addresses or arbitrary MMIO dumps.
struct n150_platform_status_v4 {
	n150_platform_status_v3 snapshot;
	uint32_t version,size;
	n150_copy::CachePolicyDiagnostic cache;
	uint32_t reserved;
	uint32_t reserved2;
};
static_assert(sizeof(n150_platform_status_v4)==248, "platform v4 ABI");
static_assert(offsetof(n150_platform_status_v4,snapshot)==0, "platform v4 snapshot offset");
static_assert(offsetof(n150_platform_status_v4,version)==128, "platform v4 version offset");
static_assert(offsetof(n150_platform_status_v4,size)==132, "platform v4 size offset");
static_assert(offsetof(n150_platform_status_v4,cache)==136, "platform v4 cache offset");
static_assert(offsetof(n150_platform_status_v4,reserved)==240, "platform v4 reserved offset");
static_assert(offsetof(n150_platform_status_v4,reserved2)==244, "platform v4 reserved2 offset");
static_assert(sizeof(n150_platform_status)==64, "platform v1 unchanged");
static_assert(sizeof(n150_platform_status_v2)==112, "platform v2 unchanged");
static_assert(sizeof(n150_platform_status_v3)==128, "platform v3 unchanged");

inline bool n150_valid_presence_v4(const n150_platform_status_v4& x)
{
	if (x.version!=4 || x.size!=sizeof(x) || x.reserved || x.reserved2
		|| !n150_copy::validCachePolicyDiagnostic(x.cache))
		return false;
	return true;
}

inline bool n150_valid_presence(const n150_platform_status_v3& x)
{
	return x.version==3 && x.size==sizeof(x) && !x.reserved
		&& x.cleanupReported<=1
		&& (x.cleanupReported || x.snapshot.cleanupStatus==N150_NATIVE_STATUS_UNSET);
}

inline bool n150_valid_platform_status_v2(const n150_platform_status_v2& s,
	bool cleanupReported)
{
	if (s.version!=2 || s.size!=sizeof(s) || s.reserved || s.reserved2
		|| s.failureStage>=N150_FAIL_STAGE_GPU_VERIFICATION+1
		|| s.firstFailure>N150_FAIL_GPU_DATA_MISMATCH
		|| s.dmaTransition>N150_DMA_QUARANTINED
		|| s.gpuSubmission>N150_GPU_RETIRED
		|| s.verification>N150_VERIFY_COMPLETE
		|| s.outcome>N150_REPORT_HARDWARE_PASSED)
		return false;
	if (!cleanupReported && s.cleanupStatus!=N150_NATIVE_STATUS_UNSET) return false;
	const bool hasFailure=s.firstFailure!=N150_FAIL_NONE;
	if (!hasFailure) {
		if (s.failureStage!=N150_FAIL_STAGE_NONE || s.nativeStatus!=0)
			return false;
	} else if (s.failureStage==N150_FAIL_STAGE_NONE || s.nativeStatus==0)
		return false;

	// NOT_RUN may carry an early typed predecessor quarantine, but it may
	// never imply a GPU command or data verification.
	if (s.outcome==N150_REPORT_NOT_RUN) {
		if (s.verification!=N150_VERIFY_NOT_RUN || s.gpuSubmission!=N150_GPU_NONE)
			return false;
		if (s.dmaTransition==N150_DMA_QUARANTINED
			&& (!hasFailure || !cleanupReported || s.cleanupStatus==0))
			return false;
		// A pre-DMA mapping/unmap failure may leave a retained CPU/platform
		// resource while the translated DMA transition is still NOT_STARTED.
		// It remains NOT_RUN/GPU_NONE, but only with its typed first cause.
		if (cleanupReported && s.cleanupStatus!=0 && !hasFailure)
			return false;
		if (s.dmaTransition==N150_DMA_ACTIVE || s.dmaTransition==N150_DMA_ATTEMPTED)
			return false;
		return true;
	}
	if (s.outcome==N150_REPORT_RUNNING) {
		return !hasFailure && s.verification!=N150_VERIFY_NOT_RUN
			&& s.gpuSubmission!=N150_GPU_UNCERTAIN
			&& s.dmaTransition!=N150_DMA_QUARANTINED
			&& (!cleanupReported || s.cleanupStatus==0);
	}

	// Terminal pre-submit refusals need an immutable typed cause. A FAILED
	// report after definitely retired work can represent a data mismatch.
	if (s.outcome==N150_REPORT_BLOCKED
		&& (!hasFailure || s.gpuSubmission!=N150_GPU_NONE
			|| s.verification!=N150_VERIFY_NONE))
		return false;
	if (s.outcome==N150_REPORT_FAILED) {
		if (!hasFailure || s.verification==N150_VERIFY_COMPLETE) return false;
		if (s.gpuSubmission==N150_GPU_NONE
			&& s.verification!=N150_VERIFY_NONE)
			return false;
	}
	if (s.outcome==N150_REPORT_QUARANTINED) {
		if (!hasFailure) return false;
		if (s.dmaTransition==N150_DMA_QUARANTINED
			&& (!cleanupReported || s.cleanupStatus==0))
			return false;
		const bool retained=(cleanupReported && s.cleanupStatus!=0)
			|| s.dmaTransition==N150_DMA_QUARANTINED
			|| s.gpuSubmission==N150_GPU_UNCERTAIN
			|| s.gpuSubmission==N150_GPU_PUBLISHED;
		if (!retained) return false;
	} else if (cleanupReported && s.cleanupStatus!=0) {
		return false;
	}

	if (s.dmaTransition==N150_DMA_QUARANTINED
		&& s.outcome!=N150_REPORT_QUARANTINED)
		return false;
	if (s.dmaTransition==N150_DMA_ACTIVE || s.dmaTransition==N150_DMA_ATTEMPTED)
		return false;
	if (s.gpuSubmission==N150_GPU_NONE
		&& s.verification!=N150_VERIFY_NONE)
		return false;
	// One LOAD publishes both rectangles. Loss observed while issuing LOAD
	// can precede the exercise's uncertainty callback. Keep that first
	// cause, and independently require the exact custody/verification state.
	if (s.gpuSubmission==N150_GPU_UNCERTAIN || s.gpuSubmission==N150_GPU_PUBLISHED) {
		const uint32_t expected=s.gpuSubmission==N150_GPU_UNCERTAIN
			? N150_FAIL_GPU_SUBMISSION_UNCERTAIN : N150_FAIL_GPU_RETIREMENT_UNCERTAIN;
		if (s.outcome!=N150_REPORT_QUARANTINED
			|| s.dmaTransition!=N150_DMA_QUARANTINED
			|| s.verification!=N150_VERIFY_NONE || s.failureStage!=N150_FAIL_STAGE_DMA_TRANSITION
			|| (s.firstFailure!=expected && s.firstFailure!=N150_FAIL_ROUTE_LEASE_LOST))
			return false;
	}
	if (s.firstFailure==N150_FAIL_GPU_SUBMISSION_UNCERTAIN
		&& s.gpuSubmission!=N150_GPU_UNCERTAIN) return false;
	if (s.firstFailure==N150_FAIL_GPU_RETIREMENT_UNCERTAIN
		&& s.gpuSubmission!=N150_GPU_PUBLISHED) return false;
	// Mismatch is latched before owner.close(). A failed close retains the
	// owner without undoing proven retirement or the individual verdicts.
	if (s.firstFailure==N150_FAIL_GPU_DATA_MISMATCH
		&& (s.failureStage!=N150_FAIL_STAGE_GPU_VERIFICATION
			|| s.gpuSubmission!=N150_GPU_RETIRED || s.verification==N150_VERIFY_COMPLETE
			|| (s.outcome!=N150_REPORT_FAILED && !(s.outcome==N150_REPORT_QUARANTINED
				&& cleanupReported && s.cleanupStatus!=0))))
		return false;
	if (s.gpuSubmission==N150_GPU_RETIRED
		&& s.verification==N150_VERIFY_NOT_RUN)
		return false;
	if (s.verification==N150_VERIFY_COMPLETE
		&& s.gpuSubmission!=N150_GPU_RETIRED)
		return false;
	if (s.outcome==N150_REPORT_HARDWARE_PASSED)
		return !hasFailure && s.cleanupStatus==0
			&& s.v1.parked && s.v1.restored && s.v1.picture==1
			&& s.dmaTransition==N150_DMA_RESTORED
			&& s.gpuSubmission==N150_GPU_RETIRED
			&& s.verification==N150_VERIFY_COMPLETE;
	return true;
}

inline bool n150_valid_platform_status_v2(const n150_platform_status_v2& s)
{
	return n150_valid_platform_status_v2(s,s.cleanupStatus!=N150_NATIVE_STATUS_UNSET);
}
inline bool n150_valid_platform_status_v3(const n150_platform_status_v3& x)
{
	return n150_valid_presence(x)
		&& n150_valid_platform_status_v1(x.snapshot.v1)
		&& n150_valid_platform_status_v2(x.snapshot,x.cleanupReported!=0);
}
inline bool n150_valid_platform_status_v4(const n150_platform_status_v4& x)
{
	return n150_valid_presence_v4(x)
		&& n150_valid_platform_status_v3(x.snapshot);
}
#endif
