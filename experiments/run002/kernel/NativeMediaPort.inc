// SPDX-License-Identifier: MIT
// Included once in the service's anonymous namespace. The fd mutex is
// outermost, followed by sLock, then the AVC module lock. No user copy
// or bitstream parsing under sLock. The media authority owns no hardware.
using MediaDesktop=n150_media::NativeMediaDesktop;
using MediaPermission=n150_media::MediaPermission;
using MediaOffer=n150_media::MediaOffer;
struct DesktopMedia {
	n150_media::MediaAuthority* authority=nullptr;
	const char* authorityName=nullptr;
	n150_media::MediaReference reference{};
	n150_vcs_grant gate{};
	MediaPermission permission{};
	uint32_t profile=0;
	uint64_t sequence=0;
#ifdef N150_DESKTOP_LIVE_PORTS
	n150_media::NativeMediaIssuer* issuer=nullptr;
	n150_media::VcsContinuation continuation;
	n150_media::NativeHcpQualification qualification;
	uint32_t avcWorker=0;
	unsigned avcPasses=0;
#ifdef N150_DESKTOP_TILE_FILE
	n150_media::NativeVp9Qualification vp9;
	uint32_t hevcWorker=0;
	unsigned hevcPasses=0;
#endif
	uint32_t delegated=0;
	uint64_t before=0;
	bool boardHeld=false,returned=false;
#endif
	bool module=false,claimed=false,spent=false;
	bool entered=false,recovery=false,pinned=false,uncertain=false;
};
DesktopMedia sMedia;

bool mediaGate(n150_vcs_grant& g)
{
	size_t bytes=0;
	const auto* item=get_boot_item(RENKU_VCS_GRANT_ITEM,&bytes);
	if (!item || bytes!=sizeof(g)) return false;
	memcpy(&g,item,sizeof(g));
	return g.version==1 && g.size==sizeof(g) && g.claim && g.install && g.bound && g.release;
}

// A request cannot delegate the publisher or outlive the VD0 owner.
bool mediaOwner(team_id team,uint64_t epoch,uint32_t serial)
{
	const auto& r=sMedia;
	if (!r.module || !r.authority || r.uncertain || team<=0 || team==sTeam
		|| sTeam<=0 || team!=team_get_current_team_id() || sPhase!=Phase::Online
		|| !epoch || epoch!=sEpoch || !serial || !sPublisher || !live()
		|| (r.spent && !r.claimed)) return false;
	if (r.claimed && (r.permission.team!=team || r.permission.offer.serial!=serial)) return false;
	Topology46d4 topology{};
	return sOwner->topology(topology) && topology.epoch==epoch && topology.vcsPresent(0);
}
#ifdef N150_DESKTOP_LIVE_PORTS
// Only after the explicit manual probe. The actual owner checks paired
// MOCS3/L3/PAT and VD0 AUX samples on both pause and return. Every IDR/P/P
// frame uses a fresh root, CSB and MFX status, stamp, eviction, and a
// complete Y+UV comparison. This measures AVC only.
[[maybe_unused]] status_t stageAvcProbe(BoardRegistration& board,NativePeerSession& peer,
	uint32_t pci,uint32_t subsystem,uint32_t revision)
{
	auto& r=sMedia;
	Topology46d4 topology{};
	n150_vcs_grant gate{};
	if (sPhase!=Phase::Online || !sPublisher || !sEpoch || !sOwner || sOwner->paused()
		|| r.module || r.claimed || r.uncertain || !validBoard(&board) || !mediaGate(gate)
		|| !live() || !sOwner->topology(topology) || topology.epoch!=sEpoch || !topology.vcsPresent(0)
		|| !peer.verifiedVideo(*sOwner,sEpoch,r.continuation,gate)
		|| pci!=0x46d48086 || subsystem!=0x80391e50 || revision) return B_NOT_ALLOWED;
	constexpr uint32_t avc=RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP;
	const n150_media::NativeMediaIssuer::Results sample{
		pci,subsystem,revision,avc,avc,avc,avc,avc,avc};
	if (!board.stageMedia(avc,0,sample)) return B_BAD_DATA;
	r.sequence=r.continuation.last();
	return B_OK;
}

