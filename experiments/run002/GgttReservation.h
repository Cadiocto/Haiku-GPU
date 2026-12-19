// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_GGTT_RESERVATION_H
#define RENKU_RUN002_GGTT_RESERVATION_H

#include "GgttPlan.h"

namespace n150_copy {
struct GgttIo {
	void* cookie;
	// Device's actual writer lock, scoped to this lease. No opportunistic
	// read of an available slot is treated as an ownership grant.
	bool (*held)(void*);
	bool (*read)(void*, uint64_t slotOffset, uint64_t&);
	bool (*write)(void*, uint64_t slotOffset, uint64_t);
	bool (*invalidate)(void*);
};

enum class GgttInstall { Installed, Refused, CleanupRequired };

// Implement the reservation/write/verify/restore transaction for the fixed
// seven PTEs. The caller must provide Gen12 encodings from its real DMA owner,
// enforce scanout exclusions and protect live MMIO across all callbacks.
// There is no GPU command submission in this component.
class GgttReservation {
public:
	explicit GgttReservation(GgttIo io,bool requireZero=false) : fIo(io), fRequireZero(requireZero) {}
	GgttReservation(const GgttReservation&) = delete;
	GgttReservation& operator=(const GgttReservation&) = delete;
	GgttInstall install(const GgttPlan&, GgttSpan scanout,
		const GgttSpan* forbidden, size_t count, const uint64_t (&entries)[7]);
	bool restore(); // only before dispatch or after proven retirement
private:
	struct Slot { uint64_t offset, original, staged; };
	bool current(const Slot&, uint64_t expected);
	const GgttIo fIo;
	const bool fRequireZero;
	Slot fSlots[7]{};
	unsigned fAttempted = 0;
};
} // namespace n150_copy
#endif
