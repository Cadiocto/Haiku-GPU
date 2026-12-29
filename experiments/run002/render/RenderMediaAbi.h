// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_MEDIA_ABI_H
#define RENKU_RUN002_RENDER_MEDIA_ABI_H
#include <stdint.h>
/* Native versioned discovery contract. Not DRM ioctl emulation. The current
 * CPU-only buffer_lab deliberately does not implement this query. */
#define RENKU_N150_MEDIA_QUERY UINT32_C(0x4e150020)
#define RENKU_N150_MEDIA_VERSION UINT32_C(1)
#define RENKU_N150_MEDIA_CONTEXTS UINT32_C(1)
#define RENKU_N150_MEDIA_GPU_VM UINT32_C(2)
#define RENKU_N150_MEDIA_RETIREMENT UINT32_C(4)
#define RENKU_N150_MEDIA_DECODE UINT32_C(8)
#define RENKU_N150_CODEC_H264 UINT32_C(1)
#define RENKU_N150_CODEC_HEVC UINT32_C(2)
#define RENKU_N150_CODEC_VP9 UINT32_C(4)
#define RENKU_N150_CODEC_AV1 UINT32_C(8)
/* Exclusive private low-delay qualification bit. Never combine with
 * general codec bits or translate to full H.264 playback support. */
#define RENKU_N150_CODEC_AVC_IP_ONLY UINT32_C(16)
/* Private Main/Main10 IDR+P transport only. No general HEVC bit.
 * Unmodified libva rejects this mask, including in renku-ip mode. */
#define RENKU_N150_CODEC_HCP_IP_ONLY UINT32_C(32)
struct renku_n150_media_caps {
	uint32_t version,size,pci_identity,pci_subsystem;
	uint32_t capabilities,codecs,revision,reserved;
};
#if defined(__cplusplus)
static_assert(sizeof(renku_n150_media_caps)==32);
#elif defined(__STDC_VERSION__) && __STDC_VERSION__>=201112L
_Static_assert(sizeof(struct renku_n150_media_caps)==32,"media ABI");
#endif
#endif
