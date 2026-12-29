// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RCS_GRANT_H
#define RENKU_RUN002_RCS_GRANT_H
#include <stdint.h>

// Kernel-private. No new physical view, no pointer into the PTE page,
// no BCS ticket conversion, no public ioctl. slots[] are ring, engine
// status and 16 contiguous pages of context starting with ppHWSP.
#define RENKU_RCS_GRANT_ITEM "renku/n150/rcs-grant/v1"
struct n150_rcs_ticket {
	uint64_t epoch,serial;
	uint16_t index,slots[18];
	uint16_t reserved;
};
struct n150_rcs_grant {
	uint32_t version,size;
	bool (*claim)(uint64_t epoch,uint64_t until,n150_rcs_ticket*);
	bool (*holds)(const n150_rcs_ticket*,bool recovery);
	// load reads the verified raw word. store with zero revokes this
	// slot and restores its exact original, including nonzero metadata.
	bool (*load)(const n150_rcs_ticket*,unsigned index,uint64_t* word,bool recovery);
	bool (*store)(const n150_rcs_ticket*,unsigned index,uint64_t entry);
	bool (*sync)(const n150_rcs_ticket*,bool recovery);
	bool (*release)(const n150_rcs_ticket*);
};
static_assert(sizeof(n150_rcs_ticket)==56 && sizeof(n150_rcs_grant)==56);
#endif
