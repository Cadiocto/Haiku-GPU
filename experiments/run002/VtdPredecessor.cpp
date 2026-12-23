// SPDX-License-Identifier: MIT
#include "VtdPredecessor.h"

namespace n150_copy {
namespace {
constexpr uint64_t kSnoop=UINT64_C(1)<<11;
constexpr uint64_t kPageSize=UINT64_C(1)<<7;

class Walk {
public:
	Walk(uint64_t mask,uint64_t reservedHigh,VtdOldRead read,
		VtdPredecessor& out,VtdPredecessorCaps caps)
		: fMask(mask),fReservedHigh(reservedHigh),fRead(read),fOut(out),fCaps(caps) {}
	VtdPredecessorFailure failure() const { return fFailure; }
	bool root(uint64_t pa)
	{
		const auto* r=page(pa);
		if (!r) return false;
		for (size_t i=1;i<512;++i) {
			if (r[i]) {
				locate(5,unsigned(i));
				return reject(VtdPredecessorFailure::RootForeignEntry);
			}
		}
		if (!r[0]) return true;
		if (!rootPointer(r[0]))
			return reject(VtdPredecessorFailure::RootPointerInvalid);
		const auto* c=page(r[0]&fMask);
		if (!c) return false;
		constexpr unsigned igd=(2u<<3)*2;
		for (size_t i=0;i<512;++i) {
			if (i!=igd && i!=igd+1 && c[i]) {
				locate(0,unsigned(i));
				return reject(VtdPredecessorFailure::ContextForeignEntry);
			}
		}
		if (!c[igd] && !c[igd+1]) return true;
		if (c[igd+1]>>24)
			return reject(VtdPredecessorFailure::ReservedContextBits);
		const auto aw=VtdAw(c[igd+1]&0xff);
		if (!rootPointer(c[igd]))
			return reject(VtdPredecessorFailure::ContextPointerInvalid);
		if (!vtdSupports(fCaps.supportedWalks,aw))
			return reject(VtdPredecessorFailure::UnsupportedOldAw);
		return node(c[igd]&fMask,aw==VtdAw::Four ? 4 : 3);
	}
private:
	void locate(unsigned level,unsigned index)
	{
		fOut.failureLevel=uint8_t(level);
		fOut.failureIndex=uint16_t(index);
	}
	bool reject(VtdPredecessorFailure why)
	{
		if (fFailure==VtdPredecessorFailure::None) fFailure=why;
		return false;
	}
	bool rootPointer(uint64_t word) const
	{
		return (word&fMask) && (word&1) && !(word&~(fMask|UINT64_C(1)));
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
	bool commonEntry(uint64_t word) const
	{
		// Bit 62 and bits 51:HAW are reserved zero; 63 and 61:52 are ignored.
		return !(word&fReservedHigh);
	}
	bool secondLevelPointer(uint64_t word) const
	{
		// Pointer format: bit 11 and PS bit 7 are reserved zero. R/W are
		// independent permissions; this conservative tree profile requires
		// a nonzero, aligned table-page address.
		return commonEntry(word) && !(word&(kSnoop|kPageSize)) && (word&fMask)!=0;
	}
	bool secondLevelLeaf(uint64_t word,unsigned pageShift) const
	{
		if (!commonEntry(word) || (!fCaps.snoopControl && (word&kSnoop)))
			return false;
		// For large leaves, [pageShift-1:12] are reserved zero. For 4-KiB
		// leaves the mask is empty. In legacy TTM=00, IPAT/EMT are ignored.
		// SS-PTE bit 7 is ignored and is never the PS selector.
		const uint64_t alignmentMask=((UINT64_C(1)<<pageShift)-1)
			&~UINT64_C(0xfff);
		return !(word&alignmentMask);
	}
	bool node(uint64_t pa,unsigned level)
	{
		if (level<1 || level>4)
			return reject(VtdPredecessorFailure::InvalidDepth);
		const auto* words=page(pa);
		if (!words) return false;
		if (level==4) {
			for (unsigned i=1;i<512;++i) {
				if (words[i]) {
					locate(level,i);
					return reject(VtdPredecessorFailure::InvalidEntry);
				}
			}
		}
		const unsigned limit=level==4 ? 1u:512u;
		for (unsigned i=0;i<limit;++i) {
			const uint64_t entry=words[i];
			if (!entry) continue;
			// R=W=0 makes a second-stage entry inactive: hardware neither
			// dereferences its address nor maps a leaf. Do not read or retain
			// a subtree behind such an entry, even if it has stale bits.
			if (!(entry&UINT64_C(3))) continue;
			locate(level,i);
			if (level==4) {
				if (!secondLevelPointer(entry))
					return reject(VtdPredecessorFailure::InvalidEntry);
				if (!node(entry&fMask,3)) return false;
				continue;
			}
			if (level==3 && (entry&kPageSize)) {
				if (!(fCaps.largePages&2))
					return reject(VtdPredecessorFailure::LargePage);
				if (!secondLevelLeaf(entry,30))
					return reject(VtdPredecessorFailure::InvalidEntry);
				continue;
			}
			if (level==2 && (entry&kPageSize)) {
				if (!(fCaps.largePages&1))
					return reject(VtdPredecessorFailure::LargePage);
				if (!secondLevelLeaf(entry,21))
					return reject(VtdPredecessorFailure::InvalidEntry);
				continue;
			}
			if (level==1) {
				if (!secondLevelLeaf(entry,12))
					return reject(VtdPredecessorFailure::InvalidEntry);
				continue;
			}
			if (!secondLevelPointer(entry))
				return reject(VtdPredecessorFailure::InvalidEntry);
			if (!node(entry&fMask,level-1)) return false;
		}
		return true;
	}
	const uint64_t fMask;
	const uint64_t fReservedHigh;
	const VtdOldRead fRead;
	VtdPredecessor& fOut;
	const VtdPredecessorCaps fCaps;
	VtdPredecessorFailure fFailure=VtdPredecessorFailure::None;
};
}

bool snapshotVtdPredecessor(uint64_t root,unsigned bits,VtdOldRead reader,
	VtdPredecessor& out,VtdPredecessorCaps caps,VtdPredecessorFailure* failure)
{
	out.count=0;
	out.failureLevel=0;
	out.failureIndex=0;
	if (failure) *failure=VtdPredecessorFailure::None;
	if (!root || bits<39 || bits>52 || !reader.page
		|| vtdPreferred(caps.supportedWalks)==VtdAw::Invalid
		|| caps.largePages>3 || caps.largePages==2) {
		if (failure) *failure=VtdPredecessorFailure::InvalidInput;
		return false;
	}
	const uint64_t hostLimit=UINT64_C(1)<<bits;
	const uint64_t mask=(hostLimit-1)&~UINT64_C(4095);
	const uint64_t reservedHigh=(UINT64_C(1)<<62)
		| (((UINT64_C(1)<<52)-1)&~(hostLimit-1));
	Walk walk(mask,reservedHigh,reader,out,caps);
	if (walk.root(root)) return true;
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
