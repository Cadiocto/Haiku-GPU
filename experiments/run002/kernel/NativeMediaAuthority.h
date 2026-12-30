// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_MEDIA_AUTHORITY_H
#define RENKU_RUN002_NATIVE_MEDIA_AUTHORITY_H
#include <module.h>
#include "RenderMediaFile.h"

// Optional, pinned kernel authority for the private desktop service only.
// There is no userspace setter, automatic delegation, or default allow-list.
#define RENKU_MEDIA_AUTHORITY "generic/n150_offscreen_review/media_authority/v1"
namespace n150_media {

struct MediaReference {
	uint64_t publisher;
	uint32_t profiles;
	uint32_t disablePrefetch; // Subset of approved HCP profiles.
	bool valid(uint64_t owner) const
	{
		return owner && publisher==owner && validProfiles();
	}
	bool validProfiles() const
	{
		constexpr unsigned avc=RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP;
		constexpr unsigned hcp=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10;
#ifdef N150_DESKTOP_TILE_FILE
		// Native AVP completion is not qualified for 46D4.
		constexpr unsigned tiled=MediaOffer::vp9;
#else
		constexpr unsigned tiled=0;
#endif
		return profiles && !(profiles&~(avc|hcp|tiled))
			&& (!(profiles&avc) || (profiles&avc)==avc)
			&& !(disablePrefetch&~(profiles&(hcp|tiled)));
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
	// Before offering any file. The deferred Live path can reserve DMA
	// storage before the seal without publishing profiles. Requires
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

// Kernel-owned delegation for one open file. The platform supplies its
// independent measurements. This object fixes the resulting offer before
// QUERY and never grants another team a revoked or widened permission.
// All entry points run under the display service lock.
class NativeMediaGrant {
public:
	bool issue(MediaAuthority& source,const MediaReference& reference,uint64_t publisher,
		int32_t team,uint64_t epoch,uint32_t serial)
	{
		MediaPermission p{};
		if (fSource || fWithdrawn || !reference.valid(publisher) || team<=0
			|| !epoch || !serial || !source.authorize
			|| !source.authorize(publisher,team,epoch,serial,p)
			|| p.publisher!=publisher || p.team!=team || !p.offer.valid(serial,epoch)
			|| (p.offer.profiles&~reference.profiles) || p.offer.targets!=20
			|| p.offer.width<16 || p.offer.height<16) return false;
		fSource=&source;
		fPermission=p;
		return true;
	}
	bool current(MediaAuthority& source,uint64_t publisher,int32_t team,
		uint64_t epoch,uint32_t serial,MediaPermission& out)
	{
		MediaPermission p{};
		if (fWithdrawn || fSource!=&source || team!=fPermission.team
			|| publisher!=fPermission.publisher || fPermission.offer.serial!=serial
			|| fPermission.offer.epoch!=epoch || !source.authorize
			|| !source.authorize(publisher,team,epoch,serial,p)
			|| p.publisher!=publisher || p.team!=team || !p.offer.same(fPermission.offer)) {
			fWithdrawn=true;
			return false;
		}
		out=fPermission;
		return true;
	}
private:
	const MediaAuthority* fSource=nullptr;
	MediaPermission fPermission{};
	bool fWithdrawn=false;
};
}
#endif
