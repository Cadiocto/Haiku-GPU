// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_BOOT_RESULT_H
#define RENKU_RUN002_CANDIDATE_BOOT_RESULT_H
#include <stdint.h>
#ifdef __cplusplus
#include "CandidateSubmission.h"
#endif
#define RENKU_N150_READ_BOOT_RESULT UINT32_C(0x4e313502)
#define RENKU_N150_BOOT_RESULT_VERSION UINT32_C(2)

// Independent, read-only ABI. Existing ledger and platform layouts
// remain unchanged. No token, lease or device address crosses the ABI.
#define RENKU_N150_READ_SESSION UINT32_C(0x4e313508)
#define RENKU_N150_SESSION_VERSION UINT32_C(1)
#define RENKU_N150_SESSION_ITEM "renku/n150/session/v1"
struct n150_capture_session {
	uint32_t version,size;
	uint8_t id[16];
};
#ifdef __cplusplus
static_assert(sizeof(n150_capture_session)==24);
inline bool n150_valid_session(const n150_capture_session& session)
{
	if (session.version!=RENKU_N150_SESSION_VERSION || session.size!=sizeof(session)) return false;
	unsigned different=0;
	for (unsigned half=0;half<16;half+=8) {
		unsigned set=0,clear=0;
		for (unsigned i=0;i<8;i++) {
			const auto value=session.id[half+i];
			set|=value;
			clear|=value^255;
			different|=value^session.id[i];
		}
		if (!set || !clear) return false;
	}
	return different!=0;
}
inline void n150_session_hex(const n150_capture_session& session,char* out)
{
	constexpr char digits[]="0123456789abcdef";
	for (const auto byte : session.id) {
		*out++=digits[byte>>4];
		*out++=digits[byte&15];
	}
	*out=0;
}
#endif

enum n150_execution_outcome {
	N150_NOT_RUN=0, N150_BLOCKED, N150_RUNNING, N150_HARDWARE_PASSED,
	N150_FAILED, N150_QUARANTINED
};
enum n150_execution_operation { N150_EXEC_COPY=1, N150_EXEC_FILL=2, N150_EXEC_BOTH=3 };
enum {
	N150_EXEC_JOB_VERIFIED=8,
	N150_EXEC_JOB_MISMATCH=9,
	N150_EXEC_JOB_QUARANTINE=10,
	N150_EXEC_JOB_CLEANUP_PENDING=11,
	N150_EXEC_JOB_PUBLICATION_UNCERTAIN=12,
	N150_EXEC_DATA_PASSED=0
};
struct n150_candidate_result {
	uint32_t version,size;
	int32_t startup,teardown;
	uint32_t outcome,copy,fill;
	uint32_t copyResult,fillResult,submitted,verified,reserved;
	uint64_t elapsedUs;
};
#ifdef __cplusplus
static_assert(sizeof(n150_candidate_result)==56);

// Supplemental ABI only. Repeating the immutable ledger and the launch SID
// lets a reader reject a torn snapshot even when the outcome didn't change.
#define RENKU_N150_READ_SUBMISSION UINT32_C(0x4e313509)
struct n150_submission_record {
	uint32_t version,size;
	n150_capture_session session;
	n150_copy::SubmissionTrace event;
	uint32_t reserved;
	n150_candidate_result ledger;
};
static_assert(sizeof(n150_submission_record)==160);

inline bool n150_valid_outcome(const n150_candidate_result& r);

inline bool n150_data_verdict(uint32_t status)
{
	return status==N150_EXEC_JOB_VERIFIED || status==N150_EXEC_JOB_MISMATCH;
}

inline bool n150_complete_submission(const n150_copy::SubmissionTrace& x)
{
	using T=n150_copy::SubmissionTrace;
	return (x.mode==T::Execlists || x.closedLegacy()) && x.stage==T::None && x.reason==T::Ok
		&& x.words==4 && x.attempted==1 && x.confirmed==1 && x.retired==1
		&& x.sampled==1 && x.stop==1 && x.idle==1 && x.ring==1
		&& x.bindingResult()==1 && !x.returnCode()
		&& x.installed==7 && x.restored==7 && !x.cancelled && x.sqRestored==1;
}

