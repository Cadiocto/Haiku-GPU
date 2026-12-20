// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VTD_PREDECESSOR_H
#define RENKU_RUN002_VTD_PREDECESSOR_H
#include "VtdSecondLevel.h"
namespace n150_copy {
// Closed subset of a dormant legacy IGD-only table. Data leaves are parsed
// but never followed. The trusted kernel reader validates a PA as reserved
// memory before reading it; this parser does not grant access to any PA.
struct VtdOldPage {
	uint64_t physical;
	uint64_t words[kGpuPage/sizeof(uint64_t)];
};
struct VtdPredecessor {
	static constexpr unsigned maximum=132;
	VtdOldPage pages[maximum];
	size_t count;
	bool contains(uint64_t pa) const {
		for (size_t i=0;i<count;++i) if (pages[i].physical==pa) return true;
		return false;
	}
};
struct VtdOldRead {
	void* cookie;
	bool (*page)(void*,uint64_t,uint64_t*);
};
bool snapshotVtdPredecessor(uint64_t root,unsigned hostBits,VtdOldRead,VtdPredecessor&,
	uint8_t supported=kVtdThree);
bool matchVtdPredecessor(const VtdPredecessor&,VtdOldRead,uint64_t* scratch);
}
#endif
