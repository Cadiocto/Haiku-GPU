// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_PICTURE_H
#define RENKU_RUN002_NATIVE_RCS_PICTURE_H
#ifdef N150_DESKTOP_RCS
#include "NativeRcsDesktop.h"
#include "NativeRcsPlatform.h"

namespace n150_copy {
// Take both samples under the same retained GT/render forcewake as the
// engine and the PCI-qualified Topology46d4. Offsets in BAR0 are 0x9134,
// 0x9138 and 0x913c. See Linux v6.6 i915/gt/intel_sseu.c
// (gen12_sseu_info_init and intel_sseu_make_rpcs), intel_gt_regs.h,
// intel_engine_regs.h. Each EU_DISABLE bit covers a pair of EUs.
struct RcsFuseSample {
	uint32_t euDisable,sliceEnable,geometryDss;
};
constexpr uint32_t kRcsSingleSlice=(1u<<31)|(1u<<18)|(1u<<12);
inline bool nativeRcsProfile(const Topology46d4& topo,RcsFuseSample a,RcsFuseSample b,
	bool restoreWaQualified,bool auxInvalidateQualified,RcsContextProfile& out)
{
	out={};
	if (!restoreWaQualified || !auxInvalidateQualified || !topo.canStageRcs()
		|| (topo.geometryDss&~63u) || a.geometryDss!=topo.geometryDss
		|| b.geometryDss!=topo.geometryDss || a.euDisable!=b.euDisable
		|| a.sliceEnable!=b.sliceEnable || (a.sliceEnable&255u)!=1
		|| (a.euDisable&255u)==255u) return false;
	// ADL Gen12.0 has slice power gating only. No SS/EU count override.
	out={0x46d4,0x1e50,0x8039,0,true,true,true,true,true,kRcsSingleSlice};
	return true;
}

// Only the kernel allocates this binding. No user pointer or GPU
// address is part of the ticket, and no completion can change context.
struct RcsSceneKey {
	uint64_t epoch,generation,sequence,cookie;
	uint32_t context,vm;
	bool valid() const {
		return epoch && generation && generation<=UINT32_MAX && sequence
			&& sequence<UINT32_MAX && cookie && context && vm;
	}
	bool same(const RcsSceneKey& other) const {
		return valid() && epoch==other.epoch && generation==other.generation
			&& sequence==other.sequence && cookie==other.cookie
			&& context==other.context && vm==other.vm;
	}
};

namespace rcs_detail {
// Check the *copied* image independently of the two ordered writes and
// the CSB events. One linear edge through the sample centers admits two
// fill conventions. All 24 ties must have the same coverage.
inline bool matchesPicture(const uint32_t (&out)[1024])
{
	const auto diagonal=out[4*32+4];
	if (diagonal!=kRcsColor && diagonal!=kRcsPoison) return false;
	for (unsigned y=0;y<32;++y) {
		for (unsigned x=0;x<32;++x) {
			const auto want=y<4 || y>=28 || x<y || x>=28 ? kRcsPoison
				: x==y ? diagonal:kRcsColor;
			if (out[y*32+x]!=want) return false;
		}
	}
	return true;
}

// Keep this instance in the resident owner. Never allocate its scratch
// or the execlist on the kernel stack. Caller serializes the whole display
// lease including cleanup. A failed return with retained()==true requires
// preserving all pages, owner callbacks, GT power and the translation root.
template<class Platform>
class Picture {
public:
	Picture()=default;
	Picture(const Picture&)=delete;
	Picture& operator=(const Picture&)=delete;

	bool retained() const { return fBusy || fPlatform.retained() || fRetained; }
	// A mismatched picture can still have a proven hardware return.
	// Propagate this separately before releasing STOP on any peer.
	RcsParkReturn returned() const {
		return retained() ? RcsParkReturn{}:fPlatform.returned();
	}

	// Direct desktop checks do not bind a file and cannot be consumed
	// as an EXECBUFFER2 ticket. A file binding must precede verify().
	bool bind(RcsSceneKey key) {
		Transaction lock(fBusy);
		if (!lock.acquired || fTried || fScene.epoch || !key.valid()) return false;
		fScene=key;
		return true;
	}
	bool readback(RcsSceneKey key,uint32_t (&out)[1024]) {
		Transaction lock(fBusy);
		if (!lock.acquired || !fVerified || !fScene.same(key) || fConsumed
			|| fRetained || !fPlatform.returned().valid(key.epoch) || !matchesPicture(fPixels))
			return false;
		__builtin_memcpy(out,fPixels,sizeof(out));
		fConsumed=true;
		return true;
	}

	// This is the one-shot readback for the publisher's own draw. Never
	// consume the image of a restricted file or a retained transaction.
	bool takeDesktop(uint64_t epoch,uint32_t (&out)[1024]) {
		Transaction lock(fBusy);
		if (!lock.acquired || fScene.epoch || epoch!=fEpoch || !fVerified || fConsumed
			|| fRetained || !fPlatform.returned().valid(epoch) || !matchesPicture(fPixels))
			return false;
		__builtin_memcpy(out,fPixels,sizeof(out));
		fConsumed=true;
		return true;
	}