inline bool n150_valid_submission(const n150_submission_record& r)
{
	using T=n150_copy::SubmissionTrace;
	const auto& x=r.event;
	const auto& job=r.ledger;
	if (r.version!=1 || r.size!=sizeof(r) || r.reserved || !n150_valid_session(r.session)
		|| !n150_valid_outcome(job)
		|| job.outcome==N150_RUNNING || job.outcome==N150_NOT_RUN
		|| x.mode>T::LegacyClosed1 || x.stage>T::Release || x.reason>T::GtFault
		|| (x.stage==T::None)!=(x.reason==T::Ok) || x.initialStop>1
		|| (x.mode==T::Unknown && x.initialStop)
		|| x.words>4 || x.attempted>1 || x.confirmed>x.attempted || x.retired>x.confirmed
		|| x.sampled>1 || x.stop>x.sampled || x.idle>x.sampled
		|| x.installed>7 || x.restored>x.installed || x.cancelled>1 || x.sqRestored>1
		|| x.ring>2 || x.bindingResult()>2 || !T::validReturnCode(x.returnCode())) return false;
	// CopyJob returns both verdicts only after the private mappings and
	// queue have been restored. A subsequent owner close can still fail.
	// CleanupPending can hold raw observations without either verdict.
	if (n150_data_verdict(job.copy) || n150_data_verdict(job.fill)) {
		if (!n150_data_verdict(job.copy) || !n150_data_verdict(job.fill)
			|| job.startup || job.submitted!=N150_EXEC_BOTH || !x.retired
			|| x.installed!=7 || x.restored!=7 || !x.sqRestored
			|| (x.mode!=T::Execlists && !x.closedLegacy())
			|| (x.stage!=T::None && x.stage!=T::Release)) return false;
	}
	// saveOriginal finishes capture before the first activation store.
	// Revocation is reported only by the last activation permission check.
	const auto fault=x.returnCode();
	if (x.mode>=T::LegacyIssued && fault/10==1) return false;
	if (x.mode==T::Legacy && (fault/10==1 || fault/10==9)) {
		if (!x.sampled || x.stage!=T::Admission || x.ring || x.bindingResult()
			|| fault%10>5 || fault==91
			|| (x.reason!=T::Engine && !(x.reason==T::GtFault && (fault==11 || fault==15 || fault==95))
				&& !(x.reason==T::Owner && fault==95))) return false;
	}
	// For a captured Legacy engine a rejection during activation and
	// an uncertain write are different outcomes, even before any PTE.
	if ((x.mode==T::Legacy || x.mode>=T::LegacyIssued) && x.stage==T::Admission
		&& x.returnCode()/10==9) {
		// The new working image is sealed before STOP is withdrawn.
		// A GT fault there is post-adoption but still pre-bind.
		const bool resumeFault=x.mode==T::LegacyExec && x.reason==T::GtFault && fault==98
			&& !x.installed && !x.sqRestored && !x.cancelled && !x.ring && !x.bindingResult()
			&& job.outcome==N150_QUARANTINED;
		if ((x.reason==T::Owner || x.reason==T::Clock || x.reason==T::GtFault)
			&& x.mode!=T::Legacy && x.mode!=T::LegacyIssued && !resumeFault) return false;
		if ((x.reason==T::Queue || x.reason==T::RingMode || x.reason==T::Binding
			|| x.reason==T::ModeChanged) && x.mode!=T::LegacyIssued) return false;
	}
	if ((x.words && (!x.executingMode() || x.installed!=7))
		|| (x.mode>=T::LegacyIssued && !x.sampled)
		|| (x.mode==T::Legacy && (x.installed || x.cancelled || x.sqRestored))
		|| (x.mode==T::LegacyIssued && (x.installed || x.cancelled || x.attempted
			|| x.sqRestored || x.ring || x.bindingResult() || x.stage!=T::Admission
			|| x.returnCode()/10!=9 || job.outcome!=N150_QUARANTINED
			|| (x.reason==T::Binding ? (x.returnCode()<92 || x.returnCode()>94)
				: x.returnCode()!=95 || (x.reason!=T::ModeChanged
					&& x.reason!=T::Queue && x.reason!=T::RingMode && x.reason!=T::Owner && x.reason!=T::Clock
					&& x.reason!=T::GtFault && x.reason!=T::Engine))))
		|| (x.mode==T::LegacyExec && job.outcome==N150_BLOCKED)
		|| (x.closedLegacy() && (x.installed!=7 || x.restored!=7 || !x.sqRestored
			|| !(x.retired || x.cancelled) || (x.mode==T::LegacyClosed1 && !x.retired)))
		|| (x.attempted && x.words!=4) || (job.submitted && !x.confirmed)
		|| (job.verified && !x.retired) || (x.retired && !job.submitted)
		|| (x.attempted && (x.cancelled || (x.sqRestored && !x.retired)))
		|| (x.cancelled && x.words && !x.sqRestored)
		|| (x.reason==T::LegacyUnsupported && (x.stage!=T::Admission
			|| x.mode!=T::Legacy || x.installed || x.words || x.cancelled))) return false;
	// The first failed write may itself have landed before its guard
	// reported loss. The word count is an observation, never a retry token.
	const bool before=x.stage==T::FirstWord || x.stage==T::Descriptor || x.stage==T::BeforeLoad;
	if ((before && x.attempted) || (x.stage==T::FirstWord && x.words>1)
		|| (x.stage==T::Descriptor && !x.words) || (x.stage==T::BeforeLoad && x.words!=4)
		|| (x.stage==T::Load && (!x.confirmed || job.submitted))
		|| (x.stage==T::Posting && (!x.attempted || x.confirmed))
		|| (x.stage==T::Retirement && !job.submitted)
		|| (x.sqRestored && !x.attempted && !x.cancelled && job.outcome!=N150_QUARANTINED)
		|| (x.words && !x.attempted && !x.cancelled && job.outcome!=N150_QUARANTINED)
		|| (before && (x.reason==T::Hwsp || x.reason==T::Csb || x.reason==T::Content
			|| x.reason==T::Binding) && x.bindingResult()!=2)
		|| ((x.reason==T::RingStart || x.reason==T::RingHead || x.reason==T::RingTail
			|| x.reason==T::RingEndpoint || x.reason==T::RingControl) && x.ring!=2))
		return false;
	return job.outcome!=N150_HARDWARE_PASSED || n150_complete_submission(x);
}

