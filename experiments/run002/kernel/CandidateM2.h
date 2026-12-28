// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_M2_H
#define RENKU_RUN002_CANDIDATE_M2_H
#include "CandidateBootResult.h"

// This supplemental copy-only ABI contains no surface, address or executable
// packet. Fixed order: Fill A with X, Copy A to B, Fill A with Y. Times are
// monotonic microseconds. A missing measurement on a failure is zero.
#define RENKU_N150_READ_M2 UINT32_C(0x4e31350a)
struct n150_m2_job {
	uint32_t status,tag;
	uint64_t start,prepare,submit,visible,descriptor,load,poll,proof,readback,returned;
};

struct n150_m2_data {
	uint32_t attempted,submitted,proved,verified,pixels,reserved;
	n150_m2_job jobs[3];
};

struct n150_m2_record {
	uint32_t version,size;
	n150_capture_session session;
	n150_m2_data data;
	n150_candidate_result ledger;
};
static_assert(sizeof(n150_m2_job)==88);
static_assert(sizeof(n150_m2_record)==376);

// Only the selected, serialized exercise may mutate this state. Seal once,
// after the terminal screen, ownership and teardown decisions.
extern n150_m2_data gN150M2;
void n150_seal_m2(const n150_capture_session&,const n150_candidate_result&);

inline bool n150_complete_m2(const n150_m2_data& d)
{
	if (d.attempted!=3 || d.submitted!=3 || d.proved!=3 || d.verified!=3
		|| d.pixels!=3 || d.reserved) return false;
	uint64_t floor=1;
	for (unsigned i=0;i<3;i++) {
		const auto& j=d.jobs[i];
		if (j.status!=N150_EXEC_JOB_VERIFIED || !j.tag || j.tag>2046
			|| (i && j.tag<=d.jobs[i-1].tag)
			|| j.start<floor || j.prepare<j.start || j.submit<j.prepare
			|| j.visible<j.submit || j.descriptor<j.visible || j.load<j.descriptor
			|| j.poll<j.load || j.proof<j.poll || j.proof<=j.submit
			|| j.proof-j.submit>=90000 || j.readback<j.proof
			|| j.returned<j.readback || j.returned>INT64_MAX) return false;
		floor=j.returned;
	}
	return true;
}

inline bool n150_valid_m2(const n150_m2_record& r)
{
	const auto& d=r.data;
	if (r.version!=1 || r.size!=sizeof(r) || !n150_valid_session(r.session)
		|| !n150_valid_outcome(r.ledger) || r.ledger.outcome==N150_RUNNING
		|| r.ledger.outcome==N150_NOT_RUN || d.attempted>3 || d.submitted>d.attempted
		|| d.proved>d.submitted || d.verified>d.proved || d.pixels>3
		|| d.reserved) return false;
	for (const auto& j:d.jobs)
		if (j.tag>2046 || j.status>N150_EXEC_JOB_PUBLICATION_UNCERTAIN) return false;
	// Incomplete attempts remain inspectable on negative outcomes. A clean
	// ledger without three complete, ordered receipts cannot qualify M2.
	return r.ledger.outcome!=N150_HARDWARE_PASSED || n150_complete_m2(d);
}
#endif
