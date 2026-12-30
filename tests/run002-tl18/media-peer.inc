// SPDX-License-Identifier: MIT
// Host-only kernel module loader and independently controlled permissions.
// All remaining ownership, service, render, VT-d and VCS code is unchanged.
// The grant always refuses the first real GGTT request. No LOAD is allowed.
enum class MediaFault { None,Absent,Version,Unqualified,Prefetch,Grant,Short,Publisher,
	Team,Epoch,Serial,VP9,AV1,Profile,Targets,ShortPool,Pin,Unpin,Revoke,Drift,Claim,Put };
static MediaFault mediaFault=MediaFault::None;
#ifdef N150_DESKTOP_LIVE_PORTS
static unsigned portRefs;
#endif
static unsigned mediaRefs=0,videoRefs=0,pins=0,unpins=0,mediaClaims=0;
static uint32_t workerSerial=0,workerProfile=0;
static bool workerLive=false;
static constexpr unsigned avcProfiles=RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP;
static constexpr unsigned hcpProfiles=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10;
#ifdef N150_DESKTOP_TILE_FILE
static constexpr unsigned tileProfiles=RENKU_VP9_0|RENKU_VP9_2;
extern void mediaTileDenyLoad(int,uint64_t,uint32_t);
#else
static constexpr unsigned tileProfiles=0;
#endif
#include "NativeMediaIssuer.h"
using MediaIssuer=n150_media::NativeMediaIssuer;
static MediaIssuer issuer;
static auto issuerTable=MediaIssuer::table<issuer>();
static bool useIssuer=false;
static void prepareIssuer()
{
	constexpr auto all=avcProfiles|hcpProfiles|tileProfiles;
	n150_media::MediaReference ref{sPublisher,all,RENKU_HEVC_MAIN10|(tileProfiles&RENKU_VP9_2)};
	MediaIssuer::Results good{0x46d48086,0x80391e50,0,all,all,all,all,all,all};
	assert(issuerTable.info.ops(B_MODULE_INIT)==B_ENTRY_NOT_FOUND);
	for (auto field:{&MediaIssuer::Results::pci,&MediaIssuer::Results::subsystem,
		&MediaIssuer::Results::revision,&MediaIssuer::Results::vd0,&MediaIssuer::Results::stop,
		&MediaIssuer::Results::mocs3,&MediaIssuer::Results::pat,&MediaIssuer::Results::aux,
		&MediaIssuer::Results::output}) {
		auto bad=good;
		bad.*field^=RENKU_AVC_HIGH_IP;
		assert(!issuer.qualify(ref,bad));
	}
	assert(issuer.qualify(ref,good) && !issuer.qualify(ref,good));
	assert(!issuer.delegate(sPublisher,55,1,1,avcProfiles,1920,1088));
	assert(issuerTable.info.ops(B_MODULE_INIT)==B_OK);
	assert(!issuerTable.reference(sPublisher+1,ref));
}
static n150_media::MediaAuthority mediaAuth{{RENKU_MEDIA_AUTHORITY,0,nullptr},1,sizeof(mediaAuth),
	[](uint64_t publisher,n150_media::MediaReference& r) {
		assert(publisher && publisher==sPublisher && sPhase==Phase::Starting && !sOwner);
		r={publisher,avcProfiles|hcpProfiles|tileProfiles,RENKU_HEVC_MAIN10|(tileProfiles&RENKU_VP9_2)};
		if (mediaFault==MediaFault::Prefetch) r.disablePrefetch=RENKU_AVC_HIGH_IP;
		if (mediaFault==MediaFault::Unqualified) r.profiles|=RENKU_AV1_MAIN;
		return true;
	},
	[](uint64_t publisher,int32_t team,uint64_t epoch,uint32_t serial,MediaPermission& p) {
		assert(publisher==sPublisher && epoch==sEpoch && serial);
		if (!workerLive || team!=55 || serial!=workerSerial) return false;
		const bool hcp=workerProfile&hcpProfiles;
		p={publisher,team,{epoch,serial,{1,32,0x46d48086,0x80391e50,15,
			hcp ? RENKU_N150_CODEC_HCP_IP_ONLY:RENKU_N150_CODEC_AVC_IP_ONLY,0,0},
			hcp ? hcpProfiles:avcProfiles,hcp ? 3840u:1920u,hcp ? 2160u:1088u,20}};
		if (workerProfile&tileProfiles) {
			p.offer.caps.codecs=RENKU_N150_CODEC_VP9;
			p.offer.profiles=workerProfile;
		}
		switch (mediaFault) {
			case MediaFault::Publisher: ++p.publisher; break;
			case MediaFault::Team: ++p.team; break;
			case MediaFault::Epoch: ++p.offer.epoch; break;
			case MediaFault::Serial: ++p.offer.serial; break;
			case MediaFault::VP9: p.offer.caps.codecs^=RENKU_N150_CODEC_VP9; break;
			case MediaFault::AV1: p.offer.caps.codecs=RENKU_N150_CODEC_AV1; break;
			case MediaFault::Profile: p.offer.profiles|=RENKU_VP9_0|RENKU_AVC_HIGH_IP; break;
			case MediaFault::Targets: ++p.offer.targets; break;
			case MediaFault::ShortPool: --p.offer.targets; break;
			case MediaFault::Drift: p.offer.width-=16; break;
			default: break;
		}
		return true;
	},
	[](const MediaPermission& p,uint32_t profile) {
		assert(workerLive && profile==workerProfile && p.offer.serial==workerSerial
			&& p.team==55 && p.publisher==sPublisher && p.offer.epoch==sEpoch
			&& sOwner->peerHeld(sEpoch,2) && sMedia.entered && !sMedia.recovery && pins==unpins);
		if (mediaFault==MediaFault::Pin) return false;
		++pins;
		return true;
	},
	[](const MediaPermission& p,uint32_t profile) {
		assert(workerLive && p.offer.serial==workerSerial && profile==workerProfile && pins==unpins+1);
		++unpins;
		return mediaFault!=MediaFault::Unpin;
	}};
