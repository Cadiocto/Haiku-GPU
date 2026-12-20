// SPDX-License-Identifier: MIT
#include "VtdPredecessor.h"

namespace n150_copy {
namespace {
class Walk {
public:
	Walk(uint64_t mask,VtdOldRead read,VtdPredecessor& out)
		: fMask(mask),fRead(read),fOut(out) {}
	bool root(uint64_t pa)
	{
		const auto* r=page(pa);
		if (!r) return false;
		for (size_t i=1;i<512;++i) if (r[i]) return false;
		if (!r[0]) return true; // validated empty, still a retained page
		if (!pointer(r[0],1)) return false;
		const auto* c=page(r[0]&fMask);
		if (!c) return false;
		constexpr unsigned igd=(2u<<3)*2;
		for (size_t i=0;i<512;++i)
			if (i!=igd && i!=igd+1 && c[i]) return false;
		if (!c[igd] && !c[igd+1]) return true;
		// Legacy second-level, 39-bit AGAW, TT=0. Only DID and AW
		// may be nonzero in the second word.
		if (!pointer(c[igd],1) || (c[igd+1]&0xff)!=1
			|| (c[igd+1]>>24)) return false;
		return node(c[igd]&fMask,3);
	}
private:
	bool pointer(uint64_t word,uint64_t allowed) const
	{
		return (word&fMask) && (word&allowed) && !(word&~(fMask|allowed));
	}
	const uint64_t* page(uint64_t pa)
	{
		if (!pa || (pa&~fMask) || fOut.count>=VtdPredecessor::maximum
			|| fOut.contains(pa)) return nullptr;
		auto& slot=fOut.pages[fOut.count];
		if (!fRead.page(fRead.cookie,pa,slot.words)) return nullptr;
		slot.physical=pa;
		++fOut.count;
		return slot.words;
	}
	bool node(uint64_t pa,unsigned level)
	{
		const auto* words=page(pa);
		if (!words) return false;
		for (unsigned i=0;i<512;++i) {
			const auto leaf=words[i];
			if (!leaf) continue;
			// Conservatively reject superpages, invalid-only contents,
			// address overflow and write-only legacy entries.
			if (!pointer(leaf,3) || !(leaf&1)) return false;
			if (level>1 && !node(leaf&fMask,level-1)) return false;
		}
		return true;
	}
	const uint64_t fMask;
	const VtdOldRead fRead;
	VtdPredecessor& fOut;
};
}
bool snapshotVtdPredecessor(uint64_t root,unsigned bits,VtdOldRead reader,VtdPredecessor& out)
{
	out.count=0;
	if (!root || bits<39 || bits>52 || !reader.page) return false;
	Walk walk(((UINT64_C(1)<<bits)-1)&~UINT64_C(4095),reader,out);
	if (walk.root(root)) return true;
	out.count=0;
	return false;
}
bool matchVtdPredecessor(const VtdPredecessor& old,VtdOldRead reader,uint64_t* scratch)
{
	if (!reader.page || !scratch || !old.count || old.count>VtdPredecessor::maximum) return false;
	for (size_t i=0;i<old.count;++i) {
		const auto& page=old.pages[i];
		if (!reader.page(reader.cookie,page.physical,scratch)) return false;
		for (unsigned j=0;j<512;++j)
			if (scratch[j]!=page.words[j]) return false;
	}
	return true;
}
}