#include "NativeVcsSelection.h"
bool hcpSource(uint32_t serial,uint64_t completed,bool vp9)
{
	const auto& r=sMedia;
	const auto* c=lookup(serial);
	n150_vcs_grant gate{};
	if (vp9) {
#ifdef N150_DESKTOP_TILE_FILE
		if (r.qualification.blocked() || r.qualification.last()!=25 || r.hevcPasses!=2
			|| !r.hevcWorker || r.hevcWorker!=r.permission.offer.serial
			|| r.reference.profiles!=(NativeVcsSelection::avc|NativeVcsSelection::hevc)) return false;
#else
		return false;
#endif
	} else if (r.reference.profiles!=NativeVcsSelection::avc || r.avcPasses!=2
		|| !r.avcWorker || r.avcWorker!=r.permission.offer.serial) return false;
	return serial && c && c->frames && !c->delegated && c->team==sTeam && c->completed==completed
		&& sMeasure.file()==serial && (sMeasure.ready()&LiveQualification::Video)
		&& !sQuarantined && sOwner && !sOwner->paused() && online()
		&& r.module && r.issuer && r.issuer->owns(r.reference) && r.issuer->drained()
		&& !r.reference.disablePrefetch && !r.delegated && !r.spent && !r.claimed
		&& !r.entered && !r.pinned && !r.uncertain
		&& r.continuation.ready(sEpoch) && r.continuation.last()==r.sequence
		&& mediaGate(gate) && !memcmp(&gate,&r.gate,sizeof(gate));
}
[[maybe_unused]] status_t measureHcp(uint32_t serial,uint64_t completed,uint32_t profile)
{
	auto& r=sMedia;
	const bool vp9=profile==RENKU_VP9_0 || profile==RENKU_VP9_2;
	if (!hcpSource(serial,completed,vp9)) return B_NOT_ALLOWED;
	const auto run=[&](auto& test) {
		const auto rc=test.run(*sOwner,r.continuation,sPublisher,sEpoch,serial,
			completed,profile,[](void*) -> int64_t { return system_time(); },
			[](void*,unsigned us){ snooze(us); });
		if (test.uncertain() || sOwner->paused()) {
			sQuarantined=r.uncertain=true;
			return status_t(B_BUSY);
		}
		if (rc==B_OK) r.sequence=test.last();
#ifdef __HAIKU__
		// Observation only. Neither re-run a probe nor change delegation,
		// profiles, or the state of a partially qualified pair.
		if (test.coldRefusal(*sOwner,sEpoch,rc,profile,r.sequence)
			&& !r.qualification.blocked()
#ifdef N150_DESKTOP_TILE_FILE
			&& !r.vp9.blocked()
#endif
			&& r.profile==(vp9 ? RENKU_HEVC_MAIN10:RENKU_AVC_HIGH_IP)
			&& hcpSource(serial,completed,vp9)) {
			dprintf("N150_HCP_AVC_READY gen=%llu client=%lu profile=%lu file=%llu last=%llu profiles=%lu completed_before=%llu\n",
				(unsigned long long)sEpoch,(unsigned long)serial,(unsigned long)profile,
				(unsigned long long)r.permission.offer.serial,(unsigned long long)r.sequence,
				(unsigned long)r.reference.profiles,(unsigned long long)completed);
		}
#endif
		return rc;
	};
#ifdef N150_DESKTOP_TILE_FILE
	if (vp9) return run(r.vp9);
#endif
	return run(r.qualification);
}
[[maybe_unused]] bool resumeHcp(uint32_t serial,uint64_t completed)
{
	auto& r=sMedia;
	const auto resume=[&](auto& test,bool vp9) {
		if (!hcpSource(serial,completed,vp9)
			|| !test.resume(*sOwner,r.continuation,sPublisher,sEpoch,serial,completed)
			|| (test.current()==RENKU_HEVC_MAIN10 && !r.issuer->publishHcp(r.reference,
				r.qualification,r.continuation,sEpoch,serial,r.avcWorker))
#ifdef N150_DESKTOP_TILE_FILE
			|| (test.current()==RENKU_VP9_2 && !r.issuer->publishVp9(r.reference,
				r.vp9,r.qualification,r.continuation,sEpoch,serial,r.hevcWorker))
#endif
			) {
			test.invalidate();
			return false;
		}
#ifdef __HAIKU__
		dprintf("N150_HCP_RESUME gen=%llu client=%lu profile=%lu completed=%llu profiles=%lu\n",
			(unsigned long long)sEpoch,(unsigned long)serial,(unsigned long)test.current(),
			(unsigned long long)completed,(unsigned long)r.reference.profiles);
#endif
		return true;
	};
#ifdef N150_DESKTOP_TILE_FILE
	if (r.vp9.pending()) return !r.qualification.pending() && resume(r.vp9,true);
#endif
	return !r.qualification.pending() || resume(r.qualification,false);
}
// Called only after the service has verified the identity of this worker.
// No authorization is inferred from the open syscall or a codec request.
[[maybe_unused]] void delegateMedia(team_id team,uint32_t serial)
{
	auto& r=sMedia;
	if (!r.issuer || !r.issuer->owns(r.reference) || r.delegated || r.spent || r.claimed
#ifdef N150_DESKTOP_TILE_FILE
		|| r.vp9.blocked()
#endif
		|| r.entered || r.pinned || r.qualification.blocked() || !r.continuation.ready(sEpoch)
		|| r.continuation.last()!=r.sequence
		|| !serial || serial!=sNext+1 || !mediaOwner(team,sEpoch,serial)) return;
	auto profiles=r.reference.profiles;
	if (profiles!=NativeVcsSelection::avc) {
#ifdef __HAIKU__
		team_info info{};
		if (get_team_info(team,&info)!=B_OK || info.team!=team || info.start_time<=0) return;
		profiles=NativeVcsSelection::choose(profiles,info.args);
#else
		return;
#endif
	}
	const bool hevc=profiles&NativeVcsSelection::hevc;
	if (profiles && r.issuer->delegate(sPublisher,team,sEpoch,serial,profiles,
		hevc ? 3840:1920,hevc ? 2160:1088)) r.delegated=serial;
}
[[maybe_unused]] void detachMedia(uint32_t serial)
{
	auto& r=sMedia;
	if (!r.issuer || !serial || r.delegated!=serial || lookup(serial)) return;
	if (r.entered || r.pinned || r.claimed || !r.issuer->revoke(serial) || !r.issuer->drained()) {
		r.uncertain=true;
		return;
	}
	r.delegated=0;
	if (r.returned && !r.uncertain && r.continuation.ready(sEpoch)) r.spent=false;
	r.returned=false;
}
#endif
bool mediaPermission(team_id team,uint64_t epoch,uint32_t serial,MediaPermission& p)
{
	auto* c=lookup(serial);
	return c && c->delegated && c->team==team && (c->permits&kVideoRole)
		&& mediaOwner(team,epoch,serial)
		&& c->video.current(*sMedia.authority,sPublisher,team,epoch,serial,p)
		&& (!sMedia.claimed || p.offer.same(sMedia.permission.offer));
}
bool allowMedia(team_id team,uint64_t epoch,uint32_t serial)
{
	MediaPermission p{};
	return mediaPermission(team,epoch,serial,p);
}
bool mediaFile(uint32_t serial,uint64_t epoch,MediaPermission& p)
{
	const auto* c=lookup(serial);
	return c && c->delegated && c->role==kVideoRole && (c->permits&kVideoRole)
		&& mediaPermission(c->team,epoch,serial,p);
}
bool describeMedia(void* cookie,uint32_t serial,uint64_t epoch,MediaOffer& out)
{
	SessionGuard guard;
	MediaPermission p{};
	if (cookie!=&sMedia || !mediaFile(serial,epoch,p)) return false;
	out=p.offer;
	return true;
}

