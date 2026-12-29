// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_VIDEO_ENGINE_H
#define RENKU_RUN002_RENDER_VIDEO_ENGINE_H
#include "NativeRenderService.h"
#include "RenderAvcMfx.h"

// Private IDR and low-delay qualification only. Slice carries three L0 weight
// pairs in the matching v3 kernel module. MEDIA_QUERY H264 stays off.
#define RENKU_N150_VCS_IDR "generic/n150_offscreen_review/vcs_avc_idr/v3"
namespace n150_media {

struct VideoTag {
	uint64_t owner,context,sequence;
	uint32_t target;
	bool equals(const VideoTag& t) const
	{
		return owner==t.owner && context==t.context && sequence==t.sequence && target==t.target;
	}
};
struct VideoCompletion {
	VideoTag tag;
	uint32_t result;
};
struct VideoView {
	VideoTag tag;
	const uint8_t* base;
	size_t bytes,uv;
	uint32_t pitch;
	bool tileY=false;

	// Caller validates both padded spans and the tile pitch first.
	void unpackYTileLine(uint8_t* dst,size_t width,size_t line,bool chroma) const
	{
		const auto* src=base+(chroma ? uv:0)+line/32*pitch*32+(line%32)*16;
		for (size_t x=0;x<width;x+=16) memcpy(dst+x,src+(x/16)*512,16);
	}
};

// Owned by the same module as render_service. The provider must revalidate
// the binding and VT-d lease on every call. No user pointer crosses this
// interface. The provider copies all input synchronously into its own VM,
// and pins the completed NV12 view through its next operation on
// that context. unbind is idempotent and can only succeed after retirement.
struct VideoEngine {
	module_info info;
	// Discovery cannot arm the GPU. Only a qualified 46D4 owner may
	// return a nonzero, stable lifetime token for this exact service.
	uint64_t (*generation)(const n150_render_service_info*);
	status_t (*bind)(uint64_t generation,const AvcIdrQueue::Binding&);
	status_t (*submit)(uint64_t generation,const AvcIdrQueue::Frame&,
		const AvcMfx&,const uint8_t* nal);
	status_t (*wait)(uint64_t generation,const VideoTag&,uint64_t ns,VideoCompletion&);
	status_t (*view)(uint64_t generation,const VideoTag&,VideoView&);
	status_t (*unbind)(uint64_t generation,uint64_t owner,uint64_t context);
	bool (*lowDelay)(uint64_t generation)=nullptr;
};

}
#endif
