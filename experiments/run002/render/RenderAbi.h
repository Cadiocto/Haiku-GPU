// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_RENDER_ABI_H
#define RENKU_N150_RENDER_ABI_H
#include <stdint.h>
#include <stddef.h>

#define RENKU_N150_RENDER_DEVICE "/dev/misc/n150_render"
enum : uint32_t {
	N150_RENDER_VERSION=1,
	N150_RENDER_BATCH_VERSION=2,
	N150_RENDER_MAX_BATCH=16,
	N150_RENDER_CONTROL=0x4e150010,
	N150_RENDER_CHUNK=4096,
	N150_RENDER_SURFACE_BYTES=8192,
	N150_RENDER_MAX_WIDTH=64,
	N150_RENDER_MAX_HEIGHT=32,
	N150_RENDER_MAX_PITCH=256,
	N150_RENDER_FORMAT_XRGB8888=1,
	N150_RENDER_BLT_FILL=1,
	N150_RENDER_BLT_COPY=2
};
enum : uint32_t {
	N150_RENDER_QUERY=0,N150_RENDER_ALLOC=1,N150_RENDER_WRITE=2,
	N150_RENDER_READ=3,N150_RENDER_FREE=4,N150_RENDER_FILL=5,N150_RENDER_COPY=6,
	N150_RENDER_BATCH=7
};
enum : uint32_t {
	N150_RENDER_CAP_SURFACES=1u<<0,N150_RENDER_CAP_FILL=1u<<1,
	N150_RENDER_CAP_COPY=1u<<2,N150_RENDER_CAP_XRGB8888=1u<<3,
	N150_RENDER_CAP_BATCH=1u<<4
};
enum : uint32_t {
	N150_RENDER_BACKEND_NOT_STARTED=0,N150_RENDER_BACKEND_READY=1,
	N150_RENDER_BACKEND_BLOCKED=2,N150_RENDER_BACKEND_QUARANTINED=3
};

// ABI v1 carries no user virtual address, physical address, DMA address,
// pointer, MMIO selector or executable command buffer.
struct n150_render_blt {
	uint32_t version,operation,format,width,height;
	uint32_t sourcePitch,destinationPitch,sourceOffset,destinationOffset;
	uint32_t sourceBytes,destinationBytes,color,reserved;
};
static_assert(sizeof(n150_render_blt)==52,"render BLT ABI v1");

// Operation 7 uses command version 2. Embedded BLTs retain v1 geometry.
// All commands share one destination and at most one read-only source.
struct n150_render_batch {
	uint32_t count;
	n150_render_blt jobs[N150_RENDER_MAX_BATCH];
};
static_assert(sizeof(n150_render_batch)==836 && sizeof(n150_render_batch)<=N150_RENDER_CHUNK);

struct n150_render_command {
	uint32_t version,operation,size,offset;
	uint64_t source,destination;
	n150_render_blt blt;
	uint32_t capabilities,backendState,reserved;
	uint8_t data[N150_RENDER_CHUNK];
};
static_assert(sizeof(n150_render_command)==4192,"render command ABI v1");

inline bool n150_render_valid_surface_desc(const n150_render_blt& d)
{
	return d.version==N150_RENDER_VERSION && d.operation==0
		&& d.format==N150_RENDER_FORMAT_XRGB8888
		&& d.width && d.width<=N150_RENDER_MAX_WIDTH
		&& d.height && d.height<=N150_RENDER_MAX_HEIGHT
		&& d.sourcePitch==0 && d.sourceOffset==0 && d.sourceBytes==0
		&& d.destinationPitch>=d.width*4
		&& d.destinationPitch<=N150_RENDER_MAX_PITCH && !(d.destinationPitch&3)
		&& uint64_t(d.destinationPitch)*d.height<=N150_RENDER_SURFACE_BYTES
		&& d.destinationBytes==N150_RENDER_SURFACE_BYTES
		&& d.color==0 && d.reserved==0;
}
inline bool n150_render_rect_fits(uint32_t offset,uint32_t pitch,
	uint32_t width,uint32_t height,uint32_t surfaceWidth,uint32_t surfaceHeight)
{
	if(!pitch || pitch>N150_RENDER_MAX_PITCH || !width || !height
		|| !surfaceWidth || !surfaceHeight || pitch%4)
		return false;
	const uint32_t row=offset/pitch;
	const uint32_t columnBytes=offset%pitch;
	if(columnBytes%4) return false;
	const uint32_t column=columnBytes/4;
	return row<surfaceHeight && height<=surfaceHeight-row
		&& column<surfaceWidth && width<=surfaceWidth-column
		&& uint64_t(pitch)*surfaceHeight<=N150_RENDER_SURFACE_BYTES;
}
#endif
