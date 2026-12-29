// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_MEDIA_VLD_H
#define RENKU_RUN002_RENDER_MEDIA_VLD_H
#include <stdint.h>

// Fixed x86_64 wire format. Discovery v1 remains unchanged. This control
// requires a separate qualified video owner. BCS-only returns NOT_SUPPORTED.
// User addresses below are synchronous copyin/copyout spans, never GPU VAs.
// The kernel must snapshot and validate every VLD object, including embedded
// VA target indices, before constructing its own private VDBox commands.
// No user mapping or pointer may survive the call, including on failure.
#define RENKU_N150_MEDIA_VLD UINT32_C(0x4e150021)
#define RENKU_VLD_ABI UINT32_C(0x00011601) /* VA 1.22, protocol 1 */
#define RENKU_VLD_MAX_TARGETS 64u
#define RENKU_VLD_MAX_PARTS 256u
#define RENKU_VLD_MAX_BYTES (16u*1024u*1024u)
enum renku_vld_op {
	RENKU_VLD_LIMITS=1, RENKU_VLD_BIND, RENKU_VLD_SUBMIT,
	RENKU_VLD_WAIT, RENKU_VLD_READ, RENKU_VLD_UNBIND
};
enum renku_vld_result {
	RENKU_VLD_OK=1, RENKU_VLD_PENDING, RENKU_VLD_VISIBLE, RENKU_VLD_RETIRED_ERROR
};
enum renku_vld_profile {
	RENKU_AVC_BASE=1, RENKU_AVC_MAIN=2, RENKU_AVC_HIGH=4,
	RENKU_HEVC_MAIN=8, RENKU_HEVC_MAIN10=16,
	RENKU_VP9_0=32, RENKU_VP9_2=64,
	RENKU_AV1_MAIN=128, RENKU_AV1_MAIN10=256,
	// Diagnostic profiles only. Neither implies general H.264 playback.
	RENKU_AVC_HIGH_IDR=512, RENKU_AVC_HIGH_IP=1024
};
struct renku_vld_part {
	uint64_t address;
	uint32_t type, bytes;
};
struct renku_vld_request {
	uint32_t abi,size,op,reserved;
	uint64_t owner,context,sequence,timeout_ns;
	uint32_t profile,width,height,target;
	uint64_t address;
	uint32_t count,bytes;
};
struct renku_vld_reply {
	uint64_t owner,context,sequence;
	uint32_t target,result,profiles,max_width,max_height,bytes;
};
struct renku_vld_control {
	struct renku_vld_request in;
	struct renku_vld_reply out;
};
#ifdef __cplusplus
static_assert(sizeof(renku_vld_part)==16 && sizeof(renku_vld_request)==80
	&& sizeof(renku_vld_reply)==48 && sizeof(renku_vld_control)==128);
#endif
#endif
