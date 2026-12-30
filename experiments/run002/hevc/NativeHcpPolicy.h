// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_HCP_POLICY_H
#define RENKU_RUN002_NATIVE_HCP_POLICY_H
#include "../EngineTopology46d4.h"
#include "../kernel/NativeVcsPark.h"
namespace n150_media {

// Eligibility for one retained single-pipe, uncompressed HCP turn. This
// is *not* a qualification of the resulting image or permission to offer
// a file. The owner must acquire VD0 separately through pausePeer, which
// samples global MOCS3, L3, PAT and AUX twice. resumePeer repeats them.
// Intel 24.4.4 ADL-N uses WaDummyReference. Wa_14012254246 belongs to
// PVC, see tests/run002-hevc/adln-wa.py. No override or user setting.
struct NativeHcpPolicy {
	static bool mode(uint32_t profile,bool disablePrefetch)
	{
		return !disablePrefetch && (profile==RENKU_HEVC_MAIN || profile==RENKU_HEVC_MAIN10
			|| profile==RENKU_VP9_0 || profile==RENKU_VP9_2);
	}
	template<class Owner>
	static bool eligible(Owner& owner,uint64_t epoch,uint32_t profile,bool disablePrefetch)
	{
		if (!epoch || owner.paused() || !mode(profile,disablePrefetch)) return false;
		uint32_t pci=0,subsystem=0,revision=UINT32_MAX;
		n150_copy::Topology46d4 info{};
		return owner.renderIdentity(epoch,pci,subsystem,revision)
			&& pci==0x46d48086 && subsystem==0x80391e50 && !revision
			&& owner.topology(info) && info.epoch==epoch && info.vcsPresent(0)
			&& !(info.vcsPhysical&~0x05u) && !(info.vecsPhysical&~0x01u) && !owner.paused();
	}
	// Recheck under the service lock, including the final LOAD pin.
	template<class Owner>
	static bool retained(Owner& owner,uint64_t epoch,uint32_t profile,bool disablePrefetch)
	{
		if (!epoch || !mode(profile,disablePrefetch) || !owner.peerHeld(epoch,2)) return false;
		const auto* b=owner.video(epoch);
		return b && b->hcpPolicy(owner.peerDomain(),epoch) && owner.peerHeld(epoch,2);
	}
};
}
#endif
