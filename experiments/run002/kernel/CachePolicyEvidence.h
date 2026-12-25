// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CACHE_POLICY_EVIDENCE_H
#define RENKU_RUN002_CACHE_POLICY_EVIDENCE_H
#include <stddef.h>
#include <stdint.h>
namespace n150_copy {
constexpr int32_t CACHE_POLICY_STATUS_UNSET=INT32_MIN;

enum CachePolicyStage : uint32_t {
	CACHE_STAGE_NONE=0, CACHE_STAGE_OPEN_VALIDATE, CACHE_STAGE_VM_MOCS_PAT,
	CACHE_STAGE_MAP_MOCS_PAT, CACHE_STAGE_VM_L3CC, CACHE_STAGE_MAP_L3CC,
	CACHE_STAGE_LIVE_VALIDATE, CACHE_STAGE_SAMPLE, CACHE_STAGE_POLICY,
	CACHE_STAGE_CLEANUP, CACHE_STAGE_LIMIT
};
enum CachePolicyReason : uint32_t {
	CACHE_POLICY_NONE=0,
	CACHE_POLICY_SESSION_BUSY,
	CACHE_POLICY_INVALID_EPOCH,
	CACHE_POLICY_OWNER_CALLBACK_MISSING,
	CACHE_POLICY_OWNER_NOT_HELD,
	CACHE_POLICY_BAR_BASE_ZERO,
	CACHE_POLICY_BAR_ALIGNMENT,
	CACHE_POLICY_BAR_SIZE,
	CACHE_POLICY_BAR_RANGE,
	CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_MOCS_PAT,
	CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_L3CC,
	CACHE_POLICY_OWNER_LOST_BEFORE_MAP_MOCS_PAT,
	CACHE_POLICY_MAP_MOCS_PAT_FAILED,
	CACHE_POLICY_MAP_MOCS_PAT_NULL,
	CACHE_POLICY_OWNER_LOST_AFTER_MAP_MOCS_PAT,
	CACHE_POLICY_OWNER_LOST_BEFORE_MAP_L3CC,
	CACHE_POLICY_MAP_L3CC_FAILED,
	CACHE_POLICY_MAP_L3CC_NULL,
	CACHE_POLICY_OWNER_LOST_AFTER_MAP_L3CC,
	CACHE_POLICY_LIVE_EPOCH_INVALID,
	CACHE_POLICY_LIVE_STATE_LOST,
	CACHE_POLICY_VIEW_MOCS_PAT_NULL,
	CACHE_POLICY_VIEW_L3CC_NULL,
	CACHE_POLICY_OWNER_LOST_BEFORE_SAMPLE,
	CACHE_POLICY_SAMPLE_UNSTABLE_MOCS3,
	CACHE_POLICY_MOCS3_MISMATCH,
	CACHE_POLICY_SAMPLE_UNSTABLE_PAT0,
	CACHE_POLICY_PAT0_MISMATCH,
	CACHE_POLICY_SAMPLE_UNSTABLE_L3CC3,
	CACHE_POLICY_L3CC_MISMATCH,
	CACHE_POLICY_SAMPLE_UNSTABLE_PAT_INDEX,
	CACHE_POLICY_NO_COMMON_PAT,
	CACHE_POLICY_SELECTED_PAT_UNUSABLE,
	CACHE_POLICY_OWNER_LOST_AFTER_SAMPLE,
	CACHE_POLICY_CLEANUP_FAILED,
	CACHE_POLICY_DIAGNOSTIC_INVALID,
	// Appended V4 reasons preserve all pre-existing numeric values.
	CACHE_POLICY_TABLE_INIT_FAILED,
	CACHE_POLICY_QUIESCE_FAILED,
	CACHE_POLICY_PAT_TABLE_MISMATCH,
	CACHE_POLICY_REASON_LIMIT
};
enum CachePolicyItem : uint32_t {
	CACHE_ITEM_NONE=0, CACHE_ITEM_EPOCH, CACHE_ITEM_OWNER, CACHE_ITEM_BAR,
	CACHE_ITEM_VM_MOCS_PAT, CACHE_ITEM_VM_L3CC, CACHE_ITEM_MAP_MOCS_PAT,
	CACHE_ITEM_MAP_L3CC, CACHE_ITEM_VIEW_MOCS_PAT, CACHE_ITEM_VIEW_L3CC,
	CACHE_ITEM_MOCS3, CACHE_ITEM_PAT0, CACHE_ITEM_PAT1, CACHE_ITEM_PAT2,
	CACHE_ITEM_PAT3, CACHE_ITEM_L3CC3, CACHE_ITEM_OWNER_AFTER_SAMPLE,
	CACHE_ITEM_TABLES, CACHE_ITEM_PAT_TABLE,
	CACHE_ITEM_LIMIT
};
enum CachePolicyOwnerState : uint32_t {
	CACHE_OWNER_UNKNOWN=0, CACHE_OWNER_HELD, CACHE_OWNER_LOST
};
enum CachePolicySampleStability : uint32_t {
	CACHE_SAMPLE_UNKNOWN=0, CACHE_SAMPLE_STABLE, CACHE_SAMPLE_UNSTABLE
};
enum CachePolicyValidFlag : uint32_t {
	CACHE_VALID_EPOCH=1u<<0,
	CACHE_VALID_OWNER_CHECK=1u<<1,
	CACHE_VALID_BAR=1u<<2,
	CACHE_VALID_VM_MOCS_PAT=1u<<3,
	CACHE_VALID_VM_L3CC=1u<<4,
	CACHE_VALID_MAP_MOCS_PAT=1u<<5,
	CACHE_VALID_MAP_L3CC=1u<<6,
	CACHE_VALID_VIEW_MOCS_PAT=1u<<7,
	CACHE_VALID_VIEW_L3CC=1u<<8,
	CACHE_VALID_SAMPLE0=1u<<9,
	CACHE_VALID_SAMPLE1=1u<<10,
	CACHE_VALID_SAMPLE_STABILITY=1u<<11,
	CACHE_VALID_SELECTED_PAT=1u<<12,
	CACHE_VALID_CLEANUP_ATTEMPTED=1u<<13,
	CACHE_VALID_CLEANUP_COMPLETE=1u<<14,
	CACHE_VALID_OPEN_COMPLETE=1u<<15,
	// Full Gen12 MOCS/PAT/L3CC initialization and readback was proven.
	CACHE_VALID_TABLES_READY=1u<<16
};
constexpr uint32_t CACHE_VALID_FLAGS_MASK=(1u<<17)-1;

struct CachePolicySample {
	uint32_t mocs3=0;
	uint32_t pat[4]{};
	uint32_t l3Pair=0;
};
struct CachePolicyDiagnostic {
	uint32_t validFlags=0;
	uint32_t reason=CACHE_POLICY_NONE;
	uint32_t stage=CACHE_STAGE_NONE;
	uint32_t item=CACHE_ITEM_NONE;
	int32_t nativeStatus=0;
	int32_t mapMocsPatStatus=CACHE_POLICY_STATUS_UNSET;
	int32_t mapL3ccStatus=CACHE_POLICY_STATUS_UNSET;
	int32_t cleanupStatus=CACHE_POLICY_STATUS_UNSET;
	int32_t cleanupFirstError=CACHE_POLICY_STATUS_UNSET;
	uint32_t ownerState=CACHE_OWNER_UNKNOWN;
	uint32_t sampleStability=CACHE_SAMPLE_UNKNOWN;
	uint32_t selectedPat=UINT32_MAX;
	uint32_t vmStateMocsPat=UINT32_MAX;
	uint32_t vmStateL3cc=UINT32_MAX;
	CachePolicySample samples[2]{};
};
static_assert(sizeof(CachePolicySample)==24,"cache evidence sample ABI");
static_assert(offsetof(CachePolicySample,mocs3)==0,"cache sample MOCS offset");
static_assert(offsetof(CachePolicySample,pat)==4,"cache sample PAT offset");
static_assert(offsetof(CachePolicySample,l3Pair)==20,"cache sample L3CC offset");
static_assert(sizeof(CachePolicyDiagnostic)==104,"cache evidence diagnostic ABI");
static_assert(offsetof(CachePolicyDiagnostic,validFlags)==0,"cache diagnostic flags offset");
static_assert(offsetof(CachePolicyDiagnostic,reason)==4,"cache diagnostic reason offset");
static_assert(offsetof(CachePolicyDiagnostic,stage)==8,"cache diagnostic stage offset");
static_assert(offsetof(CachePolicyDiagnostic,item)==12,"cache diagnostic item offset");
static_assert(offsetof(CachePolicyDiagnostic,nativeStatus)==16,"cache diagnostic status offset");
static_assert(offsetof(CachePolicyDiagnostic,mapMocsPatStatus)==20,"cache diagnostic MOCS map offset");
static_assert(offsetof(CachePolicyDiagnostic,mapL3ccStatus)==24,"cache diagnostic L3 map offset");
static_assert(offsetof(CachePolicyDiagnostic,cleanupStatus)==28,"cache diagnostic cleanup offset");
static_assert(offsetof(CachePolicyDiagnostic,cleanupFirstError)==32,"cache diagnostic first cleanup offset");
static_assert(offsetof(CachePolicyDiagnostic,ownerState)==36,"cache diagnostic owner offset");
static_assert(offsetof(CachePolicyDiagnostic,sampleStability)==40,"cache diagnostic stability offset");
static_assert(offsetof(CachePolicyDiagnostic,selectedPat)==44,"cache diagnostic selected PAT offset");
static_assert(offsetof(CachePolicyDiagnostic,vmStateMocsPat)==48,"cache diagnostic VM MOCS offset");
static_assert(offsetof(CachePolicyDiagnostic,vmStateL3cc)==52,"cache diagnostic VM L3 offset");
static_assert(offsetof(CachePolicyDiagnostic,samples)==56,"cache diagnostic samples offset");

inline const char* cachePolicyReasonName(uint32_t n)
{
	static const char* const names[]={
		"none","session_busy","invalid_epoch","owner_callback_missing","owner_not_held",
		"bar_base_zero","bar_alignment","bar_size","bar_range",
		"vm_descriptor_conflict_mocs_pat","vm_descriptor_conflict_l3cc",
		"owner_lost_before_map_mocs_pat","map_mocs_pat_failed","map_mocs_pat_null",
		"owner_lost_after_map_mocs_pat","owner_lost_before_map_l3cc","map_l3cc_failed",
		"map_l3cc_null","owner_lost_after_map_l3cc","live_epoch_invalid",
		"live_state_lost","view_mocs_pat_null","view_l3cc_null",
		"owner_lost_before_sample","sample_unstable_mocs3","mocs3_mismatch",
		"sample_unstable_pat0","pat0_mismatch","sample_unstable_l3cc3","l3cc_mismatch",
		"sample_unstable_pat_index","no_common_pat","selected_pat_unusable",
		"owner_lost_after_sample","cleanup_failed","diagnostic_invalid",
		"table_init_failed","quiesce_failed","pat_table_mismatch"
	};
	return n<sizeof(names)/sizeof(*names) ? names[n] : "invalid";
}
inline const char* cachePolicyStageName(uint32_t n)
{
	static const char* const names[]={"none","open_validate","vm_mocs_pat",
		"map_mocs_pat","vm_l3cc","map_l3cc","live_validate","sample","policy","cleanup"};
	return n<sizeof(names)/sizeof(*names) ? names[n] : "invalid";
}
inline const char* cachePolicyItemName(uint32_t n)
{
	static const char* const names[]={"none","epoch","owner","bar","vm_mocs_pat",
		"vm_l3cc","map_mocs_pat","map_l3cc","view_mocs_pat","view_l3cc",
		"mocs3","pat0","pat1","pat2","pat3","l3cc3","owner_after_sample",
		"tables","pat_table"};
	return n<sizeof(names)/sizeof(*names) ? names[n] : "invalid";
}
inline bool validCachePolicyDiagnostic(const CachePolicyDiagnostic& d)
{
	if ((d.validFlags&~CACHE_VALID_FLAGS_MASK) || d.reason>=CACHE_POLICY_REASON_LIMIT
		|| d.stage>=CACHE_STAGE_LIMIT || d.item>=CACHE_ITEM_LIMIT
		|| d.ownerState>CACHE_OWNER_LOST || d.sampleStability>CACHE_SAMPLE_UNSTABLE
		|| (d.selectedPat!=UINT32_MAX && d.selectedPat>3))
		return false;
	if (d.reason==CACHE_POLICY_DIAGNOSTIC_INVALID) return false;
	if (d.reason==CACHE_POLICY_NONE) {
		if (d.nativeStatus!=0 || d.stage!=CACHE_STAGE_NONE || d.item!=CACHE_ITEM_NONE)
			return false;
	} else if (d.nativeStatus==0 || d.stage==CACHE_STAGE_NONE) return false;

	// open() publishes progress between checks, including a failed map
	// before its failure tuple. Require prerequisites, not later events.
	const auto has=[&](uint32_t bits) { return (d.validFlags&bits)==bits; };
	if (has(CACHE_VALID_OWNER_CHECK) && !has(CACHE_VALID_EPOCH)) return false;
	if (has(CACHE_VALID_BAR) && !has(CACHE_VALID_OWNER_CHECK)) return false;
	if (has(CACHE_VALID_VM_MOCS_PAT) && !has(CACHE_VALID_BAR)) return false;
	if (has(CACHE_VALID_MAP_MOCS_PAT) && !has(CACHE_VALID_VM_MOCS_PAT)) return false;
	if (has(CACHE_VALID_VM_L3CC)
		&& (!has(CACHE_VALID_MAP_MOCS_PAT) || d.mapMocsPatStatus!=0)) return false;
	if (has(CACHE_VALID_MAP_L3CC) && !has(CACHE_VALID_VM_L3CC)) return false;
	// Historical L3 map failures can lack a separate first-view flag.
	// A second usable view or an initialized table requires both.
	if (has(CACHE_VALID_VIEW_L3CC) && !has(CACHE_VALID_VIEW_MOCS_PAT)) return false;
	const bool ownerChecked=(d.validFlags&CACHE_VALID_OWNER_CHECK)!=0;
	if (ownerChecked==(d.ownerState==CACHE_OWNER_UNKNOWN)) return false;
	if (!(d.validFlags&CACHE_VALID_VM_MOCS_PAT) && d.vmStateMocsPat!=UINT32_MAX)
		return false;
	if (!(d.validFlags&CACHE_VALID_VM_L3CC) && d.vmStateL3cc!=UINT32_MAX)
		return false;
	if (!(d.validFlags&CACHE_VALID_MAP_MOCS_PAT)
		&& d.mapMocsPatStatus!=CACHE_POLICY_STATUS_UNSET) return false;
	if (!(d.validFlags&CACHE_VALID_MAP_L3CC)
		&& d.mapL3ccStatus!=CACHE_POLICY_STATUS_UNSET) return false;
	if ((d.validFlags&CACHE_VALID_MAP_MOCS_PAT)
		&& d.mapMocsPatStatus==CACHE_POLICY_STATUS_UNSET) return false;
	if ((d.validFlags&CACHE_VALID_MAP_L3CC)
		&& d.mapL3ccStatus==CACHE_POLICY_STATUS_UNSET) return false;
	if ((d.validFlags&CACHE_VALID_MAP_MOCS_PAT) && d.mapMocsPatStatus>0)
		return false;
	if ((d.validFlags&CACHE_VALID_MAP_L3CC) && d.mapL3ccStatus>0)
		return false;
	if ((d.validFlags&CACHE_VALID_CLEANUP_ATTEMPTED)
		&& d.cleanupStatus==CACHE_POLICY_STATUS_UNSET)
		return false;
	if (d.cleanupFirstError!=CACHE_POLICY_STATUS_UNSET && d.cleanupFirstError>=0)
		return false;
	if (!(d.validFlags&CACHE_VALID_SAMPLE0)) {
		const auto& s=d.samples[0];
		if (s.mocs3 || s.pat[0] || s.pat[1] || s.pat[2] || s.pat[3] || s.l3Pair)
			return false;
	}
	if (!(d.validFlags&CACHE_VALID_SAMPLE1)) {
		const auto& s=d.samples[1];
		if (s.mocs3 || s.pat[0] || s.pat[1] || s.pat[2] || s.pat[3] || s.l3Pair)
			return false;
	}
	if ((d.validFlags&CACHE_VALID_VIEW_MOCS_PAT)
		&& (!(d.validFlags&CACHE_VALID_MAP_MOCS_PAT) || d.mapMocsPatStatus<0))
		return false;
	if ((d.validFlags&CACHE_VALID_VIEW_L3CC)
		&& (!(d.validFlags&CACHE_VALID_MAP_L3CC) || d.mapL3ccStatus<0))
		return false;

	if (!has(CACHE_VALID_CLEANUP_ATTEMPTED)) {
		if (d.cleanupStatus!=CACHE_POLICY_STATUS_UNSET
			|| d.cleanupFirstError!=CACHE_POLICY_STATUS_UNSET
			|| has(CACHE_VALID_CLEANUP_COMPLETE)) return false;
	} else if (d.cleanupStatus>0 || (d.cleanupStatus==0)!=has(CACHE_VALID_CLEANUP_COMPLETE)
		|| (d.cleanupStatus!=0 && d.cleanupFirstError==CACHE_POLICY_STATUS_UNSET))
		return false;

	// live() publishes both bounded samples and their stability together.
	// Old sample-only failures may lack the later mapping details.
	const uint32_t samples=CACHE_VALID_SAMPLE0|CACHE_VALID_SAMPLE1|CACHE_VALID_SAMPLE_STABILITY;
	if (d.validFlags&samples) {
		if (!has(samples|CACHE_VALID_OWNER_CHECK) || d.sampleStability==CACHE_SAMPLE_UNKNOWN)
			return false;
		if (has(CACHE_VALID_BAR) && !has(CACHE_VALID_VIEW_L3CC)) return false;
	} else if (d.sampleStability!=CACHE_SAMPLE_UNKNOWN) return false;
	// Only a typed, observed difference can supersede an earlier stable
	// pair. Never accept a generic failure as evidence of unstable words.
	const auto& a=d.samples[0];
	const auto& b=d.samples[1];
	const bool unstable=d.reason==CACHE_POLICY_SAMPLE_UNSTABLE_MOCS3
		|| d.reason==CACHE_POLICY_SAMPLE_UNSTABLE_PAT0
		|| d.reason==CACHE_POLICY_SAMPLE_UNSTABLE_PAT_INDEX
		|| d.reason==CACHE_POLICY_SAMPLE_UNSTABLE_L3CC3;
	if (unstable!=(d.sampleStability==CACHE_SAMPLE_UNSTABLE)) return false;
	if (unstable) {
		if (d.stage!=CACHE_STAGE_SAMPLE) return false;
		if (d.reason==CACHE_POLICY_SAMPLE_UNSTABLE_MOCS3) {
			if (d.item!=CACHE_ITEM_MOCS3 || a.mocs3==b.mocs3) return false;
		} else if (d.reason==CACHE_POLICY_SAMPLE_UNSTABLE_L3CC3) {
			if (d.item!=CACHE_ITEM_L3CC3 || a.l3Pair==b.l3Pair) return false;
		} else {
			if (d.item<CACHE_ITEM_PAT0 || d.item>CACHE_ITEM_PAT3
				|| (d.reason==CACHE_POLICY_SAMPLE_UNSTABLE_PAT0 && d.item!=CACHE_ITEM_PAT0))
				return false;
			const auto i=d.item-CACHE_ITEM_PAT0;
			if (a.pat[i]==b.pat[i]) return false;
		}
	}
	if (has(CACHE_VALID_SELECTED_PAT)) {
		if (!has(samples) || d.selectedPat>3
			|| (unstable && !has(CACHE_VALID_OPEN_COMPLETE))) return false;
		if (has(CACHE_VALID_TABLES_READY) && d.selectedPat!=3) return false;
	} else if (d.selectedPat!=UINT32_MAX) return false;
	if (d.validFlags&CACHE_VALID_TABLES_READY) {
		const uint32_t mapped=CACHE_VALID_VM_MOCS_PAT|CACHE_VALID_VM_L3CC
			|CACHE_VALID_MAP_MOCS_PAT|CACHE_VALID_MAP_L3CC
			|CACHE_VALID_VIEW_MOCS_PAT|CACHE_VALID_VIEW_L3CC;
		if ((d.validFlags&mapped)!=mapped) return false;
	}
	if (d.validFlags&CACHE_VALID_OPEN_COMPLETE) {
		// open() completes all table writes/readbacks and its initial live sample.
		const uint32_t required=CACHE_VALID_EPOCH|CACHE_VALID_OWNER_CHECK|CACHE_VALID_BAR
			|CACHE_VALID_VM_MOCS_PAT|CACHE_VALID_VM_L3CC
			|CACHE_VALID_MAP_MOCS_PAT|CACHE_VALID_MAP_L3CC
			|CACHE_VALID_VIEW_MOCS_PAT|CACHE_VALID_VIEW_L3CC
			|CACHE_VALID_SAMPLE0|CACHE_VALID_SAMPLE1|CACHE_VALID_SAMPLE_STABILITY
			|CACHE_VALID_SELECTED_PAT|CACHE_VALID_TABLES_READY;
		// A later live() sample can expose drift after open() succeeded.
		if (!has(required) || (!unstable && d.sampleStability!=CACHE_SAMPLE_STABLE)) return false;
	}

	if (d.reason==CACHE_POLICY_MAP_MOCS_PAT_FAILED
		&& (!has(CACHE_VALID_MAP_MOCS_PAT) || d.mapMocsPatStatus>=0
			|| d.mapMocsPatStatus!=d.nativeStatus || d.stage!=CACHE_STAGE_MAP_MOCS_PAT
			|| d.item!=CACHE_ITEM_MAP_MOCS_PAT))
		return false;
	if (d.reason==CACHE_POLICY_MAP_L3CC_FAILED
		&& (!has(CACHE_VALID_MAP_L3CC) || d.mapL3ccStatus>=0
			|| d.mapL3ccStatus!=d.nativeStatus || d.stage!=CACHE_STAGE_MAP_L3CC
			|| d.item!=CACHE_ITEM_MAP_L3CC))
		return false;
	if (d.reason==CACHE_POLICY_TABLE_INIT_FAILED
		&& (d.stage!=CACHE_STAGE_POLICY || d.item!=CACHE_ITEM_TABLES))
		return false;
	if (d.reason==CACHE_POLICY_QUIESCE_FAILED
		&& (d.stage!=CACHE_STAGE_POLICY || d.item!=CACHE_ITEM_OWNER
			|| !has(CACHE_VALID_VIEW_L3CC)
			|| (d.validFlags&(CACHE_VALID_TABLES_READY|samples))))
		return false;
	if (d.reason==CACHE_POLICY_PAT_TABLE_MISMATCH
		&& (d.stage!=CACHE_STAGE_POLICY || d.item!=CACHE_ITEM_PAT_TABLE))
		return false;
	return true;
}
}
#endif
