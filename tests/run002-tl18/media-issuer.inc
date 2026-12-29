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
}
static void forkIssuer()
{
	assert(sMedia.authority==&issuerTable && issuer.drained());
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
	puts("PASS media_authority/v1 issuer, 9 board drifts, reopen, revoke during pin, stale worker, model only");
}
