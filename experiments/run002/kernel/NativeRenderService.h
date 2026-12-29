// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_NATIVE_RENDER_SERVICE_H
#define RENKU_N150_NATIVE_RENDER_SERVICE_H
#include <module.h>
#include "RenderAbi.h"

#ifdef N150_DESKTOP_SESSION
#include "RenderFrameAbi.h"
namespace n150_copy { struct RcsFileProvider; }
#define RENKU_N150_RENDER_SERVICE "generic/n150_offscreen_review/render_service/v7"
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
#endif
};
extern n150_render_service_info gN150RenderService;
#endif
