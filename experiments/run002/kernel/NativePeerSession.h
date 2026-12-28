// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_PEER_SESSION_H
#define RENKU_RUN002_NATIVE_PEER_SESSION_H
#include "CandidateEngineOwner.h"
#include <boot_item.h>
#ifdef N150_DESKTOP_VCS
#include "NativeVcsPark.h"
#include "NativeVcsPicture.h"
#endif

namespace n150_copy {
// One resident object. Only the publisher's serialized desktop service can
// request these fixed frames. Never accept addresses, batch data or a lease
// identity from the client. A failed return leaves the owner pinned.
class NativePeerSession {
public:
#ifdef N150_DESKTOP_VCS
	status_t video(CandidateEngineOwner& owner,uint64_t epoch,uint32_t serial) {
		if (!serial || !epoch || fVideoTried || owner.paused()) return B_NOT_ALLOWED;
		size_t bytes=0;
		const auto* item=get_boot_item(RENKU_VCS_GRANT_ITEM,&bytes);
		if (!item || bytes!=sizeof(n150_vcs_grant)) return B_NOT_SUPPORTED;
		n150_vcs_grant grant{};
		memcpy(&grant,item,sizeof(grant));
		if (grant.version!=1 || grant.size!=sizeof(grant) || !grant.claim
			|| !grant.install || !grant.bound || !grant.release) return B_BAD_DATA;
		fVideoTried=true;
		auto* page=owner.pausePeer(epoch,2);
		if (!page) return B_NOT_ALLOWED;
		auto* backing=owner.video(epoch);
		const n150_media::VcsParkLease lease{&owner,owner.peerDomain(),epoch,page,
			[](void* c,uint64_t e){ return self(c).peerHeld(e,2); },
			[](void* c,uint64_t e){ return self(c).pinPeer(e,2); },
			[](void* c,uint64_t e){ return self(c).unpinPeer(e,2); },
			[](void*) -> int64_t { return system_time(); },
			[](void*,unsigned us){ snooze(us); }};
		status_t rc=backing ? fVideo.start(*backing,lease):B_NOT_ALLOWED;
		uint32_t y=UINT32_MAX,uv=UINT32_MAX;
		if (rc==B_OK) rc=n150_media::runVcsPicture(epoch,serial,y,uv);
		const auto stopped=fVideo.stop();
		n150_media::VcsParkReturn proof{};
		const bool loaded=stopped==B_OK && fVideo.receipt(proof);
		const bool returned=stopped==B_OK && owner.resumePeer(epoch,2,loaded ? &proof:nullptr);
#ifdef __HAIKU__
		dprintf("N150_VCS_IDR rc=%ld loaded=%u y_errors=%lu uv_errors=%lu stop=%ld returned=%u\n",
			long(rc),unsigned(loaded),static_cast<unsigned long>(y),static_cast<unsigned long>(uv),
			long(stopped),unsigned(returned));
#endif
		if (!returned) return B_BUSY;
		if (rc!=B_OK) return rc;
		return loaded && !y && !uv ? B_OK:B_BAD_DATA;
	}
#endif
private:
	static CandidateEngineOwner& self(void* p) { return *static_cast<CandidateEngineOwner*>(p); }
#ifdef N150_DESKTOP_VCS
	bool fVideoTried=false;
	n150_media::NativeVcsPark fVideo;
#endif
};
}
#endif
