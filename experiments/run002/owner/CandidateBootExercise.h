// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_BOOT_EXERCISE_H
#define RENKU_RUN002_CANDIDATE_BOOT_EXERCISE_H
#include <module.h>
#include <boot_item.h>
#include <stdint.h>
// The module loader resolves this prefix to the packaged ELF add-on.
#define RENKU_N150_BOOT_EXERCISE "generic/n150_offscreen_review/candidate_boot_exercise/v1"
#include "CandidateBootResult.h"
// The live kernel creates one immutable ID before loading any candidate.
// B_KEEP_LOADED and the locked start_once latch admit just one attempt.
inline bool n150_read_session(n150_capture_session& out)
{
	size_t size=0;
	const auto* id=static_cast<const uint8_t*>(get_boot_item(RENKU_N150_SESSION_ITEM,&size));
	if (!id || size!=sizeof(out.id)) return false;
	out.version=RENKU_N150_SESSION_VERSION;
	out.size=sizeof(out);
	for (unsigned i=0;i<size;i++) out.id[i]=id[i];
	return n150_valid_session(out);
}
using n150_session_tag=char[sizeof("n150_sid=")+32+1];
inline bool n150_session_prefix(n150_session_tag& prefix,n150_capture_session* saved=nullptr)
{
	n150_capture_session session{};
	prefix[0]=0;
	if (!n150_read_session(session)) return false;
	if (saved) *saved=session;
	constexpr char key[]="n150_sid=";
	for (unsigned i=0;i<sizeof(key)-1;i++) prefix[i]=key[i];
	n150_session_hex(session,prefix+sizeof(key)-1);
	prefix[sizeof(prefix)-2]=' ';
	prefix[sizeof(prefix)-1]=0;
	return true;
}
// An empty or malformed item is never equal, including two absent items.
inline bool n150_session_matches(const n150_session_tag& saved)
{
	n150_session_tag current;
	if (!saved[0] || !n150_session_prefix(current)) return false;
	for (unsigned i=0;i<sizeof(current);i++)
		if (current[i]!=saved[i]) return false;
	return true;
}
struct n150_candidate_boot_exercise {
	module_info info;
	status_t (*start_once)();
	status_t (*report)(n150_candidate_result*);
};
// Independent, kernel-only endpoint. No new fields on exercise v1.
#define RENKU_N150_BOOT_TRACE "generic/n150_offscreen_review/candidate_final_trace/v1"
struct n150_candidate_boot_trace {
	module_info info;
	void (*emit)();
};
extern n150_candidate_boot_trace gN150BootTrace;

// Independent read-only endpoint. Its callback may only copy the terminal
// one-shot snapshot. Exercise v1 and the delayed emitter remain unchanged.
#define RENKU_N150_BOOT_SUBMISSION "generic/n150_offscreen_review/candidate_submission/v1"
struct n150_submission_record;
struct n150_candidate_boot_submission {
	module_info info;
	status_t (*snapshot)(n150_submission_record*);
};
extern n150_candidate_boot_submission gN150BootSubmission;
#endif
