// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_MMIO_PAGE_H
#define RENKU_RUN002_NATIVE_MMIO_PAGE_H
#include <stdint.h>
namespace n150_copy {
// Translate a BAR-relative dword register into a 4-KiB mapping index.
// registerOffset is an absolute BAR offset; pageOffset is the BAR offset
// represented by the mapped virtual base. Misalignment, underflow and
// cross-page accesses are rejected before any volatile access occurs.
inline bool nativeMmioDwordIndex(uint32_t pageOffset,uint32_t registerOffset,
	uint32_t pageBytes,unsigned& index)
{
	if (pageBytes<sizeof(uint32_t) || (pageBytes&(pageBytes-1))
		|| (pageOffset&(pageBytes-1)) || (registerOffset&3)
		|| registerOffset<pageOffset)
		return false;
	const uint32_t within=registerOffset-pageOffset;
	if (within>pageBytes-sizeof(uint32_t)) return false;
	index=within/sizeof(uint32_t);
	return true;
}
}
#endif
