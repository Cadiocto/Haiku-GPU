// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_FRAME_CLIENT_H
#define RENKU_N150_FRAME_CLIENT_H

#include "N150TiledRenderer.h"
#include "RenderFrameAbi.h"

namespace n150_render {

// Cumulative counters for the opt-in frame ABI only. attempted includes
// unavailable services. verified counts only receipts accepted after byte
// comparison. Rejection leaves every caller pixel untouched.
struct FrameTraffic {
	// Verified WindowBuffer submissions only. No layer or front writes.
	uint64_t windowMoves=0,windowMoveRects=0,windowMovePixels=0;
	uint64_t windowFills=0,windowCopies=0,windowBatches=0,windowPixels=0;
	uint64_t layerAttempts=0,layerFrames=0,layerPixels=0,layerInput=0;
	// Subset of verified batches. Never count layers, fills or CPU fallback.
	uint64_t moveBatches=0,moveRects=0,movePixels=0;
	uint64_t splitFrames=0,splitRects=0,splitPixels=0;
	// Exact matches against current logical pixels do not issue commands.
	uint64_t keptFrames=0,keptPixels=0;
	// Scratch only. Never count these as hardware or transport bytes.
	uint64_t guardFrames=0,guardBytes=0,clearedBytes=0;
	uint64_t attempted=0,rejected=0,unavailable=0,invalid=0,failed=0;
	// Exact pre-transfer refusals. Time includes local staging and reset.
	// These are a subset of unavailable, never verified work or scanout.
	uint64_t deferred=0,deferredSparse=0,deferredPixels=0,deferredUs=0,deferredMaxUs=0;
	uint64_t controls=0,issued=0,verified=0,fills=0,copies=0,batches=0;
	uint64_t pixels=0,uploaded=0,downloaded=0,committed=0;
	uint64_t generation=0,client=0,source=0,destination=0,submitted=0,completed=0;
};

// Last 120 successful frame requests, not panel presents. Snapshot under
// the overlay lock and sort the snapshot only after unlocking.
struct FrameLatency {
	static constexpr unsigned capacity=120;
	uint64_t count=0,totalUs=0,us[capacity]{};
	struct Report { unsigned n; uint64_t p50,p95,p99,maximum; };
	void add(uint64_t elapsed);
	Report summarize();
};

// Borrowed app_server windows, valid only during the synchronous call.
// The frame command carries coordinates, never the pointers below. COPY
// input is gathered into a private image at its final logical position.
struct WindowReceipt {
	uint64_t generation,client,completed;
	bool deferred;
};
struct WindowBatch {
	Surface view;
	n150_frame_rect rect[N150_FRAME_MAX];
	unsigned count;
	// Optional caller-owned output, valid only during TryWindowBatch.
	WindowReceipt* receipt;
};

struct LayerSource {
	const uint8_t* pixels;
	uint32_t pitch;
};
struct LayerBatch {
	n150_frame_rect rect[N150_FRAME_MAX]{};
	LayerSource source[N150_FRAME_MAX]{};
	unsigned count=0;
	// Visible opaque pieces left to the normal software bands. These
	// counts never enter the frame ABI or the verified-pixel counters.
	unsigned cpuRects=0,cpuPixels=0;
};

// One client per hardware interface. Caller serializes this object, source
// and destination rectangles and the display binding through return.
class FrameClient {
public:
	FrameClient()=default;
	~FrameClient();
	FrameClient(const FrameClient&)=delete;
	FrameClient& operator=(const FrameClient&)=delete;
	bool submit(const DesktopQueue& queue,Surface logical,Surface front,
		unsigned rotation,uint64_t generation,const n150_frame_rect* rects,
		unsigned count,int64_t nowUs,const LayerSource* layers=nullptr,
		const Surface* window=nullptr);
	const FrameTraffic& traffic() const { return fTraffic; }
	const FrameLatency& latency() const { return fLatency; }
	void recordRemainder(const LayerBatch& layers) {
		if (!layers.cpuRects || fKept) return;
		++fTraffic.splitFrames;
		fTraffic.splitRects+=layers.cpuRects;
		fTraffic.splitPixels+=layers.cpuPixels;
	}
	// Never opens a device. A valid acquired binding is mandatory.
	bool qualify(uint32_t operation);
private:
	bool acquire(int64_t nowUs);
	bool fail();
	FrameTraffic fTraffic{};
	FrameLatency fLatency{};
	unsigned fQualified=0;
#ifdef N150_DESKTOP_QUALIFY
	int64_t fNextCheck=0;
#endif
	int fFd=-1;
	// Only a new verified BCS frame can complete a manual engine turn.
	bool fAwaitPeerFrame=false;
	bool fStopped=false;
	bool fScratchClear=false,fKept=false;
	unsigned fLayerCount=0;
	n150_frame_rect fLayerRects[N150_FRAME_MAX]{};
	// Last verified dense COPY or FILL. Tracks both scratch footprints.
	// w==0 invalidates this optimization. Never stores borrowed pointers.
	n150_frame_rect fDenseRect{};
	int64_t fRetry=0;
	uint8_t* fScratch=nullptr;
	uint64_t fDesktop=0;
	// fDesktop identifies a prepared binding, including a deferred batch.
	// Only completed, byte-checked work can advance its qualification epoch.
	uint64_t fCompletedDesktop=0;
	uintptr_t fLogical=0,fFront=0;
	unsigned fRotation=0;
	uint32_t fPitch=0;
};

} // namespace n150_render
#endif
