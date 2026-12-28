// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_VERTEX_H
#define RENKU_RUN002_RENDER_VERTEX_H
#include <stdint.h>

// Kernel-side bridge for the owner of a retained render session. No new
// ioctl. Only a synchronous snapshot of 12 words leaves the render driver.
// The BO, its mappings and its contents remain under the session mutex.
uint64_t n150_render_vertex_serial(void* session,uint64_t handle);
bool n150_render_copy_vertex(void* session,uint64_t handle,uint64_t serial,
	uint32_t offset,uint32_t (&words)[12]);

#endif
