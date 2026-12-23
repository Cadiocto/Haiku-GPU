// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VTD_PREDECESSOR_H
#define RENKU_RUN002_VTD_PREDECESSOR_H
#include "VtdSecondLevel.h"
namespace n150_copy {
struct VtdOldPage {
	uint64_t physical;
	uint64_t words[kGpuPage/sizeof(uint64_t)];
};
struct VtdPredecessorCaps {
	uint8_t supportedWalks=0;
	uint8_t largePages=0;
	bool snoopControl=false;
};
struct VtdPredecessor {
	static constexpr unsigned maximum=132;
	VtdOldPage pages[maximum];
	size_t count;
	uint8_t failureLevel=0;
	uint16_t failureIndex=0;
	bool contains(uint64_t pa) const {
		for (size_t i=0;i<count;++i) if (pages[i].physical==pa) return true;
		return false;
	}
};
struct VtdOldRead {
	void* cookie;
	bool (*page)(void*,uint64_t,uint64_t*);
};
enum class VtdPredecessorFailure : uint32_t {
	None, InvalidInput, InvalidPage, ReadFailed, CycleOrAlias, TooManyPages,
	InvalidDepth, RootForeignEntry, RootPointerInvalid, ContextForeignEntry,
	ContextPointerInvalid, UnsupportedOldAw, ReservedContextBits,
	LargePage, InvalidEntry, TreeChanged
};
bool snapshotVtdPredecessor(uint64_t root,unsigned hostBits,VtdOldRead,VtdPredecessor&,
	VtdPredecessorCaps,VtdPredecessorFailure* failure=nullptr);
inline bool snapshotVtdPredecessor(uint64_t root,unsigned hostBits,VtdOldRead reader,
	VtdPredecessor& out,uint8_t supported=kVtdThree,
	VtdPredecessorFailure* failure=nullptr)
{
	return snapshotVtdPredecessor(root,hostBits,reader,out,
		VtdPredecessorCaps{supported,0,false},failure);
}
bool matchVtdPredecessor(const VtdPredecessor&,VtdOldRead,uint64_t* scratch,
	VtdPredecessorFailure* failure=nullptr);
}
#endif
