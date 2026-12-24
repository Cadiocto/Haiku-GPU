// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CACHE_POLICY_REPORT_STATE_H
#define RENKU_RUN002_CACHE_POLICY_REPORT_STATE_H
#include "PlatformEvidence.h"
namespace n150_copy {

// Owner-locked diagnostic state shared by the read-only V4 provider and the
// NativeTranslatedHandoff callback. The caller serializes all methods.
class CachePolicyReportState {
public:
	void reset()
	{
		fEvidence=CachePolicyDiagnostic{};
		fEpoch=0;
		fSeen=false;
	}
	bool record(uint64_t activeEpoch,bool ownerGranted,uint64_t callbackEpoch,
		const CachePolicyDiagnostic& evidence,int32_t invalidStatus)
	{
		if (!activeEpoch || activeEpoch!=callbackEpoch || !ownerGranted)
			return false;
		CachePolicyDiagnostic next=evidence;
		if (!validCachePolicyDiagnostic(next)) {
			next=CachePolicyDiagnostic{};
			next.reason=CACHE_POLICY_DIAGNOSTIC_INVALID;
			next.stage=CACHE_STAGE_OPEN_VALIDATE;
			next.item=CACHE_ITEM_NONE;
			next.nativeStatus=invalidStatus ? invalidStatus : -1;
			next.ownerState=CACHE_OWNER_HELD;
			next.validFlags=CACHE_VALID_OWNER_CHECK;
		}
		if (!fSeen) {
			fEvidence=next;
			fEpoch=activeEpoch;
			fSeen=true;
			return true;
		}
		if (fEpoch!=activeEpoch) return false;
		// First cache-policy cause and its provenance tuple are immutable.
		if (fEvidence.reason!=CACHE_POLICY_NONE
			&& (next.reason!=fEvidence.reason || next.stage!=fEvidence.stage
				|| next.item!=fEvidence.item || next.nativeStatus!=fEvidence.nativeStatus))
			return false;
		// The first cleanup error is also immutable across successful retries.
		if (fEvidence.cleanupFirstError!=CACHE_POLICY_STATUS_UNSET
			&& next.cleanupFirstError!=CACHE_POLICY_STATUS_UNSET
			&& next.cleanupFirstError!=fEvidence.cleanupFirstError)
			return false;
		if (fEvidence.cleanupFirstError!=CACHE_POLICY_STATUS_UNSET
			&& next.cleanupFirstError==CACHE_POLICY_STATUS_UNSET)
			next.cleanupFirstError=fEvidence.cleanupFirstError;
		// Evidence is cumulative. Reject a delayed callback that would erase
		// mapping, VM, ownership, sampling or cleanup facts already observed.
		if ((next.validFlags&fEvidence.validFlags)!=fEvidence.validFlags)
			return false;
		fEvidence=next;
		return true;
	}
	void snapshot(const n150_platform_status_v3& v3,n150_platform_status_v4& out) const
	{
		out=n150_platform_status_v4{};
		out.snapshot=v3;
		out.version=4;
		out.size=sizeof(out);
		out.cache=fEvidence;
		out.reserved=0;
		out.reserved2=0;
	}
	const CachePolicyDiagnostic& evidence() const { return fEvidence; }
	bool seen() const { return fSeen; }
	uint64_t epoch() const { return fEpoch; }
private:
	CachePolicyDiagnostic fEvidence{};
	uint64_t fEpoch=0;
	bool fSeen=false;
};
}
#endif