// The only recovery entry points are unbind and close. A dead worker must
// never prevent STOP or leave its display peer permanently paused.
bool mediaHeld(void* cookie,uint64_t epoch)
{
	auto& r=sMedia;
	MediaPermission current{};
#ifdef N150_DESKTOP_LIVE_PORTS
	if (r.issuer && !r.recovery && r.claimed && r.entered
		&& r.permission.offer.caps.codecs!=RENKU_N150_CODEC_AVC_IP_ONLY
		&& (!sOwner || !n150_media::NativeHcpPolicy::retained(*sOwner,epoch,r.profile,
			bool(r.reference.disablePrefetch&r.profile)))) return false;
#endif
	return cookie==&r && r.claimed && r.entered && !r.uncertain
		&& sOwner && epoch && epoch==sEpoch && epoch==r.permission.offer.epoch
		&& sOwner->peerHeld(epoch,2)
		&& (r.recovery || mediaFile(r.permission.offer.serial,epoch,current));
}
bool pinMedia(void* cookie,uint64_t epoch)
{
	auto& r=sMedia;
	if (r.pinned || !mediaHeld(cookie,epoch) || !sOwner->pinPeer(epoch,2)) return false;
	if (!r.recovery && !r.authority->pin(r.permission,r.profile)) {
		if (!sOwner->unpinPeer(epoch,2)) r.uncertain=true;
		return false;
	}
	r.pinned=true;
	return true;
}
bool unpinMedia(void* cookie,uint64_t epoch)
{
	auto& r=sMedia;
	if (cookie!=&r || !r.entered || !r.pinned || epoch!=r.permission.offer.epoch) return false;
	r.pinned=false;
	const bool ok=r.recovery || r.authority->unpin(r.permission,r.profile);
	if (!sOwner->unpinPeer(epoch,2) || !ok) r.uncertain=true;
	return !r.uncertain;
}
bool mediaHcp(void* cookie,uint64_t epoch,uint32_t profile,bool disablePrefetch)
{
	const auto& r=sMedia;
	return profile==r.profile && r.permission.offer.hcp()
		&& disablePrefetch==bool(r.reference.disablePrefetch&profile) && mediaHeld(cookie,epoch);
}
status_t claimMedia(void* cookie,const MediaOffer& offer,uint32_t profile,MediaDesktop::Claim& out)
{
	SessionGuard guard;
	auto& r=sMedia;
	MediaPermission p{};
	n150_vcs_grant gate{};
	if (closing() || cookie!=&r || r.spent || r.claimed || out.ticket || !profile || (profile&(profile-1))
		|| !(offer.profiles&profile) || !mediaFile(offer.serial,offer.epoch,p)
		|| !p.offer.same(offer) || !mediaGate(gate) || memcmp(&gate,&r.gate,sizeof(gate)))
		return B_NOT_ALLOWED;
	if (sOwner->paused()) return B_BUSY;
#ifdef N150_DESKTOP_LIVE_PORTS
	if (r.issuer && offer.caps.codecs!=RENKU_N150_CODEC_AVC_IP_ONLY
		&& !n150_media::NativeHcpPolicy::eligible(*sOwner,offer.epoch,profile,
			bool(r.reference.disablePrefetch&profile))) return B_NOT_ALLOWED;
#endif
	auto* page=sOwner->pausePeer(offer.epoch,2);
	if (!page && !sOwner->paused()) return B_NOT_ALLOWED;
	// Even a partial pause may have taken a domain pin. Keep the ticket
	// until the real owner confirms return. A fresh private binding
	// needs the previous verified STOP and a new authorization.
	r.spent=r.claimed=true;
#ifdef N150_DESKTOP_LIVE_PORTS
	r.before=r.sequence;
#endif
	r.permission=p;
	r.profile=profile;
	out.ticket=&r;
	if (!page || !(out.backing=sOwner->video(offer.epoch))
#ifdef N150_DESKTOP_TILE_FILE
		|| (offer.tiles() && !out.backing->hasHcpPool())
#endif
		|| !out.backing->hasPredictionPool() || (offer.hcp() && !out.backing->hasHcpPool()))
		return B_NOT_ALLOWED;
	out.lease={&r,sOwner->peerDomain(),offer.epoch,page,mediaHeld,pinMedia,unpinMedia,
		[](void*) -> int64_t { return system_time(); },[](void*,unsigned us){ snooze(us); },true};
#ifdef N150_DESKTOP_TILE_FILE
	if (offer.tiles()) out.disablePrefetch=bool(r.reference.disablePrefetch&profile);
#endif
#ifdef N150_DESKTOP_LIVE_PORTS
	if (r.issuer && r.delegated==offer.serial) out.lease.continuation=&r.continuation;
#endif
	if (offer.hcp()) out.hcp={&r,mediaHcp,bool(r.reference.disablePrefetch&profile)};
	return B_OK;
}
bool enterMedia(void* cookie,bool recovery)
{
	mutex_lock(&sLock);
	auto& r=sMedia;
	if (cookie==&r && r.claimed && !r.entered && !r.uncertain && sOwner
		&& sEpoch && r.permission.offer.epoch==sEpoch && r.permission.publisher==sPublisher) {
		r.entered=true;
		r.recovery=recovery;
		if (recovery || (!closing() && mediaHeld(cookie,sEpoch))) return true;
		r.entered=false;
	}
	mutex_unlock(&sLock);
	return false;
}
void leaveMedia(void* cookie)
{
	auto& r=sMedia;
	if (cookie!=&r || !r.entered || r.pinned) r.uncertain=true;
	r.entered=r.recovery=false;
	mutex_unlock(&sLock);
}
uint64_t nextMedia(void* cookie)
{
	auto& r=sMedia;
	bool queued=r.permission.offer.hcp();
#ifdef N150_DESKTOP_TILE_FILE
	queued=queued || r.permission.offer.tiles();
#endif
	return !r.recovery && queued && r.sequence<n150_media::VcsTag::lastSerial && mediaHeld(cookie,sEpoch)
		? ++r.sequence:0;
}
// HCP/tiles consume a service sequence at SUBMIT. AVC numbers are
// generated by NativeVcsEngine instead, monotonically after the bootstrap.
bool mediaStopInRange(const DesktopMedia& r,const n150_media::VcsParkReturn& proof)
{
	if (!proof.valid(sEpoch)) return false;
#ifdef N150_DESKTOP_LIVE_PORTS
	if (r.issuer) {
		const auto& o=r.permission.offer;
		if (!r.delegated || !o.valid(r.delegated,sEpoch) || proof.serial<=r.before
			|| !proof.sequential() || !(r.profile&o.profiles) || (r.profile&(r.profile-1))
			|| (o.profiles&~r.reference.profiles)) return false;
		if (o.caps.codecs==RENKU_N150_CODEC_AVC_IP_ONLY) return r.sequence==r.before;
		// A refused next submission may still owe BCS the previous real
		// STOP. It cannot confer permission to run a successor.
		bool queued=o.hcp();
#ifdef N150_DESKTOP_TILE_FILE
		queued=queued || (o.tiles() && o.caps.codecs==RENKU_N150_CODEC_VP9);
#endif
		return queued && proof.serial<=r.sequence;
	}
#endif
	return !(r.permission.offer.hcp() || r.sequence) || proof.serial<=r.sequence;
}
status_t giveMedia(void* cookie,const n150_media::VcsParkReturn* proof)
{
	SessionGuard guard;
	auto& r=sMedia;
	if (cookie!=&r || !r.claimed || r.entered || r.pinned || r.uncertain || !sOwner
		|| r.permission.publisher!=sPublisher || r.permission.offer.epoch!=sEpoch
		|| (proof && !mediaStopInRange(r,*proof))) return B_BUSY;
	if (!sOwner->resumePeer(sEpoch,2,proof)) return B_BUSY;
#ifdef N150_DESKTOP_LIVE_PORTS
	if (r.issuer && r.delegated==r.permission.offer.serial && proof) {
		// A stale, incomplete or failed continuation remains spent.
		if ((r.sequence==r.before || proof->serial==r.sequence)
			&& r.continuation.returned(*proof)) {
			if (r.profile==RENKU_AVC_HIGH_IP && r.avcPasses<2
				&& r.before==3+8*r.avcPasses && proof->serial==r.before+8
				&& r.delegated>r.avcWorker) {
				r.avcWorker=r.delegated;
				++r.avcPasses;
			}
#ifdef N150_DESKTOP_TILE_FILE
			if (r.hevcPasses<2 && r.profile==(r.hevcPasses ? RENKU_HEVC_MAIN10:RENKU_HEVC_MAIN)
				&& r.permission.offer.profiles==NativeVcsSelection::hevc
				&& r.before==25+8*r.hevcPasses && proof->serial==r.before+8
				&& r.delegated>r.avcWorker && r.delegated>r.hevcWorker) {
				r.hevcWorker=r.delegated;
				++r.hevcPasses;
			}
#endif
			r.sequence=proof->serial;
			r.returned=true;
		}
	}
#endif
#ifdef __HAIKU__
	dprintf("N150_MEDIA_RETURN gen=%llu profile=%lu team=%ld file=%llu last=%llu stop=%llu returned=1\n",
		(unsigned long long)sEpoch,(unsigned long)r.profile,long(r.permission.team),
		(unsigned long long)r.permission.offer.serial,
		(unsigned long long)r.sequence,(unsigned long long)(proof ? proof->serial:0));
#endif
	r.claimed=false;
	return B_OK;
}
MediaDesktop::Policy sMediaPolicy{&sMedia,describeMedia,claimMedia,enterMedia,leaveMedia,nextMedia,giveMedia};
constexpr auto sMediaProvider=MediaDesktop::provider(sMediaPolicy);

