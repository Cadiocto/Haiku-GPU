// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_NATIVE_RENDER_SERVICE_H
#define RENKU_N150_NATIVE_RENDER_SERVICE_H
#include <module.h>
#include "RenderAbi.h"

#ifdef N150_DESKTOP_SESSION
#include "RenderFrameAbi.h"
namespace n150_copy { struct RcsFileProvider; }
#ifdef N150_DESKTOP_MEDIA_FILE
#ifndef N150_DESKTOP_VCS
#error "The private file transport requires the desktop VCS owner"
#endif
namespace n150_media { struct MediaFileProvider; }
#ifdef N150_DESKTOP_LIVE_PORTS
// Use a separately versioned sibling for the optional video callbacks.
// The panel, file driver and service retain precisely the v7 layout.
#define RENKU_N150_RENDER_SERVICE "generic/n150_offscreen_review/render_service/v7"
#define RENKU_N150_MEDIA_PORT "generic/n150_offscreen_review/media_port/v1"
#else
// An experimental table must never be consumed as the shorter v7.
#define RENKU_N150_RENDER_SERVICE "generic/n150_offscreen_review/render_service/media_file/v1"
#endif
#else
#define RENKU_N150_RENDER_SERVICE "generic/n150_offscreen_review/render_service/v7"
#endif
#else
#define RENKU_N150_RENDER_SERVICE "generic/n150_offscreen_review/render_service/v3"
#endif
struct n150_render_service_info {
	module_info info;
	status_t (*execute)(uint64_t client,const n150_render_blt* request,
		const void* source,void* destination);
	status_t (*query)(uint32_t* backendState,int32_t* nativeStatus);
	status_t (*reference)(bool opening)=nullptr;
	status_t (*executeBatch)(uint64_t client,const n150_render_batch* request,
		const void* source,void* destination)=nullptr;
#ifdef N150_DESKTOP_SESSION
	// Only the display publisher owns the session. File descriptors hold
	// revocable client IDs, never the device or a second epoch.
	status_t (*start)(uint64_t publisher);
	status_t (*cloned)(uint64_t publisher);
	status_t (*stop)(uint64_t publisher);
	status_t (*client)(bool opening,uint32_t* serial,bool* delegated);
	// Exact display epoch, or zero. An external file selects one role.
	uint64_t (*clientAccess)(uint32_t serial,bool video);
	status_t (*frame)(uint32_t serial,n150_frame_command& command);
	// A fixed batch or a staging grant cannot implement Iris execution.
	// Keep the table stable across all desktop translation units.
	const n150_copy::RcsFileProvider* rcs=nullptr;
	// Optional policy installed before display publication, stable through
	// final teardown. Runs under the display lock without entering VCS.
	// Authorization is separate from the active video engine generation.
	bool (*allowVideoClient)(int32_t team,uint64_t epoch,uint32_t serial)=nullptr;
#if defined(N150_DESKTOP_MEDIA_FILE) && !defined(N150_DESKTOP_LIVE_PORTS)
	// Optional, immutable, kernel-only. No owner is installed by default.
	const n150_media::MediaFileProvider* media=nullptr;
#endif
#endif
};
extern n150_render_service_info gN150RenderService;
#ifdef N150_DESKTOP_LIVE_PORTS
struct n150_live_media_info {
	module_info info;
	uint32_t version,size;
	const n150_render_service_info* parent;
	const n150_media::MediaFileProvider* file;
};
static_assert(sizeof(n150_render_service_info)==120, "desktop v7 size changed");
static_assert(sizeof(n150_live_media_info)==48, "media port v1 size changed");
extern n150_live_media_info gN150LiveMedia;
#endif
#endif
