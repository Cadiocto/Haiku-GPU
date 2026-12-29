// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_MEDIA_AUTHORITY_H
#define RENKU_RUN002_NATIVE_MEDIA_AUTHORITY_H
#include <module.h>
#include "RenderMediaFile.h"

// Optional, pinned kernel authority for the private desktop service only.
// There is no userspace setter, installed authority, or default allow-list.
#define RENKU_MEDIA_AUTHORITY "generic/n150_offscreen_review/media_authority/v1"
namespace n150_media {

struct MediaReference {
	uint64_t publisher;
	uint32_t profiles;
	uint32_t disablePrefetch; // Subset of approved HCP profiles.
	bool valid(uint64_t owner) const
	{
		constexpr unsigned avc=RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP;
		constexpr unsigned hcp=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10;
		return owner && publisher==owner && profiles && !(profiles&~(avc|hcp))
			&& (!(profiles&avc) || (profiles&avc)==avc)
			&& !(disablePrefetch&~(profiles&hcp));
	}
};
struct MediaPermission {
	uint64_t publisher;
	int32_t team;
	MediaOffer offer;
};
struct MediaAuthority {
	module_info info;
	uint32_t version,size;
	// Before sealing the display domain. Requires prior independent
	// physical qualification of this publisher's 46D4 stepping, VD0
	// status/STOP, MOCS3, PAT, AUX policy and output for every profile.
	// A RAM model, boot grant or successful BCS job cannot supply it.
	bool (*reference)(uint64_t publisher,MediaReference&);
	// Pure, nonblocking check, including under the final platform pin.
	// May select exactly one private family for a specific delegated fd.
	// Recheck the live publisher, epoch, team, serial and policy on each
	// call. No callback may enter the display service or the VCS lock.
	bool (*authorize)(uint64_t,int32_t,uint64_t,uint32_t,MediaPermission&);
	// Atomically confirm the exact immutable offer and profile. Freeze
	// their authorization through this protected interval, including LOAD.
	// Retirement after revocation still uses the retained hardware pins
	// and cannot submit. unpin consumes the reference even on failure.
	bool (*pin)(const MediaPermission&,uint32_t profile);
	bool (*unpin)(const MediaPermission&,uint32_t profile);
};
}
#endif
