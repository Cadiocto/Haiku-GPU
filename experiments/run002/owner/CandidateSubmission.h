// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_SUBMISSION_H
#define RENKU_RUN002_CANDIDATE_SUBMISSION_H

#include <stdint.h>

namespace n150_copy {
// Immutable once the one-shot ledger is sealed. No addresses, descriptor
// contents, PTE values or ownership tokens. These observations confer no
// permission to submit, retry, detach, or release a quarantined resource.
struct SubmissionTrace {
	// V1 wire extension, fail closed in old readers. The four new
	// tags encode (entry, working mode, final disposition, final CTL).
	enum Mode : uint32_t { Unknown, Legacy, Execlists, LegacyIssued,
		LegacyExec, LegacyClosed0, LegacyClosed1 };
	bool closedLegacy() const { return mode==LegacyClosed0 || mode==LegacyClosed1; }
	bool executingMode() const { return mode==Execlists || mode==LegacyExec || closedLegacy(); }
	enum Stage : uint32_t {
		None, Admission, FirstWord, Descriptor, BeforeLoad, Load, Posting,
		Retirement, Park, Detach, Restore, Release
	};
	enum Reason : uint32_t {
		Ok, LegacyUnsupported, Owner, Clock, RingValid, RingStart, RingHead,
		RingTail, RingControl, RingMode, Hwsp, Csb, Queue, Active, Unreadable,
		Eir, Esr, ModeChanged, IdleLost, Stopped, Pte, Binding, Engine,
		NoReceipt, RetireFailed, ParkFailed, DetachFailed, RestoreFailed,
		ReleaseFailed, SqBusy, SqChanged, Content, RingEndpoint, GtFault
	};
	uint32_t mode=Unknown, initialStop=0, stage=None, reason=Ok;
	uint32_t words=0, attempted=0, confirmed=0, retired=0;
	uint32_t stop=0, idle=0, installed=0, restored=0;
	uint32_t cancelled=0, sqRestored=0, sampled=0;
	uint32_t ring=0, binding=0; // ring and low two binding bits: 0 unchecked, 1 passed, 2 rejected
	// The first return fault (10 * BcsOriginal::Phase + Fault) is
	// independent of stage/reason. Old readers reject any extended value.
	uint32_t bindingResult() const { return binding&3u; }
	uint32_t returnCode() const { return binding>>2; }
	static bool validReturnCode(uint32_t code) {
		return !code || (code/10>=1 && code/10<=9 && code%10>=1 && code%10<=8);
	}
	void returnFault(uint32_t code) {
		// Reserve 1 as invalid. Even oversized inputs must not wrap to a pass.
		if (!returnCode()) binding|=(validReturnCode(code) ? code:1u)<<2;
	}
	bool fail(Stage where,Reason why) {
		if (!reason && why!=Ok) {
			stage=where;
			reason=why;
		}
		return false;
	}
};
static_assert(sizeof(SubmissionTrace)==68);

inline const char* submissionModeName(uint32_t mode)
{
	static const char* const names[]={"unknown","legacy","execlists",
		"leg_init","leg_exec","leg_ok0","leg_ok1"};
	static_assert(sizeof(names)/sizeof(*names)==SubmissionTrace::LegacyClosed1+1);
	return mode<=SubmissionTrace::LegacyClosed1 ? names[mode] : "invalid";
}
inline const char* submissionStageName(uint32_t stage)
{
	static const char* const names[]={"none","admission","first_word","descriptor",
		"before_load","load","posting","retirement","park","detach","restore","release"};
	static_assert(sizeof(names)/sizeof(*names)==SubmissionTrace::Release+1);
	return stage<=SubmissionTrace::Release ? names[stage] : "invalid";
}
inline const char* submissionReasonName(uint32_t reason)
{
	static const char* const names[]={"none","legacy_unsupported","owner","clock",
		"ring_valid","ring_start","ring_head","ring_tail","ring_control","ring_mode",
		"hwsp","csb","queue","active","unreadable","eir","esr","mode_changed",
		"idle_lost","stopped","pte","binding","engine","no_receipt","retire_failed",
		"park_failed","detach_failed","restore_failed","release_failed","sq_busy",
		"sq_changed","content","ring_endpoint","gt_fault"};
	static_assert(sizeof(names)/sizeof(*names)==SubmissionTrace::GtFault+1);
	return reason<=SubmissionTrace::GtFault ? names[reason] : "invalid";
}
inline const char* submissionReturnPhase(uint32_t code)
{
	static const char* const names[]={"",".capture",".bind",".detach",".ggtt",".vtd",
		".resume",".cache",".free",".activate"};
	return SubmissionTrace::validReturnCode(code) ? names[code/10] : ".invalid";
}
inline const char* submissionReturnFault(uint32_t code)
{
	static const char* const names[]={"",".image",".hws",".csb",".sq",".engine",".pte",".root",".stop"};
	return SubmissionTrace::validReturnCode(code) ? names[code%10] : "";
}

// A single canonical payload for the CLI and the kernel. A complete valid
// framed record (including SID and newline) fits in a 256 byte log line.
#define N150_SUBMISSION_FIELDS "mode=%s init_stop=%u stage=%s reason=%s words=%u " \
	"attempt=%u posted=%u retired=%u sampled=%u stop=%u idle=%u pte=%u/%u " \
	"cancel=%u sq_restored=%u ring=%u binding=%u%s%s"
#define N150_SUBMISSION_VALUES(x) n150_copy::submissionModeName((x).mode), \
	unsigned((x).initialStop),n150_copy::submissionStageName((x).stage), \
	n150_copy::submissionReasonName((x).reason),unsigned((x).words), \
	unsigned((x).attempted),unsigned((x).confirmed),unsigned((x).retired), \
	unsigned((x).sampled),unsigned((x).stop),unsigned((x).idle), \
	unsigned((x).installed),unsigned((x).restored),unsigned((x).cancelled), \
	unsigned((x).sqRestored),unsigned((x).ring),unsigned((x).bindingResult()), \
	n150_copy::submissionReturnPhase((x).returnCode()),n150_copy::submissionReturnFault((x).returnCode())
}
#endif
