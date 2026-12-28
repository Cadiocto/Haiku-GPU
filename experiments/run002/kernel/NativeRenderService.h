// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_NATIVE_RENDER_SERVICE_H
#define RENKU_N150_NATIVE_RENDER_SERVICE_H
#include <module.h>
#include "RenderAbi.h"

#define RENKU_N150_RENDER_SERVICE "generic/n150_offscreen_review/render_service/v3"
struct n150_render_service_info {
	module_info info;
	status_t (*execute)(uint64_t client,const n150_render_blt* request,
		const void* source,void* destination);
	status_t (*query)(uint32_t* backendState,int32_t* nativeStatus);
	status_t (*reference)(bool opening)=nullptr;
	status_t (*executeBatch)(uint64_t client,const n150_render_batch* request,
		const void* source,void* destination)=nullptr;
};
extern n150_render_service_info gN150RenderService;
#endif
