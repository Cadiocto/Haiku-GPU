// SPDX-License-Identifier: MIT
#include "VtdPredecessor.h"

namespace n150_copy {
namespace {
class Walk {
public:
	Walk(uint64_t mask,VtdOldRead read,VtdPredecessor& out)
		: fMask(mask),fRead(read),fOut(out) {}
	VtdPredecessorFailure failure() const { return fFailure; }
	bool root(uint64_t pa,uint8_t supported)
	{
		const auto* r=page(pa);
		if (!r) return false;
		for (size_t i=1;i<512;++i)
			if (r[i]) return reject(VtdPredecessorFailure::RootForeignEntry);
		if (!r[0]) return true; // validated empty, still a retained page
		if (!pointer(r[0],1))
			return reject(VtdPredecessorFailure::RootPointerInvalid);
		const auto* c=page(r[0]&fMask);
		if (!c) return false;
		constexpr unsigned igd=(2u<<3)*2;
		for (size_t i=0;i<512;++i)
			if (i!=igd && i!=igd+1 && c[i])
				return reject(VtdPredecessorFailure::ContextForeignEntry);
		if (!c[igd] && !c[igd+1]) return true;
		// Decode the dormant tree using its own AW, independently of
		// which supported walk will be used by the private domain.
		// TT=0 only. Reject nonzero reserved bits in the AW byte.
		if (c[igd+1]>>24)
			return reject(VtdPredecessorFailure::ReservedContextBits);
		const auto aw=VtdAw(c[igd+1]&0xff);
		if (!pointer(c[igd],1))
			return reject(VtdPredecessorFailure::ContextPointerInvalid);
		if (!vtdSupports(supported,aw))
			return reject(VtdPredecessorFailure::UnsupportedOldAw);
		return node(c[igd]&fMask,aw==VtdAw::Four ? 4 : 3);
	}
private:
	bool reject(VtdPredecessorFailure why)
	{
		if (fFailure==VtdPredecessorFailure::None) fFailure=why;
		return false;
	}
	bool pointer(uint64_t word,uint64_t allowed) const
	{
		return (word&fMask) && (word&allowed) && !(word&~(fMask|allowed));
	}
	const uint64_t* page(uint64_t pa)
	{
		if (!pa || (pa&~fMask)) {
			reject(VtdPredecessorFailure::InvalidPage);
			return nullptr;
		}
		if (fOut.contains(pa)) {
			reject(VtdPredecessorFailure::CycleOrAlias);
			return nullptr;
		}
		if (fOut.count>=VtdPredecessor::maximum) {
			reject(VtdPredecessorFailure::TooManyPages);
			return nullptr;
		}
		auto& slot=fOut.pages[fOut.count];
		if (!fRead.page(fRead.cookie,pa,slot.words)) {
			reject(VtdPredecessorFailure::ReadFailed);
			return nullptr;
		}
		slot.physical=pa;
		++fOut.count;
		return slot.words;
	}
	bool node(uint64_t pa,unsigned level)
	{
		const auto* words=page(pa);
		if (!words) return false;
		// This owner deliberately supports only IOVA bits 38:0.
		// Never follow a link above the retained 39-bit window.
		if (level<1 || level>4)
			return reject(VtdPredecessorFailure::InvalidDepth);
		if (level==4) {
			for (unsigned i=1;i<512;++i)
				if (words[i]) return reject(VtdPredecessorFailure::InvalidEntry);
		}
		for (unsigned i=0;i<(level==4?1u:512u);++i) {
			const auto leaf=words[i];
			if (!leaf) continue;
			if (leaf&(UINT64_C(1)<<7))
				return reject(VtdPredecessorFailure::LargePage);
			// Conservatively reject invalid-only contents, address overflow
			// and write-only legacy entries.
			if (!pointer(leaf,3) || !(leaf&1))
				return reject(VtdPredecessorFailure::InvalidEntry);
			if (level>1 && !node(leaf&fMask,level-1)) return false;
		}
		return true;
	}
	const uint64_t fMask;
	const VtdOldRead fRead;
	VtdPredecessor& fOut;
	VtdPredecessorFailure fFailure=VtdPredecessorFailure::None;
};
}
bool snapshotVtdPredecessor(uint64_t root,unsigned bits,VtdOldRead reader,VtdPredecessor& out,
	uint8_t supported,VtdPredecessorFailure* failure)
{
	out.count=0;
	if (failure) *failure=VtdPredecessorFailure::None;
	if (!root || bits<39 || bits>52 || !reader.page
		|| vtdPreferred(supported)==VtdAw::Invalid) {
		if (failure) *failure=VtdPredecessorFailure::InvalidInput;
		return false;
	}
	Walk walk(((UINT64_C(1)<<bits)-1)&~UINT64_C(4095),reader,out);
	if (walk.root(root,supported)) return true;
	if (failure) *failure=walk.failure();
	out.count=0;
	return false;
}
bool matchVtdPredecessor(const VtdPredecessor& old,VtdOldRead reader,uint64_t* scratch,
	VtdPredecessorFailure* failure)
{
	if (failure) *failure=VtdPredecessorFailure::None;
	if (!reader.page || !scratch || !old.count || old.count>VtdPredecessor::maximum) {
		if (failure) *failure=VtdPredecessorFailure::InvalidInput;
		return false;
	}
	for (size_t i=0;i<old.count;++i) {
		const auto& page=old.pages[i];
		if (!reader.page(reader.cookie,page.physical,scratch)) {
			if (failure) *failure=VtdPredecessorFailure::ReadFailed;
			return false;
		}
		for (unsigned j=0;j<512;++j)
			if (scratch[j]!=page.words[j]) {
				if (failure) *failure=VtdPredecessorFailure::TreeChanged;
				return false;
			}
	}
	return true;
}
}
