// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_MEDIA_FILE_H
#define RENKU_RUN002_RENDER_MEDIA_FILE_H
#include "RenderMediaAbi.h"
#include "RenderVideoEngine.h"
#include "hevc/HevcHcp.h"
#include "media/gmmlib/LinearSurface.h"

namespace n150_media {

// Kernel-only. Discovery and LIMITS take no hardware leases. No new
// public decoder profile is inferred from a queue, reservation or BCS.
struct MediaOffer {
	uint64_t epoch;
	uint32_t serial;
	renku_n150_media_caps caps;
	uint32_t profiles,width,height,targets;
	bool hcp() const { return caps.codecs==RENKU_N150_CODEC_HCP_IP_ONLY; }
#ifdef N150_DESKTOP_TILE_FILE
	static constexpr unsigned vp9=RENKU_VP9_0|RENKU_VP9_2;
	static constexpr unsigned av1=RENKU_AV1_MAIN|RENKU_AV1_MAIN10;
	bool tiles() const { return (profiles&(vp9|av1))!=0; }
	static constexpr unsigned tileCodecs(uint32_t mask) {
		return (mask&vp9 ? RENKU_N150_CODEC_VP9:0u)|(mask&av1 ? RENKU_N150_CODEC_AV1:0u);
	}
#endif
	bool valid(uint32_t file,uint64_t generation) const
	{
		constexpr uint32_t required=RENKU_N150_MEDIA_CONTEXTS|RENKU_N150_MEDIA_GPU_VM
			|RENKU_N150_MEDIA_RETIREMENT|RENKU_N150_MEDIA_DECODE;
		if (!serial || serial!=file || !epoch || epoch!=generation
			|| caps.version!=RENKU_N150_MEDIA_VERSION || caps.size!=sizeof(caps)
			|| caps.pci_identity!=0x46d48086 || caps.pci_subsystem!=0x80391e50
			|| caps.revision || caps.reserved || caps.capabilities!=required
			|| !width || !height || targets>20) return false;
#ifdef N150_DESKTOP_TILE_FILE
		if (tiles()) return !(profiles&~(vp9|av1)) && caps.codecs==tileCodecs(profiles)
			&& targets>=2 && width>=16 && height>=16 && width<=1920 && height<=1088
			&& !((width|height)&7);
#endif
		if (hcp()) return profiles && !(profiles&~(RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10))
			&& width<=3840 && height<=2160 && !(width%8) && !(height%8) && targets>=3;
		return caps.codecs==RENKU_N150_CODEC_AVC_IP_ONLY
			&& profiles==(RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP)
			&& width<=1920 && height<=1088
			&& !(width%16) && !(height%16) && targets>=2;
	}
	bool same(const MediaOffer& o) const
	{
		return epoch==o.epoch && serial==o.serial && !memcmp(&caps,&o.caps,sizeof(caps))
			&& profiles==o.profiles && width==o.width && height==o.height && targets==o.targets;
	}
};

struct MediaChannel {
	void* token;
	VideoEngine* avc;
	HevcHcp* parser;
	// A direct AVC engine call also needs the owning service mutex.
	// Keep it out of the fd's user copies and parser callbacks.
	void* ticket=nullptr;
	bool (*enter)(void*,bool recovery)=nullptr;
	void (*leave)(void*)=nullptr;
#ifdef N150_DESKTOP_TILE_FILE
	using Copy=bool (*)(void*,uint64_t,size_t);
	status_t (*tile)(void*,renku_vld_control&,uintptr_t,Copy,uint8_t*,size_t)=nullptr;
#endif
};

// Service lifetime is held by the render fd. Bind returns a token even
// on partial failure if stop is owed. No user address crosses this API.
// End must be retryable after revocation, with the original token intact
// until all queue, module and parent lease obligations have been met.
struct MediaFileProvider {
	void* cookie;
	bool (*describe)(void*,uint32_t,uint64_t,MediaOffer&);
	status_t (*begin)(void*,const MediaOffer&,const AvcIdrQueue::Binding&,uint32_t,MediaChannel&);
	status_t (*submitHcp)(void*);
	status_t (*waitHcp)(void*,const VideoTag&,uint64_t,VideoCompletion&);
	bool (*readHcp)(void*,const VideoTag&,const LinearSurface&,uint8_t*,size_t);
	status_t (*end)(void*,bool);
	bool query(uint32_t serial,uint64_t epoch,MediaOffer& out) const
	{
		return cookie && describe && begin && end && describe(cookie,serial,epoch,out)
			&& out.valid(serial,epoch) && (!out.hcp() || (submitHcp && waitHcp && readHcp));
	}
};
}
#endif
