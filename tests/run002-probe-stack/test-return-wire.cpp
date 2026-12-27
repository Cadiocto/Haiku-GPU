// SPDX-License-Identifier: MIT
// Host-only ABI and formatting checks. The values come from the platform's
// private enums, never from a hardware mapping or a device descriptor.
#include "kernel/BcsDeviceState.h"
#include "owner/CandidateBootResult.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using O=n150_copy::BcsOriginal;
using T=n150_copy::SubmissionTrace;

static void emit(const char* sid,const T& x)
{
	char frame[256];
	const int n=snprintf(frame,sizeof frame,"n150_sid=%s n150_submission " N150_SUBMISSION_FIELDS " end\n",
		sid,N150_SUBMISSION_VALUES(x));
	assert(n>0 && size_t(n)<sizeof frame);
	fputs(frame,stdout);
}

static void checkVerdicts(n150_submission_record r)
{
	auto& job=r.ledger;
	auto& x=r.event;
	const T clean=x;
	for (unsigned matched=0;matched<=3;++matched) {
		job.copy=(matched&1) ? 8:9;
		job.copyResult=(matched&1) ? 0:6;
		job.fill=(matched&2) ? 8:9;
		job.fillResult=(matched&2) ? 0:6;
		for (unsigned reported=0;reported<=3;++reported) {
			job.verified=reported;
			job.teardown=0;
			job.outcome=N150_FAILED;
			x=clean;
			// Failure after two successful pixel checks clears both bits.
			const bool failed=matched==3 ? reported==0 : reported==matched;
			assert(n150_valid_outcome(job)==failed && n150_valid_submission(r)==failed);
			// Quarantine after return preserves each verified operation.
			job.teardown=-1;
			job.outcome=N150_QUARANTINED;
			x.fail(T::Release,T::GtFault);
			assert(n150_valid_outcome(job)==(reported==matched));
			assert(n150_valid_submission(r)==(reported==matched));
		}
		job.verified=matched;
		x=clean;
		x.fail(T::Restore,T::GtFault);
		assert(!n150_valid_submission(r));
		x.restored=3;
		assert(!n150_valid_submission(r));
		x=clean;
		x.restored=6;
		assert(!n150_valid_submission(r));
		x=clean;
		x.sqRestored=0;
		assert(!n150_valid_submission(r));
		x=clean;
		x.mode=T::LegacyExec;
		assert(!n150_valid_submission(r));
		x.mode=T::LegacyClosed1;
		assert(n150_valid_submission(r));
		job.copyResult=job.copyResult ? 0:6;
		assert(!n150_valid_outcome(job) && !n150_valid_submission(r));
	}
	x=clean;
	x.fail(T::Restore,T::GtFault);
	x.restored=3;
	job={2,sizeof(job),0,-1,N150_QUARANTINED,11,11,0,6,3,0,0,200};
	assert(n150_valid_submission(r)); // raw observations during retained cleanup
}

