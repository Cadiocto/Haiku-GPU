// SPDX-License-Identifier: MIT
#ifndef N150_PLATFORM_EVIDENCE_H
#define N150_PLATFORM_EVIDENCE_H
#include <stdint.h>
#define RENKU_N150_READ_PLATFORM UINT32_C(0x4e313503)
#define N150_CANDIDATE_BOOT_ITEM "renku/n150/live-boot/v1"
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
// No PA, IOVA, table bytes, register windows or user-provided qualification.
struct n150_platform_status {
	uint64_t cap,ecap;
	uint32_t version,modules,phase,engines;
	uint32_t priorAw,selectedAw,formatKnown,picture;
	uint32_t parked,restored,liveBoot,failedEngine;
};
static_assert(sizeof(n150_platform_status)==64);
#endif
