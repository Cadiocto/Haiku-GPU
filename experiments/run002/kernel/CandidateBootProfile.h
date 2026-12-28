// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_BOOT_PROFILE_H
#define RENKU_RUN002_CANDIDATE_BOOT_PROFILE_H
#include "CandidateEngineOwner.h"
// The module loader resolves this prefix to the packaged ELF add-on.
#define RENKU_N150_BOOT_PROFILE "generic/n150_offscreen_review/candidate_46d4_profile/v8"
namespace n150_copy {
bool confirmBootGrant(const PrepareDiagnostic&);
bool confirmSeriesGrant(const PrepareDiagnostic&);
struct CandidateBootProfile {
	NativeVtdPlatform vtd;
	NativeTranslatedHandoff translated;
	NativePowerOwner power;
	NativeHardwareFence hardware;
	KernelBcsContextProfile context;
	NativeCopyAuthority authority;
	DmaRange registers;
	GgttSpan allowed;
	NativeWakeProfile wake;
	// Monotonic deadline for a fixed copy/fill never exceeds hardware's
	// bounded command submission. This ABI is for kernel build profiles.
};
}
struct n150_candidate_boot_profile {
	module_info info;
	status_t (*qualified)(n150_copy::CandidateBootProfile&);
};
#endif