	status_t verify(NativeRcsBacking& b,const n150_rcs_grant& gate,
		RcsRetainedOwner owner,const Topology46d4& topo,GgttSpan screen,
		const GgttSpan* denied,size_t count,const RcsContextProfile& profile,
		unsigned pat,int64_t until) {
		Transaction lock(fBusy);
		if (!lock.acquired || fTried) return B_BUSY;
		if ((fScene.epoch && fScene.epoch!=topo.epoch)
			|| !topo.canStageRcs() || (topo.geometryDss&~63u)
			|| profile.device!=0x46d4 || profile.subsystemVendor!=0x1e50
			|| profile.subsystemDevice!=0x8039 || profile.revision || !profile.graphics120
			|| !profile.rcs0Primary || !profile.restoreWaQualified
			|| !profile.auxInvalidateQualified || !profile.rpcsQualified
			|| profile.rpcs!=kRcsSingleSlice) return B_NOT_SUPPORTED;
		if (!ggttSpan(screen) || (!denied && count) || count>64 || pat>3
			|| gate.version!=1 || gate.size!=sizeof(gate) || !gate.claim || !gate.holds
			|| !gate.release || !gate.load || !gate.store || !gate.sync
			|| !owner.cookie || !owner.regs || uintptr_t(owner.regs)%kGpuPage
			|| !owner.held || !owner.enter || !owner.leave || !owner.clock || !owner.delay)
			return B_BAD_VALUE;
		for (size_t n=0;n<count;++n) if (!ggttSpan(denied[n])) return B_BAD_VALUE;
		if (!b.releasable() || !owner.held(owner.cookie,topo.epoch)) return B_NOT_ALLOWED;
		const auto at=owner.clock(owner.cookie);
		if (at<=0 || at>=until) return B_BAD_VALUE;

		fTried=true;
		fEpoch=topo.epoch;
		if (!fPlatform.open(owner,topo)) return fPlatform.retained() ? B_BUSY:B_NOT_ALLOWED;
		fRetained=true;
#ifdef __HAIKU__
		// Measure the same held platform as this one-shot draw. No extra
		// mapping. A read that lost its pin must not be followed by LOAD.
		// Record raw brackets only. These are not a file authorization.
		if (!fScene.epoch) {
			for (unsigned i=0;i<3;++i) {
				if (i) owner.delay(owner.cookie,11000);
				// The outer deadline still includes every owner and health check.
				RcsTimestampWindow window{owner.cookie,owner.clock};
				const auto begin=owner.clock(owner.cookie);
				uint64_t ticks=0;
				const bool read=begin>0 && begin<until && fPlatform.timestamp(fEpoch,ticks,&window);
				const auto end=owner.clock(owner.cookie);
				const bool ok=read && begin<=window.begin && window.begin<=window.end
					&& window.end<=end && end<until;
				dprintf("N150_RCS_CLOCK gen=%llu sample=%u begin_us=%lld end_us=%lld ticks=%llu valid=%u\n",
					(unsigned long long)fEpoch,i,(long long)window.begin,(long long)window.end,
					(unsigned long long)ticks,unsigned(ok && window.bounded()));
				if (!ok) {
					if (!fPlatform.finish() || !b.releasable()) return B_BUSY;
					fRetained=false;
					return B_NOT_ALLOWED;
				}
			}
		}
#endif
		// Private scene only. Each instance has one immutable ticket.
		const auto seq=fScene.epoch ? uint32_t(fScene.sequence):marker(fEpoch);
		const auto nonce=marker(uint64_t(at)^fEpoch^0x32543628u^fScene.generation
			^fScene.cookie^(uint64_t(fScene.context)<<32)^fScene.vm);
		using Result=NativeRcsDesktop::Result;
		auto result=fDesktop.submit(b,gate,fPlatform.lease(),Platform::unbound,
			screen,denied,count,profile,pat,{this,capture},{id,fEpoch,0,seq,nonce},0,until);
		// Each poll checks both monotonic deadline and owner. Bound the
		// loop separately for a stopped clock. In either timeout case
		// a pending dispatch forbids close, unbind and memory reuse.
		for (unsigned n=0;result==Result::Waiting && n<16384;++n) {
			result=fDesktop.poll(fPixels);
			if (result==Result::Waiting) owner.delay(owner.cookie,5);
		}
		const bool image=result==Result::Verified && matchesPicture(fPixels);
		if (!fDesktop.close() || !fPlatform.finish() || !b.releasable()) return B_BUSY;
		fRetained=false;
		if (image && fPlatform.returned().valid(fEpoch)) {
			fVerified=true;
			return B_OK;
		}
		return result==Result::Busy ? B_BUSY:result==Result::Rejected ? B_NOT_ALLOWED:B_BAD_DATA;
	}
private:
	static uint32_t marker(uint64_t a) {
		const auto word=uint32_t(a^(a>>32));
		return word==0 || word==UINT32_MAX ? 1:word;
	}
	static bool capture(void* p,uint64_t handle,uint64_t serial,uint32_t offset,
		uint32_t (&out)[12]) {
		auto& q=*static_cast<Picture*>(p);
		if (!q.fBusy || !q.fRetained || handle!=id || !serial || serial!=q.fEpoch || offset)
			return false;
		// (-.75,-.75), (.75,-.75), (.75,.75); Z=.5, W=1. No kernel FP.
		constexpr uint32_t vertices[]{
			0xbf400000,0xbf400000,0x3f000000,0x3f800000,
			0x3f400000,0xbf400000,0x3f000000,0x3f800000,
			0x3f400000,0x3f400000,0x3f000000,0x3f800000};
		__builtin_memcpy(out,vertices,sizeof(out));
		return true;
	}
	static constexpr uint64_t id=0x4e313530;
	Platform fPlatform;
	NativeRcsDesktop fDesktop;
	uint32_t fPixels[1024]{};
	uint64_t fEpoch=0;
	RcsSceneKey fScene{};
	bool fBusy=false,fTried=false,fRetained=false,fVerified=false,fConsumed=false;
};
}
class NativeRcsPicture final : public rcs_detail::Picture<NativeRcsPlatform> {};
}
#endif
#endif
