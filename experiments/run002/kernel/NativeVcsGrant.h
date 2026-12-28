// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_GRANT_H
#define RENKU_RUN002_NATIVE_VCS_GRANT_H
#include <stdint.h>

// Kernel-private fixed six-page transaction. No arbitrary PTE or table
// pointer is exposed. base is the GGTT byte offset, never DMA or CPU.
#define RENKU_VCS_GRANT_ITEM "renku/n150/vcs-grant/v1"
struct n150_vcs_ticket {
	uint64_t epoch,serial;
	uint32_t base,reserved;
};
struct n150_vcs_grant {
	uint32_t version,size;
	bool (*claim)(uint64_t epoch,uint64_t until,n150_vcs_ticket*);
	bool (*install)(const n150_vcs_ticket*,uint64_t iova);
	bool (*bound)(const n150_vcs_ticket*,uint64_t iova);
	bool (*release)(const n150_vcs_ticket*);
};
static_assert(sizeof(n150_vcs_ticket)==24 && sizeof(n150_vcs_grant)==40);
#endif
