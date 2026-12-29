// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_CACHE_H
#define RENKU_RUN002_NATIVE_CACHE_H
#include "PrivatePpgtt.h"
namespace n150_copy {
// x86 CPU cache maintenance on explicitly held, ordinary WB pinned pages.
// No device or GPU cache is flushed by this helper; the engine's ordered
// flush/breadcrumb and the qualified DMA owner are independent requirements.
bool syncPinnedCpuPages(const DmaPage*,size_t count);
bool syncPinnedVtdTables(void*,size_t pages);
#ifdef N150_DESKTOP_SESSION
// Contiguous CPU range of ordinary pinned WB frame pixels, up to 128
// pages. Never pass a page table, a CPU shadow, scanout or MMIO here.
bool syncPinnedFrame(void*,size_t pages);
#endif
}
#endif
