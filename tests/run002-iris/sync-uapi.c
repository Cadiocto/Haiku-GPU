// SPDX-License-Identifier: MIT
// Both include orders must use the same encodings as the pinned DRM port.
#ifndef __HAIKU__
#error "test requires the Haiku branches of the DRM UAPI headers"
#endif
#if REVERSE
#include "drm-uapi/drm.h"
#include "drm-uapi/dma-buf.h"
#include "drm-uapi/sync_file.h"
#else
#include "drm-uapi/sync_file.h"
#include "drm-uapi/dma-buf.h"
#include "drm-uapi/drm.h"
#endif
#ifndef __cplusplus
#define static_assert _Static_assert
#endif
static_assert(SYNC_IOC_MERGE == 0xc0303e03u, "MERGE");
static_assert(SYNC_IOC_FILE_INFO == 0xc0383e04u, "FILE_INFO");
static_assert(DMA_BUF_IOCTL_EXPORT_SYNC_FILE == 0xc0086202u, "EXPORT");
static_assert(DMA_BUF_IOCTL_IMPORT_SYNC_FILE == 0x40086203u, "IMPORT");