// Registration and release run under sLock. A reserved pool alone
// never grants a private file role or codec capability.
#ifdef N150_DESKTOP_LIVE_PORTS
const n150_media::MediaFileProvider* sPublishedMedia=nullptr;
#else
auto& sPublishedMedia=gN150RenderService.media;
#endif
status_t reserveMedia()
{
	auto& r=sMedia;
	bool starting=sPhase==Phase::Starting;
#ifdef N150_DESKTOP_LIVE_PORTS
	starting=starting || (sPhase==Phase::Online && r.continuation.ready(sEpoch)
		&& sOwner && !sOwner->paused() && live());
#endif
	if (!sPublisher || !starting || r.module || sPublishedMedia
		|| gN150RenderService.allowVideoClient) return B_NOT_ALLOWED;
	auto rc=acquireAuthority(RENKU_MEDIA_AUTHORITY,RENKU_BOARD_MEDIA,r.authorityName,r.authority);
	if (rc==B_ENTRY_NOT_FOUND) {
#ifdef __HAIKU__
		if (sPhase==Phase::Starting) dprintf("N150_MEDIA authority=absent delegated=0 profiles=0\n");
#endif
		return B_OK;
	}
	if (rc!=B_OK) return rc;
	r.module=true;
	const auto* a=r.authority;
	if (!a || !a->info.name || strcmp(a->info.name,r.authorityName)
		|| a->version!=1 || a->size!=sizeof(*a) || !a->reference || !a->authorize
		|| !a->pin || !a->unpin || !a->reference(sPublisher,r.reference)
		|| !r.reference.valid(sPublisher) || !mediaGate(r.gate)) return B_NOT_ALLOWED;
#ifdef N150_DESKTOP_LIVE_PORTS
	if (!strcmp(r.authorityName,RENKU_BOARD_MEDIA)) {
		module_info* info=nullptr;
		rc=get_module(RENKU_BOARD_QUALIFICATION,&info);
		if (rc!=B_OK) return rc;
		r.boardHeld=true;
		auto* board=reinterpret_cast<BoardRegistration*>(info);
		if (!validBoard(board) || !(r.issuer=board->media(sPublisher))
			|| !r.issuer->owns(r.reference)) return B_BAD_DATA;
	}
#endif
	// Role callbacks run under sLock. The fd layer only samples the
	// availability bit outside that lock, never invoking this pointer.
	__atomic_store_n(&gN150RenderService.allowVideoClient,&allowMedia,__ATOMIC_RELEASE);
	sPublishedMedia=&sMediaProvider;
#ifdef __HAIKU__
	if (sPhase==Phase::Starting) dprintf("N150_MEDIA authority=ready reference_profiles=%lu delegated=0\n",
		static_cast<unsigned long>(r.reference.profiles));
#endif
	return B_OK;
}
bool releaseMedia()
{
	auto& r=sMedia;
	if (!r.module) return true;
	if (r.claimed || r.entered || r.pinned || r.uncertain) return false;
#ifdef N150_DESKTOP_LIVE_PORTS
	if (r.delegated || (r.issuer && !r.issuer->drained())) return false;
	r.issuer=nullptr;
	if (r.boardHeld) {
		r.boardHeld=false;
		if (put_module(RENKU_BOARD_QUALIFICATION)!=B_OK) return false;
	}
#endif
	r.module=false;
	r.authority=nullptr;
	__atomic_store_n(&gN150RenderService.allowVideoClient,
		decltype(gN150RenderService.allowVideoClient){},__ATOMIC_RELEASE);
	// Leave the immutable provider table resident. Existing file sessions
	// can only see a closed phase and never dereference the old authority.
	const auto* held=r.authorityName;
	r.authorityName=nullptr;
	return held && put_module(held)==B_OK;
}
