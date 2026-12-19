// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_IDENTITY_DMA_OWNER_H
#define RENKU_RUN002_IDENTITY_DMA_OWNER_H

#include "DmaAdmission.h"
#include "PinnedCopyMemory.h"

namespace n150_copy {

// Internal to the native device owner, never constructed from a report or
// passed through an ioctl. The successful retain must hold exclusion,
// scanout topology, PCI/PM and translation configuration for this epoch.
struct IdentityInventory {
	DmarLayout dmar;
	DmaRange bar0, bar2, stolen;
	const DmaRange* scanoutPages; // actual CPU physical backing from the owner
	size_t scanoutCount;
	uint64_t epoch;
	uint16_t pciSegment;
	bool segmentVerified, completeScanout, translationHeld;
};

struct IdentityBackend {
	void* cookie;
	// False takes no reference. On true, release must work on this exact
	// epoch even if later verification fails. Arrays remain valid until release.
	bool (*retain)(void*, IdentityInventory&);
	// Return fresh samples under held power and topology. Cannot substitute
	// historical settings or synthesize readings from a previously seen report.
	bool (*observe)(void*, uint64_t, const DmarLayout&, DrhdObservation*, size_t);
	bool (*release)(void*, uint64_t);
};

enum class IdentityLeaseResult { Ready, Busy, Unsupported, Stale, CleanupPending };

// One instance per device, shared by every render client. Owner holds the
// native lease before inspecting/allocating; CopyJob owns pinned area + our
// DmaOwner reference until pre-publication cancellation or proven retirement.
class IdentityDmaOwner {
public:
	explicit IdentityDmaOwner(IdentityBackend backend) : fBackend(backend) {}
	IdentityDmaOwner(const IdentityDmaOwner&) = delete;
	IdentityDmaOwner& operator=(const IdentityDmaOwner&) = delete;
	IdentityLeaseResult acquire();
	CopyMemoryPolicy policy(uint64_t epoch);
	DmaOwner callbacks();
	bool verify(uint64_t epoch);
	uint64_t epoch();
	bool release(); // called only after CopyJob cleanup, impossible while attached
private:
	static bool attach(void*);
	static bool map(void*, uint64_t, uint64_t&);
	static bool detach(void*);
	bool verifyLocked(uint64_t);
	bool releaseLocked();
	bool buildPolicy(const IdentityInventory&);
	const IdentityBackend fBackend;
	bool fLock = false;
	bool fRetained = false, fReady = false, fAttached = false;
	IdentityInventory fData{};
	DmaRange fExclusions[64]{};
	size_t fCount = 0;
	uint64_t fLastEpoch = 0;
};

} // namespace n150_copy
#endif
