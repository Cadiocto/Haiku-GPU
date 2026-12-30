// SPDX-License-Identifier: MIT
// The module loader selects the concrete issuer before opening the panel.
// Evidence and identity come solely from this host model. No real LOAD.
static void issuerFile(uint32_t profile,bool withdraw)
{
	const uint32_t first=sNext+1;
	const bool hcp=(profile&hcpProfiles)!=0,tile=(profile&tileProfiles)!=0;
	const auto mask=hcp ? hcpProfiles:tile ? profile:avcProfiles;
	const auto codecs=hcp ? RENKU_N150_CODEC_HCP_IP_ONLY:
		tile ? RENKU_N150_CODEC_VP9:RENKU_N150_CODEC_AVC_IP_ONLY;
	const auto assign=[&](uint32_t serial) {
		return issuer.delegate(sPublisher,55,sEpoch,serial,mask,hcp ? 3840:1920,hcp ? 2160:1088);
	};
	auto* page=sOwner->pausePeer(sEpoch,2);
	assert(page);
	page[0x29c/4]=8;
	page[0x234/4]=1;
	assert(sOwner->resumePeer(sEpoch,2));
	assert(mediaOpen(55)<0 && !issuer.delegate(sPublisher,55,sEpoch,first,RENKU_AV1_MAIN,1920,1088));
	assert(!issuer.delegate(sPublisher,55,sEpoch,first,avcProfiles|hcpProfiles,1920,1088));
	assert(assign(first) && !assign(first+1) && mediaOpen(54)<0);
	const int fd=mediaOpen(55);
	assert(fd>=0 && mediaQueryTest(fd,55,codecs)==B_OK && !issuer.drained());
	assert(issuer.revoke(first) && issuer.drained() && mediaQueryTest(fd,55,0)==B_NOT_ALLOWED);
	mediaClose(fd);
	assert(!assign(first) && !issuer.delegate(sPublisher,55,sEpoch+1,first+1,mask,1920,1088));
	const auto serial=sNext+1;
	assert(serial==first+1 && assign(serial) && !issuer.revoke(first));
	assert(issuerTable.info.ops(B_MODULE_UNINIT)==B_BUSY);
	if (!withdraw) {
		mediaFault=MediaFault::Claim;
#ifdef N150_TEST_MEDIA_FFMPEG
		if (!tile && profile!=RENKU_AVC_HIGH_IDR) {
			extern void mediaFfmpeg(uint32_t);
			mediaFfmpeg(profile);
		} else
#endif
		{
			const int live=mediaOpen(55);
			assert(live>=0 && mediaQueryTest(live,55,codecs)==B_OK);
#ifdef N150_DESKTOP_TILE_FILE
			if (tile) {
				uint64_t ctx=0;
				assert(mediaBind(live,serial,profile,ctx)==B_OK && ctx);
				mediaTileDenyLoad(live,ctx,profile);
			} else
#endif
			{
				assert(profile==RENKU_AVC_HIGH_IDR);
				mediaDenyLoad(live);
			}
			mediaClose(live);
		}
		assert(mediaClaims==1 && issuer.revoke(serial));
	} else {
		const int live=mediaOpen(55);
		uint64_t ctx=0;
		assert(live>=0 && mediaQueryTest(live,55,codecs)==B_OK);
		assert(mediaBind(live,serial,profile,ctx)==B_OK && ctx && sOwner->peerHeld(sEpoch,2));
		assert(issuer.revoke(serial) && mediaQueryTest(live,55,0)==B_NOT_ALLOWED);
		mediaClose(live);
		assert(!mediaClaims);
	}
	assert(issuer.drained() && !videoRefs && !sOwner->paused() && sMedia.spent && !sMedia.claimed
		&& !sMedia.uncertain && !lookup(serial) && mediaOpen(55)<0);

	// Prove that a different, freshly authorized worker cannot open
	// after BIND, even if the previous turn never reached LOAD. Merely
	// testing a revoked identity would not exercise the spent latch.
	const auto claims=mediaClaims;
	const auto next=sNext+1;
	const auto alternate=hcp ? avcProfiles:hcpProfiles;
	assert(next>serial && issuer.delegate(sPublisher,54,sEpoch,next,alternate,1920,1088));
	MediaPermission successor{};
	assert(issuerTable.authorize(sPublisher,54,sEpoch,next,successor)
		&& successor.team==54 && successor.offer.serial==next
		&& successor.offer.profiles==alternate);
	assert(mediaOpen(54)<0 && !lookup(next) && sNext+1==next);
	assert(issuer.revoke(next) && issuer.drained() && mediaClaims==claims && !videoRefs
		&& !sOwner->paused() && sMedia.spent && !sMedia.claimed && !sMedia.uncertain);
}

