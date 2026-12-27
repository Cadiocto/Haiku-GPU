// SPDX-License-Identifier: MIT
// Polling ELSQ transaction follows the MIT Linux v6.6 Intel execlists path
// and N100 BcsEngine.h at 9fc9d65eaf65a80269180189d299a726644b8571.
// Copyright © 2014 Intel Corporation; MIT native integration by chevydan6.
#ifndef RENKU_N150_BCS_DISPATCH_H
#define RENKU_N150_BCS_DISPATCH_H
#include "GgttPlan.h"

namespace n150_copy {
struct BcsLease {
	uint16_t vendor, device, subsystemVendor, subsystemDevice;
	uint8_t revision;
	uint64_t cookie;
};
struct BcsProfile {
	// Only from a qualified platform profile; this module does not declare
	// N100 layout, context flags or MOCS applicable to N150.
	uint8_t qualifiedRevision;
	uint64_t descriptorBits;
	uint32_t port0Low, port0High, port1Low, port1High, load;
};
struct BcsBroker {
	void* cookie;
	uint64_t (*nowUs)(void*);
	// Held owner, generation, context pin, forcewake, layout and idle checks.
	// Must accept the exact plan, profile and lease, not merely the PCI ID.
	bool (*stillOwned)(void*, const BcsLease&, const BcsProfile&, const GgttPlan&);
	bool (*makeVisible)(void*);
	bool (*write32)(void*, uint32_t, uint32_t);
	// Optional, synchronous proof from the exclusive MMIO writer. Must
	// permanently close this attempt before allowing staged cleanup.
	bool (*withdraw)(void*)=nullptr;
};
enum class BcsDispatchState { NotPublished, Published, Quarantined, Withdrawn };
struct BcsDispatchResult {
	BcsDispatchState state;
	unsigned attemptedWrites;
	bool loadAttempted;
	uint64_t lastClockUs; // Valid on Published only.
};

BcsDispatchResult dispatchBcs(BcsLifetime& state, BcsLifetime::Ticket ticket,
	const BcsLease& lease, const BcsProfile& profile, const GgttPlan& plan,
	const BcsBroker& broker, uint64_t deadlineUs, uint64_t clockFloorUs = 0);
} // namespace n150_copy
#endif
