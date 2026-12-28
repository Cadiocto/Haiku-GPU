// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_PINNED_COPY_MEMORY_H
#define RENKU_N150_PINNED_COPY_MEMORY_H
#include "PrivatePpgtt.h"

namespace n150_copy {
// A separate, non-publishing RenkuOS kernel component. The DMA owner must
// establish physical-to-device translation and retention; a PCI BAR, a CPU
// physical address, or a software guess cannot authorize DMA.
#ifdef N150_DESKTOP_SESSION
struct PinnedCopyMemory;
struct DesktopFrames;
#endif
struct DmaOwner {
	void* cookie;
	bool (*hold)(void*);
	// Only map under the retained domain; never install/replace an IOVA
	// belonging to another device, firmware, or the display.
	bool (*mapPinnedPage)(void*, uint64_t physical, uint64_t& deviceAddress);
	// False retains the lease and all not-yet-revoked mappings for retry.
	bool (*drop)(void*);
	// Mandatory for publishable CopyJob paths. A false result invalidates
	// an in-flight job; the buffers cannot be released on this observation.
	bool (*stillUsable)(void*) = nullptr;
	// Optional transactional seal after every page is staged, before any GGTT write.
	bool (*seal)(void*) = nullptr;
	// Optional second-level access; older identity backends keep existing
	// command/PPGTT validation and bytewise source verification.
	bool (*mapPinnedPageAccess)(void*,uint64_t physical,uint64_t& deviceAddress,
		bool writable) = nullptr;
#ifdef N150_DESKTOP_SESSION
	bool (*extend)(void*,PinnedCopyMemory&,unsigned pat)=nullptr;
#endif
};
// Host and bus addresses are not interchangeable under translation.
struct AddressRestrictions {
	const DmaRange* ranges;
	size_t count;
	uint64_t limit; // exclusive, power of two, proved by the native owner
};
struct CopyMemoryPolicy {
	AddressRestrictions host;
	AddressRestrictions device;
};
inline bool validRestrictions(AddressRestrictions r, uint64_t maximum)
{
	if (!r.ranges || !r.count || r.count > 64 || r.limit < (UINT64_C(1) << 32)
		|| r.limit > maximum || (r.limit & (r.limit - 1)))
		return false;
	for (size_t j = 0; j < r.count; ++j) {
		const auto& x = r.ranges[j];
		if (!x.bytes || x.start >= r.limit || x.bytes > r.limit - x.start)
			return false;
	}
	return true;
}
inline bool validCopyMemoryPolicy(const CopyMemoryPolicy& p)
{
	return validRestrictions(p.host,UINT64_C(1) << 52)
		&& validRestrictions(p.device,kVaLimit);
}
constexpr unsigned kGlobalPages = 7; // ring, HWSP, evidence, four context pages
constexpr unsigned kCopyScratchPage = 7; // private read-only sink in buildPrivateWindow
static_assert(kCopyScratchPage+1==kSourcePage);
struct PinnedCopyMemory {
	PinnedCopyMemory() = default;
	PinnedCopyMemory(const PinnedCopyMemory&) = delete;
	PinnedCopyMemory& operator=(const PinnedCopyMemory&) = delete;
	int32_t area = -1;
	void* cpu = nullptr;
	DmaOwner owner{};
	unsigned mapped = 0;
	uint64_t root = 0;
	DmaPage global[kGlobalPages]{};
	DmaPage privatePages[kPageCount]{};
#ifdef N150_DESKTOP_SESSION
	DesktopFrames* frames=nullptr;
	bool frameJob=false;
#endif
	uint32_t stagedNonce = 0;
	Pattern stagedPattern{};
	BltRequest stagedBlt{};
	BltBatch stagedBatch{};
	bool hasBlt = false;
	uint8_t bltSourceExpected[kBacking]{};
	uint8_t bltDestinationExpected[kBacking]{};
private:
	friend class CopyJob;
	friend int32_t releaseUnpublishedCopy(PinnedCopyMemory&);
	friend int32_t releaseRetiredCopy(PinnedCopyMemory&);
	bool fMayBePublished = false;
	bool fRetired = false;
};
// Private callbacks for the single boot transaction. Record before unwind.
enum class JobRefusal { Lease, Profile, Policy, Engine, Window, Allocate, Stage, Submit };
struct JobObserver {
	void* cookie=nullptr;
	void (*record)(void*,JobRefusal,const char*,int32_t)=nullptr;
	void fail(JobRefusal kind,const char* where,int32_t status) const {
		if (record) record(cookie,kind,where,status);
	}
};
// Calls must be serialized. On a partial cleanup error the area remains
// recorded in memory so the owner can retry; do not destroy that record.
int32_t allocatePinnedCopy(PinnedCopyMemory& memory, DmaOwner owner,
	unsigned pat, const CopyMemoryPolicy&, bool includeGlobal = false, JobObserver observer = {});
// Stage a fixed copy or replicated-pixel BLT. CPU writes only the source and
// poisons the destination; the same BCS packet performs either operation.
// These functions require CPU ownership/visibility; they cannot establish it.
bool stagePinnedCopy(PinnedCopyMemory& memory, uint32_t nonce,
	Pattern pattern = {});
bool stagePinnedBatch(PinnedCopyMemory&,uint32_t,const BltBatch&,const void*,const void*);
bool stagePinnedBlt(PinnedCopyMemory& memory,uint32_t nonce,const BltRequest&,
	const void* source,const void* destination);
// After CPU synchronization, before any descriptor write. No pixel may
// already contain its expected result, including a no-op client rectangle.
bool stagedCopyIntact(const PinnedCopyMemory& memory);
Check checkPinnedCopy(const PinnedCopyMemory& memory, const Completion& c);
Check checkPinnedBlt(const PinnedCopyMemory& memory,const Completion& c);
// ONLY valid prior to hardware publication. No caller can publish these
// pages through this component. Future scheduler needs explicit lifetime API.
int32_t releaseUnpublishedCopy(PinnedCopyMemory& memory);
int32_t releaseRetiredCopy(PinnedCopyMemory& memory); // requires trusted retirement and GGTT revocation
} // namespace n150_copy
#endif
