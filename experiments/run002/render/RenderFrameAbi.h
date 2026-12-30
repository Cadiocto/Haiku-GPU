// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_RENDER_FRAME_ABI_H
#define RENKU_N150_RENDER_FRAME_ABI_H

#include <stdint.h>

enum : uint32_t {
	N150_FRAME_CONTROL=0x4e150011,
	N150_FRAME_VERSION=1,
	N150_FRAME_ACQUIRE=1,
	N150_FRAME_EXEC=2,
	N150_FRAME_REGIONS=3,
	// Response only, never a request. A peer owns the engine interval.
	N150_FRAME_DEFERRED=0x10004,
	// Response only. A fixed peer was refused before pause or LOAD.
	N150_FRAME_NOT_STARTED=0x10005,
	N150_FRAME_VCS_IDR=0x10001,
	N150_FRAME_RCS_DRAW=0x10002,
	N150_FRAME_VCS_IP=0x10003,
	// Terminal operation, authenticated through the existing desktop FD.
	N150_FRAME_FINISH=0x10006,
	N150_FRAME_HEVC_MAIN=0x10007,
	N150_FRAME_HEVC_MAIN10=0x10008,
	N150_FRAME_VP9_0=0x10009,
	N150_FRAME_VP9_2=0x1000a,
	N150_FRAME_FILL=1,
	N150_FRAME_COPY=2,
	N150_FRAME_WIDTH=1920,
	N150_FRAME_HEIGHT=1200,
	N150_FRAME_PITCH=N150_FRAME_WIDTH*4,
	N150_FRAME_BYTES=N150_FRAME_PITCH*N150_FRAME_HEIGHT,
	N150_FRAME_MAX=16
};

// Coordinates in pixels. All COPY rectangles use the same immutable
// source. All destinations within a submission must be disjoint.
struct n150_frame_rect {
	uint32_t x,y,w,h,fromX,fromY,color,op;
};

// ACQUIRE takes only version/operation. It returns nonzero generation,
// client and two distinct opaque handles. completed starts at zero.
// EXEC requires the exact binding, completed=last, submitted=last+1,
// count in [1,16] and zero unused entries. input/output are disjoint
// user buffers of exactly N150_FRAME_BYTES. The kernel copies them,
// never maps them for GPU access. All addresses are process-relative.
// REGIONS uses the same bounds, pitch and ownership. Only COPY sources
// are read. Only destination spans are written, after full kernel pixel
// verification. On failure discard the entire output, including any rows
// already returned. EXEC remains the full-frame compatibility operation.
// Success echoes the request with completed=submitted and verified=1.
// REGIONS may instead echo the unmodified request with operation set
// to DEFERRED, verified=0 and submitted=0. This means no transfer,
// sequence increment or engine work took place. Render this damage on
// CPU. Only the next fresh frame may reuse the unconsumed number.
// A failed or ambiguous operation invalidates the client's stream.
// VCS_IDR or VCS_IP (one per epoch) and RCS_DRAW are private tests on an acquired
// frame fd. Supply version, operation, generation, client, handles and last
// completed. All other fields must be zero. Success sets only verified.
// close(fd) releases the pair. This interface has no address selectors
// for MMIO, physical memory, command buffers or device virtual memory.
struct n150_frame_command {
	uint32_t version,operation,count,verified;
	uint64_t generation,client,source,destination;
	uint64_t submitted,completed,input,output;
	n150_frame_rect rect[N150_FRAME_MAX];
};

static_assert(sizeof(n150_frame_rect)==32,"N150 frame rectangle v1");
static_assert(sizeof(n150_frame_command)==592,"N150 frame ioctl v1");
#endif
