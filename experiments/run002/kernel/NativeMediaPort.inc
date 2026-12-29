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
	if (cookie!=&r || r.spent || r.claimed || out.ticket || !profile || (profile&(profile-1))
		|| !(offer.profiles&profile) || !mediaFile(offer.serial,offer.epoch,p)
		|| !p.offer.same(offer) || !mediaGate(gate) || memcmp(&gate,&r.gate,sizeof(gate)))
		return B_NOT_ALLOWED;
	if (sOwner->paused()) return B_BUSY;
	auto* page=sOwner->pausePeer(offer.epoch,2);
	if (!page && !sOwner->paused()) return B_NOT_ALLOWED;
	// Even a partial pause may have taken a domain pin. Keep the ticket
	// until the real owner confirms return. A VCS module generation cannot
	// be attached twice. Never mix the fixed probe with this private turn.
	r.spent=r.claimed=true;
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
		if (recovery || mediaHeld(cookie,sEpoch)) return true;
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
	return !r.recovery && queued && r.sequence<2046 && mediaHeld(cookie,sEpoch)
		? ++r.sequence:0;
}
status_t giveMedia(void* cookie,const n150_media::VcsParkReturn* proof)
{
	SessionGuard guard;
	auto& r=sMedia;
	if (cookie!=&r || !r.claimed || r.entered || r.pinned || r.uncertain || !sOwner
		|| r.permission.publisher!=sPublisher || r.permission.offer.epoch!=sEpoch
		|| (proof && (!proof->valid(sEpoch)
			|| ((r.permission.offer.hcp() || r.sequence) && proof->serial>r.sequence)))) return B_BUSY;
	if (!sOwner->resumePeer(sEpoch,2,proof)) return B_BUSY;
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

// Startup and release run under sLock. No provider means no enlarged
// pre-seal pool, file role, hardware access or change to the fixed probe.
#ifdef N150_DESKTOP_LIVE_PORTS
const n150_media::MediaFileProvider* sPublishedMedia=nullptr;
#else
auto& sPublishedMedia=gN150RenderService.media;
#endif
status_t reserveMedia()
{
	auto& r=sMedia;
	if (!sPublisher || sPhase!=Phase::Starting || r.module || sPublishedMedia
		|| gN150RenderService.allowVideoClient) return B_NOT_ALLOWED;
	auto rc=acquireAuthority(RENKU_MEDIA_AUTHORITY,RENKU_BOARD_MEDIA,r.authorityName,r.authority);
	if (rc==B_ENTRY_NOT_FOUND) {
#ifdef __HAIKU__
		dprintf("N150_MEDIA authority=absent delegated=0 profiles=0\n");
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
	// Role callbacks run under sLock. The fd layer only samples the
	// availability bit outside that lock, never invoking this pointer.
	__atomic_store_n(&gN150RenderService.allowVideoClient,&allowMedia,__ATOMIC_RELEASE);
	sPublishedMedia=&sMediaProvider;
#ifdef __HAIKU__
	dprintf("N150_MEDIA authority=ready reference_profiles=%lu delegated=0\n",
		static_cast<unsigned long>(r.reference.profiles));
#endif
	return B_OK;
}
bool releaseMedia()
{
	auto& r=sMedia;
	if (!r.module) return true;
	if (r.claimed || r.entered || r.pinned || r.uncertain) return false;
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
