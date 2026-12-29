// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_HEVC_BATCH_H
#define RENKU_RUN002_HEVC_BATCH_H
#include "HevcHcp.h"

namespace n150_media {

// Gen12LP, exclusive single-pipe VCS0. See Mesa genX_cmd_video.c
// anv_h265_decode_video, gen120.xml and Intel media-driver 24.4.4.
// Source is the kernel's immutable parser front, never a caller's batch.
// The owner qualifies the power-well policy and prefetch WA per stepping.
struct HevcBatch {
	static constexpr unsigned idrWords=5+2+3+1+7+1+10+121+29+360+41+13+3+3+2+5+1;
	static constexpr unsigned pWords=idrWords+18;
	static_assert(pWords*4<HevcAddresses::page);

	// Encode into detached memory, or compare the entire image in place
	// after cache synchronization. Never chase pointers supplied by the GPU.
	static unsigned image(const HevcHcp& queue,uint64_t serial,bool disablePrefetch,
		uint32_t* batch,unsigned capacity,bool verify)
	{
		const auto* f=queue.front();
		if (!f || !serial || !batch || uintptr_t(batch)%4
			|| capacity<(f->refCount ? pWords:idrWords)) return 0;
		unsigned at=0;
		bool same=true;
		const auto word=[&](uint32_t value) {
			if (verify) same&=static_cast<const volatile uint32_t*>(batch)[at]==value;
			else batch[at]=value;
			++at;
		};
		const auto packet=[&](const auto& words) {
			for (auto value:words) word(value);
		};
		const uint32_t start[]={
			0x13000083,0,0,0,0, // MI_FLUSH_DW invalidate video pipeline
			0x0e800000,0x03000100, // MI_FORCE_WAKEUP HEVC
			0x738a0001,1,0, // VD_CONTROL_STATE initialization
			0x68000100 // MFX_WAIT
		};
		packet(start);
		word(f->pipe[0]);
		word(f->pipe[1]|(disablePrefetch ? 1u<<18:0));
		for (unsigned i=2;i<7;++i) word(f->pipe[i]);
		word(0x68000100);
		packet(f->surface);
		packet(f->refSurface);
		packet(f->addresses.pipe);
		packet(f->addresses.indirect);
		for (const auto& qm:f->qm) packet(qm);
		packet(f->picture);
		packet(f->slice);
		if (f->refCount) packet(f->ref);
		packet(f->bsd);
		const uint32_t finish[]={
			0x738a0001,0,4, // VD_CONTROL_STATE implicit flush
			0x77800000,0x10011, // HEVC flush, HEVC and message parser done
			0x13004083,f->addresses.spans[HevcAddresses::Stamp].va,0,
			uint32_t(serial),uint32_t(serial>>32),0x05000000
		};
		packet(finish);
		return same && at==(f->refCount ? pWords:idrWords) ? at:0;
	}
};
}
#endif
