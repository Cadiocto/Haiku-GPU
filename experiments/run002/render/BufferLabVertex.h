// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_BUFFER_LAB_VERTEX_H
#define RENKU_RUN002_BUFFER_LAB_VERTEX_H
#include <stdint.h>

// Kernel-side adapter for a retained BufferLab open. Never pass a user
// pointer or opaque client cookie here. The owner supplies the session.
bool n150_lab_copy_vertex(void* cookie,uint64_t handle,uint64_t serial,uint32_t offset,
	uint32_t (&words)[12]);

#endif