int main()
{
	n150_submission_record r{1,sizeof(r),{1,sizeof(r.session),{}},{},0,{}};
	for (unsigned i=0;i<16;++i) r.session.id[i]=i+1;
	char sid[33];
	n150_session_hex(r.session,sid);
	auto& x=r.event;
	const T clean{T::Execlists,0,T::None,T::Ok,4,1,1,1,1,1,7,7,0,1,1,1,1};
	const n150_candidate_result passed{2,sizeof(r.ledger),0,0,N150_HARDWARE_PASSED,8,8,0,0,3,3,0,200};
	r.ledger=passed;
	x=clean;
	x.returnFault(0);
	assert(n150_valid_outcome(r.ledger) && n150_valid_submission(r) && x.binding==1);
	checkVerdicts(r);
	for (auto phase:{O::Capture,O::Bind,O::Detach,O::Ggtt,O::Vtd,O::Resume,O::Cache,O::Free,O::Activate})
	for (auto channel:{O::Image,O::Hws,O::Csb,O::Sq,O::Engine,O::Pte,O::Root,O::Stop}) {
		O image{};
		image.reject(phase,channel);
		image.reject(O::Resume,O::Stop);
		const auto code=10*phase+channel;
		assert(image.fault==code);
		x=clean;
		x.returnFault(image.fault);
		assert(x.binding==4*code+1 && !n150_complete_submission(x) && !n150_valid_submission(r));
		r.ledger={2,sizeof(r.ledger),0,-1,N150_QUARANTINED,11,11,1,1,0,0,0,200};
		assert(n150_valid_outcome(r.ledger));
		x={T::Execlists,0,T::None,T::Ok,4,0,0,0,1,1,7,7,1,1,1,1,2};
		x.fail(T::BeforeLoad,T::Csb);
		x.returnFault(code);
		x.returnFault(0);
		x.returnFault(11);
		x.fail(T::Release,T::ReleaseFailed);
		assert(x.stage==T::BeforeLoad && x.reason==T::Csb && x.binding==4*code+2);
		assert(n150_valid_submission(r));
		x.binding=4*code+1;
		assert(!n150_valid_submission(r)); // the first rejection still needs binding=2
		x.binding=4*code+3;
		assert(!n150_valid_submission(r));
		// Maximum length non-legacy stage and reason in the 256-byte emitter.
		x.binding=4*code+2;
		x.reason=T::RestoreFailed;
		assert(n150_valid_submission(r));
		emit(sid,x);
		r.ledger=passed;
	}
	r.ledger.outcome=N150_QUARANTINED;
	r.ledger.teardown=-1;
	assert(n150_valid_outcome(r.ledger));
	for (uint32_t code:{1u,8u,10u,19u,20u,30u,49u,50u,59u,90u,99u,101u,1u<<30,UINT32_MAX}) {
		x=clean;
		x.returnFault(code);
		assert(!n150_valid_submission(r) && !n150_complete_submission(x));
		if (code<(1u<<30)) {
			x.binding=4*code+1;
			assert(!n150_valid_submission(r));
		}
	}
	// The initial observation is not a substitute for a posted
	// activation. Neither an unacknowledged switch nor revocation can
	// be decoded as a confirmed working mode.
	r.ledger={2,sizeof(r.ledger),0,-1,N150_QUARANTINED,11,11,1,1,0,0,0,200};
	for (auto reason:{T::Queue,T::RingMode,T::Binding,T::ModeChanged,T::Owner,T::Clock}) {
		x={};
		x.sampled=1;
		x.fail(T::Admission,reason);
		x.returnFault(reason==T::Binding ? 92:95);
		for (auto mode:{T::Legacy,T::LegacyIssued,T::LegacyExec,T::LegacyClosed0,T::LegacyClosed1}) {
			x.mode=mode;
			// A loss can predate the first write or interrupt reset.
			// After a store, retain custody and never claim confirmation.
			const bool before=mode==T::Legacy && reason==T::Owner;
			const bool issued=mode==T::LegacyIssued;
			assert(n150_valid_submission(r)==(before || issued));
			if (issued) {
				r.ledger.outcome=N150_FAILED;
				assert(!n150_valid_submission(r));
				r.ledger.outcome=N150_QUARANTINED;
			}
		}
	}
	// Legacy capture stops before any binding. Only the admission
	// permission check reports owner loss during adoption.
	for (auto phase:{O::Capture,O::Activate})
	for (auto channel:{O::Image,O::Hws,O::Csb,O::Sq,O::Engine,O::Pte,O::Root,O::Stop}) {
		const auto code=10*phase+channel;
		x={};
		x.mode=T::Legacy;
		x.sampled=1;
		x.fail(T::Admission,T::Engine);
		x.returnFault(code);
		const bool captured=channel==O::Hws || channel==O::Csb || channel==O::Sq || channel==O::Engine;
		assert(n150_valid_submission(r)==(captured || (phase==O::Capture && channel==O::Image)));
		x.reason=T::Owner;
		assert(n150_valid_submission(r)==(phase==O::Activate && channel==O::Engine));
		x.reason=T::Engine;
		x.sampled=0;
		assert(!n150_valid_submission(r));
		if (phase==O::Capture) {
			x={T::LegacyExec,0,T::FirstWord,T::Content,0,0,0,0,0,1,7,0,0,0,1,1,2};
			assert(n150_valid_submission(r));
			x.returnFault(code);
			assert(!n150_valid_submission(r));
		}
	}
	// A refused initial sample can still have clean teardown before DMA.
	r.ledger={2,sizeof(r.ledger),0,0,N150_BLOCKED,1,1,1,1,0,0,0,100};
	O capture{};
	capture.reject(O::Capture,O::Hws);
	x={};
	x.returnFault(capture.fault);
	assert(n150_valid_outcome(r.ledger) && n150_valid_submission(r));
	assert(!x.bindingResult() && !x.reason && !x.stage);
	emit(sid,x);
}
