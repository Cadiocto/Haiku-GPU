// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_MEDIA_ISSUER_H
#define RENKU_RUN002_NATIVE_MEDIA_ISSUER_H
#include "NativeMediaAuthority.h"
#ifdef N150_DESKTOP_LIVE_PORTS
#include "hevc/NativeHcpQualification.h"
#endif

namespace n150_media {
// A kernel qualification owner instantiates one issuer per publisher. No
// ioctl, user pathname, codec request or driver test can populate it. The
// board record and the worker assignment have different lifetimes. Supply
// the former before publication, including after a manual probe on a
// pre-reserved pool, and the latter only after identifying the worker
// and the active VD0 epoch. Only revoke may race a callback.
// All other transitions are serialized by the owner at file boundaries.
class NativeMediaIssuer {
public:
	struct Results {
		uint32_t pci,subsystem,revision;
		// Profile masks from independent observations on that board.
		uint32_t vd0,stop,mocs3,pat,aux,output;
	};
	NativeMediaIssuer()=default;
	NativeMediaIssuer(const NativeMediaIssuer&)=delete;
	NativeMediaIssuer& operator=(const NativeMediaIssuer&)=delete;

	static bool qualifiedProfiles(const MediaReference& board,const Results& r)
	{
		const auto measured=r.vd0&r.stop&r.mocs3&r.pat&r.aux&r.output;
		return board.validProfiles() && r.pci==0x46d48086
			&& r.subsystem==0x80391e50 && !r.revision && !(board.profiles&~measured);
	}
	bool qualify(const MediaReference& board,const Results& r)
	{
		if (fBoard.publisher || !board.publisher || !qualifiedProfiles(board,r)) return false;
		fBoard=board;
		__atomic_store_n(&fPublished,true,__ATOMIC_RELEASE);
		return true;
	}
	bool owns(const MediaReference& board) const
	{
		return fLoaded && fRead && board.valid(fBoard.publisher)
			&& board.profiles==fBoard.profiles && board.disablePrefetch==fBoard.disablePrefetch;
	}
#ifdef N150_DESKTOP_LIVE_PORTS
	// No general profile setter. The only post-publication transition is
	// the next measured HCP pair, using service-owned, noncopyable evidence.
	bool publishHcp(MediaReference& board,NativeHcpQualification& test,
		VcsContinuation& chain,uint64_t epoch,uint32_t display,uint32_t lastWorker)
	{
		constexpr uint32_t avc=RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP;
		constexpr uint32_t hcp=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10;
		if (!owns(board) || !drained() || fPinned || !display || !lastWorker
			|| board.profiles!=avc || board.disablePrefetch || fRecipient.offer.serial!=lastWorker
			|| fRecipient.offer.epoch!=epoch || fRecipient.offer.profiles!=avc
			|| test.state!=NativeHcpQualification::Pair || test.retained || test.proved!=hcp
			|| test.source!=board.publisher || test.generation!=epoch || test.client!=display
			|| test.continuation!=&chain || !chain.ready(epoch) || chain.last()!=25
			|| !test.final.valid(epoch) || test.final.serial!=25 || test.final.id!=25)
			return false;
		const MediaReference next{board.publisher,avc|hcp,0};
		if (!next.valid(board.publisher)) return false;
		fBoard=board=next;
		test.state=NativeHcpQualification::Published;
		return true;
	}
#ifdef N150_DESKTOP_TILE_FILE
	bool publishVp9(MediaReference& board,NativeVp9Qualification& test,
		const NativeHcpQualification& hevc,VcsContinuation& chain,
		uint64_t epoch,uint32_t display,uint32_t lastWorker)
	{
		constexpr uint32_t avc=RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP;
		constexpr uint32_t hcp=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10;
		constexpr uint32_t vp9=RENKU_VP9_0|RENKU_VP9_2;
		if (!owns(board) || !drained() || fPinned || !display || !lastWorker
			|| board.profiles!=(avc|hcp) || board.disablePrefetch || fRecipient.offer.serial!=lastWorker
			|| fRecipient.offer.epoch!=epoch || fRecipient.offer.profiles!=hcp
			|| hevc.state!=NativeHcpQualification::Published || hevc.retained || hevc.proved!=hcp
			|| hevc.source!=board.publisher || hevc.generation!=epoch || hevc.client!=display
			|| hevc.continuation!=&chain || !hevc.final.valid(epoch) || hevc.final.serial!=25
			|| test.state!=NativeVp9Qualification::Pair || test.retained || test.proved!=vp9
			|| test.source!=board.publisher || test.generation!=epoch || test.client!=display
			|| !test.parent || test.parent!=hevc.parent || !test.final.newer(hevc.final)
			|| test.continuation!=&chain || !chain.ready(epoch) || chain.last()!=47
			|| !test.final.valid(epoch) || test.final.serial!=47 || test.final.id!=47)
			return false;
		const MediaReference next{board.publisher,avc|hcp|vp9,0};
		if (!next.valid(board.publisher)) return false;
		fBoard=board=next;
		test.state=NativeVp9Qualification::Published;
		return true;
	}
#endif
#endif
	bool delegate(uint64_t publisher,int32_t team,uint64_t epoch,uint32_t serial,
		uint32_t profiles,uint32_t width,uint32_t height)
	{
		if (!fLoaded || !fRead || publisher!=fBoard.publisher || team<=0
			|| !epoch || !serial || !profiles || (profiles&~fBoard.profiles)
			|| serial<=fRecipient.offer.serial || (fRecipient.offer.epoch && fRecipient.offer.epoch!=epoch)
			|| state() || width<16 || height<16) return false;
		uint32_t codecs=RENKU_N150_CODEC_AVC_IP_ONLY;
		if (profiles&(RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10)) codecs=RENKU_N150_CODEC_HCP_IP_ONLY;
#ifdef N150_DESKTOP_TILE_FILE
		if (profiles&MediaOffer::vp9) codecs=RENKU_N150_CODEC_VP9;
#endif
		const MediaOffer offer{epoch,serial,{RENKU_N150_MEDIA_VERSION,sizeof(renku_n150_media_caps),
			0x46d48086,0x80391e50,RENKU_N150_MEDIA_CONTEXTS|RENKU_N150_MEDIA_GPU_VM
			|RENKU_N150_MEDIA_RETIREMENT|RENKU_N150_MEDIA_DECODE,codecs,0,0},
			profiles,width,height,20};
		if (!offer.valid(serial,epoch)) return false;
		fRecipient={publisher,team,offer};
		__atomic_store_n(&fState,key(serial)|kOpen,__ATOMIC_RELEASE);
		return true;
	}