bool mediaModule(const char* name,module_info** out,status_t& status)
{
#ifdef N150_DESKTOP_LIVE_PORTS
	if (!strcmp(name,RENKU_IRIS_AUTHORITY)) {
		assert(out);
		status=B_ENTRY_NOT_FOUND;
		return true;
	}
	if (!strcmp(name,RENKU_N150_MEDIA_PORT)) {
		if (out) {
			assert(mediaRefs==1);
			++portRefs;
			*out=&gN150LiveMedia.info;
		} else {
			assert(portRefs);
			--portRefs;
		}
		status=B_OK;
		return true;
	}
#endif
	const bool auth=!strcmp(name,RENKU_MEDIA_AUTHORITY);
	if (!auth && strcmp(name,RENKU_N150_VCS_IDR)) return false;
	status=B_OK;
	auto& refs=auth ? mediaRefs:videoRefs;
	if (out) {
		if (auth && mediaFault==MediaFault::Absent) { status=B_ENTRY_NOT_FOUND; return true; }
		assert(!refs++);
		if (!auth) assert(mediaRefs==1 && sMedia.claimed && sOwner->peerHeld(sEpoch,2));
		if (auth && useIssuer) prepareIssuer();
		*out=auth ? (useIssuer ? &issuerTable.info:&mediaAuth.info):&gN150VideoEngine.info;
	} else {
		assert(refs==1);
		--refs;
		if (auth && useIssuer) assert(issuerTable.info.ops(B_MODULE_UNINIT)==B_OK);
		if (auth && mediaFault==MediaFault::Put) status=B_BUSY;
	}
	return true;
}
const void* mediaGrant(size_t* bytes)
{
	static n150_vcs_grant gate{1,sizeof(gate),
		[](uint64_t epoch,uint64_t until,n150_vcs_ticket*) {
			assert(epoch==sEpoch && until && mediaFault==MediaFault::Claim
				&& sOwner->peerHeld(epoch,2) && sMedia.entered && !sMedia.recovery);
			++mediaClaims;
			return false;
		},
		[](const n150_vcs_ticket*,uint64_t){ abort(); return false; },
		[](const n150_vcs_ticket*,uint64_t){ abort(); return false; },
		[](const n150_vcs_ticket*){ abort(); return false; }};
	if (mediaFault==MediaFault::Grant) gate.release=nullptr;
	*bytes=sizeof(gate)-(mediaFault==MediaFault::Short);
	return &gate;
}
static void mediaJoin(pid_t pid)
{
	int status=0;
	assert(pid>0 && waitpid(pid,&status,0)==pid && WIFEXITED(status) && WEXITSTATUS(status)==0);
}
void mediaPreflight()
{
	assert(gN150VideoEngine.info.ops(B_MODULE_INIT)==B_OK);
	for (auto f:{MediaFault::Absent,MediaFault::Version,MediaFault::Unqualified,MediaFault::Prefetch,
		MediaFault::Grant,MediaFault::Short}) {
		auto pid=fork();
		if (!pid) {
			mediaFault=f;
			if (f==MediaFault::Version) ++mediaAuth.version;
			if (f==MediaFault::Absent) {
				SessionGuard guard;
				sPublisher=1;
				sPhase=Phase::Starting;
				assert(reserveMedia()==B_OK);
			} else assert(startDesktop(1)!=B_OK && sPhase==Phase::Lost && !sAttempted);
			assert(!mediaRefs && !videoRefs && !sOwner && !sPublishedMedia
				&& !gN150RenderService.allowVideoClient);
			_exit(0);
		}
		mediaJoin(pid);
	}
	useIssuer=getenv("N150_TEST_MEDIA_ISSUER")!=nullptr;
	puts("PASS media authority absent, ABI, unqualified profile, prefetch and grant refused");
}
extern int mediaOpen(int32_t);
extern void mediaClose(int);
extern status_t mediaQueryTest(int,int32_t,uint32_t);
extern status_t mediaBind(int,uint32_t,uint32_t,uint64_t&);
extern void mediaDrop(int,uint64_t);
extern void mediaDenyLoad(int);
static void mediaPeer(uint32_t profile,MediaFault fault)
{
	auto* page=sOwner->pausePeer(sEpoch,2);
	assert(page);
	page[0x29c/4]=8;
	page[0x234/4]=1;
	assert(sOwner->resumePeer(sEpoch,2));
	workerSerial=sNext+1;
	workerProfile=profile;
	assert(mediaOpen(55)<0);
	workerLive=true;
	assert(mediaOpen(54)<0);
	for (auto f:{MediaFault::Publisher,MediaFault::Team,MediaFault::Epoch,MediaFault::Serial,
		MediaFault::VP9,MediaFault::AV1,MediaFault::Profile,MediaFault::Targets,MediaFault::ShortPool}) {
		mediaFault=f;
		assert(mediaOpen(55)<0 && !videoRefs && !sOwner->paused() && sNext+1==workerSerial);
	}
#ifdef N150_TEST_MEDIA_FFMPEG
	if (fault==MediaFault::Claim && profile!=RENKU_AVC_HIGH_IDR && !(profile&tileProfiles)) {
		extern void mediaFfmpeg(uint32_t);
		mediaFault=fault;
		mediaFfmpeg(profile);
		assert(mediaClaims==1 && !videoRefs && !sOwner->paused() && sMedia.spent && !sMedia.claimed);
		return;
	}
#endif
	mediaFault=MediaFault::None;
	const int fd=mediaOpen(55);
	assert(fd>=0 && mediaOpen(55)<0 && mediaQueryTest(fd,54,0)==B_NOT_ALLOWED);
	const auto mask=(profile&tileProfiles) ? RENKU_N150_CODEC_VP9
		:(profile&hcpProfiles) ? RENKU_N150_CODEC_HCP_IP_ONLY:RENKU_N150_CODEC_AVC_IP_ONLY;
	assert(mediaQueryTest(fd,55,mask)==B_OK && !videoRefs && !pins && !sOwner->paused());
	mediaFault=fault==MediaFault::Drift ? MediaFault::None:fault;
	if (fault==MediaFault::Claim) {
#ifdef N150_DESKTOP_TILE_FILE
		if (profile&tileProfiles) {
			uint64_t context=0;
			assert(mediaBind(fd,workerSerial,profile,context)==B_OK && context);
			assert(sMedia.claimed && videoRefs==1 && sOwner->peerHeld(sEpoch,2));
			mediaTileDenyLoad(fd,context,profile);
		} else
#endif
		mediaDenyLoad(fd);
		assert(mediaClaims==1 && !sMedia.pinned);
	} else {
		uint64_t context=0;
		const auto rc=mediaBind(fd,workerSerial,profile,context);
		if (fault==MediaFault::Unpin) {
			assert(rc!=B_OK && !videoRefs && !context && pins==1 && unpins==1);
			assert(sMedia.claimed && sMedia.uncertain && sOwner->paused());
			assert(stopDesktop(sPublisher)==B_BUSY && mediaRefs==1);
			return; // A lost pin must keep the display and DMA resident.
		}
		if (fault==MediaFault::Pin) assert(rc!=B_OK && !videoRefs && !context);
		else {
			assert(rc==B_OK && videoRefs==1 && context && sOwner->peerHeld(sEpoch,2));
			assert(pins && pins==unpins && sMedia.claimed && !sMedia.entered);
			assert(stopDesktop(sPublisher)==B_BUSY && !sFinished && sPhase==Phase::Online);
			assert(!closing());
			if (fault==MediaFault::None) {
				const auto child=fork();
				if (!child) {
					assert(serviceOps(N150_REBOOT)==B_BUSY && closing() && !sFinished);
					assert(mediaQueryTest(fd,55,0)==B_NOT_ALLOWED);
					mediaClose(fd);
					assert(!videoRefs && !sOwner->paused() && !sMedia.claimed && pins==unpins);
					assert(serviceOps(N150_REBOOT)==B_OK && !sOwner && sEarly->safe());
					_exit(0);
				}
				mediaJoin(child);
			}
			if (fault==MediaFault::Revoke || fault==MediaFault::Drift) {
				workerLive=fault==MediaFault::Drift;
				mediaFault=fault;
				assert(mediaQueryTest(fd,55,0)==B_NOT_ALLOWED);
				workerLive=true;
				mediaFault=MediaFault::None;
				assert(mediaQueryTest(fd,55,0)==B_NOT_ALLOWED);
			} else mediaDrop(fd,context);
		}
	}
	mediaClose(fd);
	assert(!videoRefs && mediaRefs==1 && !sOwner->paused() && !sMedia.claimed && sMedia.spent
		&& !sMedia.uncertain && pins==unpins && mediaClaims==unsigned(fault==MediaFault::Claim));
	workerSerial=sNext+1;
	assert(mediaOpen(55)<0);
}
static void mediaReopen()
{
	workerSerial=sNext+1;
	workerProfile=RENKU_AVC_HIGH_IP;
	workerLive=true;
	const int first=mediaOpen(55);
	assert(first>=0 && lookup(workerSerial));
	// A coherent family change before the first QUERY is still drift.
	workerProfile=RENKU_HEVC_MAIN;
	assert(mediaQueryTest(first,55,0)==B_NOT_ALLOWED);
	workerProfile=RENKU_AVC_HIGH_IP;
	assert(mediaQueryTest(first,55,0)==B_NOT_ALLOWED);
	mediaClose(first);
	assert(!lookup(workerSerial) && !sMedia.spent && !sOwner->paused() && mediaOpen(55)<0);
	workerSerial=sNext+1;
	const int second=mediaOpen(55);
	assert(second>=0 && mediaQueryTest(second,55,RENKU_N150_CODEC_AVC_IP_ONLY)==B_OK);
	workerLive=false;
	assert(mediaQueryTest(second,55,0)==B_NOT_ALLOWED);
	mediaClose(second);
	assert(!lookup(workerSerial) && !sMedia.claimed && !videoRefs && !mediaClaims);
}
#include "media-issuer.inc"
static void forkMediaPeer()
{
	if (useIssuer) { forkIssuer(); return; }
	const auto reopen=fork();
	if (!reopen) { mediaReopen(); _exit(0); }
	mediaJoin(reopen);
	puts("PASS pre-QUERY offer fixed at open, revocation terminal, new serial required, no VD0 lease");
	assert(mediaRefs==1 && !videoRefs && sPublishedMedia && gN150RenderService.allowVideoClient);
#ifdef N150_DESKTOP_LIVE_PORTS
	assert(!gN150RenderService.rcs && !sIris.policyHeld && !portRefs);
	for (unsigned mutation=0;mutation<5;++mutation) {
		auto child=fork();
		if (!child) {
			switch (mutation) {
				case 0: ++gN150LiveMedia.version; break;
				case 1: --gN150LiveMedia.size; break;
				case 2: gN150LiveMedia.parent=nullptr; break;
				case 3: gN150LiveMedia.file=nullptr; break;
				case 4: gN150LiveMedia.info.name="invalid"; break;
			}
			workerSerial=sNext+1;
			workerProfile=RENKU_AVC_HIGH_IP;
			workerLive=true;
			const int fd=mediaOpen(55);
			assert(fd>=0 && portRefs==1 && mediaQueryTest(fd,55,0)==B_OK);
			mediaClose(fd);
			assert(!portRefs && !videoRefs && !mediaClaims && !sOwner->paused());
			_exit(0);
		}
		mediaJoin(child);
	}
	puts("PASS desktop v7, absent Iris policy and 5 invalid media ports, no VCS claim");
#endif
	for (auto profile:{RENKU_AVC_HIGH_IP,RENKU_AVC_HIGH_IDR,RENKU_HEVC_MAIN,RENKU_HEVC_MAIN10}) {
		for (auto fault:{MediaFault::None,MediaFault::Pin,MediaFault::Unpin,MediaFault::Revoke,MediaFault::Drift,
			MediaFault::Claim}) {
			if (profile==RENKU_AVC_HIGH_IDR && fault!=MediaFault::Claim) continue;
#ifndef N150_TEST_MEDIA_FFMPEG
			if (profile!=RENKU_AVC_HIGH_IDR && fault==MediaFault::Claim) continue;
#endif
			auto pid=fork();
			if (!pid) {
				mediaPeer(profile,fault);
				_exit(0);
			}
			mediaJoin(pid);
		}
	}
#ifdef N150_DESKTOP_TILE_FILE
	for (auto profile:{RENKU_VP9_0,RENKU_VP9_2}) {
		for (auto fault:{MediaFault::None,MediaFault::Revoke,MediaFault::Drift,MediaFault::Claim}) {
			const auto child=fork();
			if (!child) {
				mediaPeer(profile,fault);
				_exit(0);
			}
			mediaJoin(child);
		}
	}
	puts("PASS render VP9 profiles 0/2 QUERY LIMITS BIND SUBMIT to GGTT denial, no replay, owner returned");
#endif
	auto pid=fork();
	if (!pid) {
		mediaFault=MediaFault::Put;
		assert(stopDesktop(sPublisher)==B_BUSY && !mediaRefs && sQuarantined && sOwner);
		assert(stopDesktop(sPublisher)==B_BUSY && !mediaRefs);
		_exit(0);
	}
	mediaJoin(pid);
	puts("PASS real driver + service + owner: AVC IP, HCP Main/Main10 bind, role, withdrawal, STOP and return");
#ifdef N150_TEST_MEDIA_FFMPEG
	puts("PASS FFmpeg 6 private AVC IP, HEVC Main and Main10 1080p to first GGTT denial, no repeated SUBMIT");
#endif
#ifdef N150_DESKTOP_TILE_FILE
	puts("PASS AVC IDR verified to first GGTT denial, AV1 withheld, GPU=NOT_RUN");
#else
	puts("PASS AVC IDR verified to first GGTT denial, no VP9 or AV1 admission, GPU=NOT_RUN");
#endif
}
void checkMediaClosed()
{
#ifdef N150_DESKTOP_LIVE_PORTS
	assert(!portRefs);
	puts("PASS live media_port/v1 paired with v7, all descriptor references returned");
#endif
	assert(!mediaRefs && !videoRefs && !sMedia.module && !gN150RenderService.allowVideoClient);
	assert(gN150VideoEngine.info.ops(B_MODULE_UNINIT)==B_OK);
}