// verified bits can only be recorded after real submit, engine retirement,
// CPU-visible data verification, and the per-job completion returned Verified.
inline n150_execution_outcome n150_finish_outcome(const n150_candidate_result& r,
	bool blocked,bool retained)
{
	if (retained || r.teardown!=0) return N150_QUARANTINED;
	if (r.startup==0 && r.elapsedUs && r.submitted==N150_EXEC_BOTH && r.verified==N150_EXEC_BOTH
		&& r.copy==N150_EXEC_JOB_VERIFIED && r.fill==N150_EXEC_JOB_VERIFIED
		&& r.copyResult==N150_EXEC_DATA_PASSED && r.fillResult==N150_EXEC_DATA_PASSED)
		return N150_HARDWARE_PASSED;
	if (blocked && !r.submitted && !r.verified) return N150_BLOCKED;
	return N150_FAILED;
}
// CopyCheck::Result is serialized as Passed..WrongDestination (0..6).
// The job verdict survives a failed final panel check, which can clear both
// end-to-end verification bits. It never precedes definite publication.
inline bool n150_valid_job_evidence(const n150_candidate_result& r,
	uint32_t bit,uint32_t status,uint32_t data)
{
	if (status>N150_EXEC_JOB_PUBLICATION_UNCERTAIN || data>6) return false;
	// Blocked through Cancelled leave Check at BadInput. Keep the zeroed
	// NOT_RUN and historical unpopulated status fields distinct.
	if (status>=1 && status<=5 && data!=1) return false;
	if (status==N150_EXEC_JOB_VERIFIED) {
		const bool invalidated=r.outcome==N150_FAILED && !r.verified
			&& r.copy==N150_EXEC_JOB_VERIFIED && r.fill==N150_EXEC_JOB_VERIFIED;
		return (r.submitted&bit) && data==N150_EXEC_DATA_PASSED
			&& ((r.verified&bit) || invalidated);
	}
	if (r.verified&bit) return false;
	if (status==N150_EXEC_JOB_MISMATCH)
		return (r.submitted&bit) && data!=N150_EXEC_DATA_PASSED;
	return true;
}

inline bool n150_valid_outcome(const n150_candidate_result& r)
{
	if (r.version!=RENKU_N150_BOOT_RESULT_VERSION || r.size!=sizeof(r) || r.reserved
		|| (r.submitted&~N150_EXEC_BOTH) || (r.verified&~r.submitted)
		|| !n150_valid_job_evidence(r,N150_EXEC_COPY,r.copy,r.copyResult)
		|| !n150_valid_job_evidence(r,N150_EXEC_FILL,r.fill,r.fillResult))
		return false;
	const bool publicationUncertain=
		r.copy==N150_EXEC_JOB_PUBLICATION_UNCERTAIN
		|| r.fill==N150_EXEC_JOB_PUBLICATION_UNCERTAIN;
	if (publicationUncertain && (r.outcome!=N150_QUARANTINED || r.submitted || r.verified))
		return false;
	switch (r.outcome) {
		case N150_NOT_RUN:
			// NOT_RUN is a zeroed, valid v2 record—not a default synthesized
			// after an unavailable or malformed ioctl.
			return !r.startup && !r.teardown && !r.copy && !r.fill
				&& !r.copyResult && !r.fillResult && !r.submitted && !r.verified
				&& !r.elapsedUs;
		case N150_RUNNING:
			return !r.submitted && !r.verified && !r.teardown;
		case N150_BLOCKED:
			return !r.submitted && !r.verified && !r.teardown;
		case N150_HARDWARE_PASSED:
			return n150_finish_outcome(r,false,false)==N150_HARDWARE_PASSED;
		case N150_FAILED:
			return n150_finish_outcome(r,false,false)==N150_FAILED;
		case N150_QUARANTINED:
			// A cleanup failure may occur after one or both operations were
			// genuinely verified. Preserve those proven bits; uncertainty is
			// separately rejected above unless definite masks are zero.
			if (r.teardown==0) return false;
			if ((r.copy==N150_EXEC_JOB_PUBLICATION_UNCERTAIN
					|| r.fill==N150_EXEC_JOB_PUBLICATION_UNCERTAIN)
				&& r.submitted)
				return false;
			return true;
		default:
			return false;
	}
}
inline const char* n150_outcome_name(uint32_t outcome)
{
	switch (outcome) {
		case N150_NOT_RUN: return "NOT_RUN";
		case N150_BLOCKED: return "BLOCKED";
		case N150_RUNNING: return "RUNNING";
		case N150_HARDWARE_PASSED: return "HARDWARE_PASSED";
		case N150_FAILED: return "FAILED";
		case N150_QUARANTINED: return "QUARANTINED";
		default: return "INVALID";
	}
}
#endif
#endif