	// A stale revoker must never revoke a successor. If a hardware interval
	// is pinned, defer withdrawal until its matching unpin and prevent
	// another pin. The platform retains the worker identity until drained.
	bool revoke(uint32_t serial)
	{
		if (!serial) return false;
		uint64_t current=state();
		while ((current>>32)==serial) {
			const auto next=current&kPinned ? key(serial)|kPinned:0;
			if (swap(current,next)) return !next;
		}
		return false;
	}
	bool drained() const { return state()==0; }

	template<NativeMediaIssuer& Source>
	static constexpr MediaAuthority table()
	{
		return {{RENKU_MEDIA_AUTHORITY,0,ops<Source>},1,sizeof(MediaAuthority),
			[](uint64_t publisher,MediaReference& out) {
				if (!Source.fLoaded || publisher!=Source.fBoard.publisher || Source.fRead) return false;
				Source.fRead=true;
				out=Source.fBoard;
				return true;
			},
			[](uint64_t publisher,int32_t team,uint64_t epoch,uint32_t serial,MediaPermission& out) {
				const auto& p=Source.fRecipient;
				if (!serial || !Source.fLoaded || publisher!=p.publisher || team!=p.team
					|| epoch!=p.offer.epoch || serial!=p.offer.serial
					|| (Source.state()>>32)!=serial) return false;
				out=p;
				return true;
			},
			[](const MediaPermission& p,uint32_t profile) {return Source.pin(p,profile);},
			[](const MediaPermission& p,uint32_t profile) {return Source.unpin(p,profile);}};
	}
private:
	template<NativeMediaIssuer& Source>
	static status_t ops(int32_t op,...)
	{
		if (op==B_MODULE_INIT) {
			if (!__atomic_load_n(&Source.fPublished,__ATOMIC_ACQUIRE)) return B_ENTRY_NOT_FOUND;
			if (Source.fLoaded || Source.fRead) return B_BUSY;
			Source.fLoaded=true;
			return B_OK;
		}
		if (op!=B_MODULE_UNINIT || !Source.fLoaded) return B_BAD_VALUE;
		if (!Source.drained()) return B_BUSY;
		Source.fLoaded=false;
		return B_OK;
	}
	static constexpr uint64_t kOpen=1,kPinned=2;
	static uint64_t key(uint32_t serial) { return uint64_t(serial)<<32; }
	uint64_t state() const { return __atomic_load_n(&fState,__ATOMIC_ACQUIRE); }
	bool swap(uint64_t& current,uint64_t next)
	{
		return __atomic_compare_exchange_n(&fState,&current,next,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
	}
	bool matches(const MediaPermission& p,uint32_t profile) const
	{
		return fLoaded && profile && !(profile&(profile-1)) && (profile&p.offer.profiles)
			&& p.publisher==fRecipient.publisher && p.team==fRecipient.team
			&& p.offer.same(fRecipient.offer);
	}
	bool pin(const MediaPermission& p,uint32_t profile)
	{
		uint64_t current=key(p.offer.serial)|kOpen;
		if (!matches(p,profile) || fPinned || !swap(current,key(p.offer.serial)|kOpen|kPinned))
			return false;
		fPinned=profile;
		return true;
	}
	bool unpin(const MediaPermission& p,uint32_t profile)
	{
		if (!fPinned) return false;
		const bool exact=matches(p,profile) && profile==fPinned;
		fPinned=0;
		uint64_t current=state();
		while (current&kPinned) {
			const auto next=exact && (current&kOpen) ? current&~kPinned:0;
			if (swap(current,next)) return exact;
		}
		return false;
	}

	MediaReference fBoard{};
	MediaPermission fRecipient{};
	uint64_t fState=0;
	uint32_t fPinned=0;
	bool fLoaded=false,fRead=false,fPublished=false;
};
}
#endif