// Different teams can still probe before any claim. Query, close, revoke
// and replace the grant between every pair of independent probes.
static void issuerQueries()
{
	const auto first=sNext+1;
	for (const uint32_t profile:{RENKU_AVC_HIGH_IP,RENKU_HEVC_MAIN,RENKU_HEVC_MAIN10,
		RENKU_VP9_0,RENKU_VP9_2,RENKU_AV1_MAIN,RENKU_AV1_MAIN10}) {
		const uint32_t serial=sNext+1;
		const int32_t team=54+int32_t(serial-first);
		const auto profiles=profile==RENKU_AVC_HIGH_IP ? avcProfiles:profile;
		if (!(profile&(avcProfiles|hcpProfiles|tileProfiles))) {
			assert(!issuer.delegate(sPublisher,team,sEpoch,serial,profiles,1920,1088));
			assert(issuer.drained() && mediaOpen(team)<0 && sNext+1==serial);
			continue;
		}
		const auto codecs=(profile&hcpProfiles) ? RENKU_N150_CODEC_HCP_IP_ONLY:
			(profile&tileProfiles) ? RENKU_N150_CODEC_VP9:RENKU_N150_CODEC_AVC_IP_ONLY;
		assert(issuer.delegate(sPublisher,team,sEpoch,serial,profiles,1920,1088));
		const int fd=mediaOpen(team);
		assert(fd>=0 && sNext==serial && mediaQueryTest(fd,team,codecs)==B_OK);
		mediaClose(fd);
		assert(!lookup(serial) && issuer.revoke(serial) && issuer.drained());
		assert(!mediaClaims && !videoRefs && !sOwner->paused() && !sMedia.spent
			&& !sMedia.claimed && !sMedia.uncertain);
	}
}
static void forkIssuer()
{
	assert(sMedia.authority==&issuerTable && issuer.drained() && issuer.owns(sMedia.reference));
	auto wrong=sMedia.reference;
	++wrong.publisher;
	assert(!issuer.owns(wrong));
	wrong=sMedia.reference;
	wrong.profiles^=RENKU_AVC_HIGH_IP;
	assert(!issuer.owns(wrong));
	wrong=sMedia.reference;
	wrong.disablePrefetch^=RENKU_HEVC_MAIN10;
	assert(!issuer.owns(wrong));
#ifdef N150_DESKTOP_LIVE_PORTS
	// New private files start after the three-picture bootstrap. The
	// service sequence itself remains fixed until a matching BCS return.
	DesktopMedia resumed{};
	resumed.issuer=&issuer;
	resumed.delegated=sNext+1;
	resumed.reference=sMedia.reference;
	resumed.profile=RENKU_AVC_HIGH_IP;
	resumed.permission.offer={sEpoch,resumed.delegated,
		{1,32,0x46d48086,0x80391e50,15,RENKU_N150_CODEC_AVC_IP_ONLY,0,0},
		avcProfiles,1920,1088,20};
	resumed.before=resumed.sequence=3;
	n150_media::VcsParkReturn proof{sEpoch,0x2200000,176,1,11,11};
	assert(mediaStopInRange(resumed,proof));
	proof.id=10;
	assert(!mediaStopInRange(resumed,proof));
	proof.serial=proof.id=3;
	assert(!mediaStopInRange(resumed,proof));
	proof.serial=proof.id=11;
	++proof.epoch;
	assert(!mediaStopInRange(resumed,proof));
	--proof.epoch;
	++resumed.delegated;
	assert(!mediaStopInRange(resumed,proof));
	--resumed.delegated;
	for (unsigned profile:{RENKU_HEVC_MAIN,RENKU_HEVC_MAIN10,RENKU_VP9_0,RENKU_VP9_2}) {
		if (!(profile&resumed.reference.profiles)) continue;
		auto& o=resumed.permission.offer;
		o.caps.codecs=profile&hcpProfiles ? RENKU_N150_CODEC_HCP_IP_ONLY:RENKU_N150_CODEC_VP9;
		o.profiles=profile;
		resumed.before=19;
		resumed.sequence=27;
		proof.id=proof.serial=27;
		assert(!mediaStopInRange(resumed,proof));
		resumed.profile=profile;
		assert(mediaStopInRange(resumed,proof));
		proof.id=proof.serial=19;
		assert(!mediaStopInRange(resumed,proof));
		proof.id=proof.serial=28;
		assert(!mediaStopInRange(resumed,proof));
		proof.id=proof.serial=26;
		assert(mediaStopInRange(resumed,proof)); // Return to BCS only, cannot resume VD0.
		resumed.reference.profiles^=profile;
		assert(!mediaStopInRange(resumed,proof));
		resumed.reference.profiles^=profile;
	}
	puts("PASS media STOP range after AVC bootstrap, old STOP, stale epoch, tag and file refused");
#endif
	auto queries=fork();
	if (!queries) { issuerQueries(); _exit(0); }
	mediaJoin(queries);
	for (auto profile:{RENKU_AVC_HIGH_IDR,RENKU_AVC_HIGH_IP,RENKU_HEVC_MAIN,RENKU_HEVC_MAIN10,
		RENKU_VP9_0,RENKU_VP9_2}) {
		if (!(profile&(avcProfiles|hcpProfiles|tileProfiles))) continue;
		for (bool withdraw:{false,true}) {
#ifndef N150_TEST_MEDIA_FFMPEG
			if (!withdraw && profile!=RENKU_AVC_HIGH_IDR && !(profile&tileProfiles)) continue;
#endif
			auto pid=fork();
			if (!pid) { issuerFile(profile,withdraw); _exit(0); }
			mediaJoin(pid);
		}
	}
	const auto serial=sNext+1;
	assert(issuer.delegate(sPublisher,55,sEpoch,serial,avcProfiles,1920,1088));
	MediaPermission p{};
	assert(issuerTable.authorize(sPublisher,55,sEpoch,serial,p));
	assert(!issuerTable.pin(p,RENKU_HEVC_MAIN) && !issuerTable.pin(p,avcProfiles));
	assert(issuerTable.pin(p,RENKU_AVC_HIGH_IP) && !issuer.revoke(serial) && !issuer.drained());
	assert(!issuerTable.pin(p,RENKU_AVC_HIGH_IP) && issuerTable.info.ops(B_MODULE_UNINIT)==B_BUSY);
	assert(issuerTable.unpin(p,RENKU_AVC_HIGH_IP) && issuer.drained()
		&& !issuerTable.authorize(sPublisher,55,sEpoch,serial,p));
	assert(issuer.delegate(sPublisher,55,sEpoch,serial+1,avcProfiles,1920,1088));
	assert(!issuerTable.pin(p,RENKU_AVC_HIGH_IP) && !issuer.revoke(serial));
	assert(issuerTable.authorize(sPublisher,55,sEpoch,serial+1,p) && issuerTable.pin(p,RENKU_AVC_HIGH_IP));
	++p.team;
	assert(!issuerTable.unpin(p,RENKU_AVC_HIGH_IP) && issuer.drained());
	puts("PASS independent query-only workers, refused AV1, fresh successor denied after claim");
	puts("PASS media_authority/v1 issuer, 9 board drifts, reopen, revoke during pin, stale worker, model only");
}
