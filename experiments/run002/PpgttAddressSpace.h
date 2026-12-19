// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PPGTT_ADDRESS_SPACE_H
#define RENKU_RUN002_PPGTT_ADDRESS_SPACE_H
#include "PrivatePpgtt.h"

namespace n150_copy {
struct VmBinding {
	uint64_t va;
	DmaPage page;
	bool writable;
};
constexpr unsigned kPpgttMaxBindings=128, kPpgttMaxTables=32;

// Real Gen12 4KiB four-level PPGTT image, 39-bit confined low VA range.
// The eventual owner passes separately pinned table pages and BO pages.
// No allocations, writes to active tables, or generic hardware submission.
bool buildAddressSpace(const DmaPage*,unsigned tablePages,const VmBinding*,
	unsigned bindingCount,unsigned pat,const DmaRange* excluded,size_t denied,
	uint64_t& root,unsigned& used);

} // namespace n150_copy
#endif
