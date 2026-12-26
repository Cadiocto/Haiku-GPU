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

// Implement reservation/write/verify/restore for fixed BCS or RCS PTEs. The caller must provide Gen12 encodings from its real DMA owner,
// enforce scanout exclusions and protect live MMIO across all callbacks.
// There is no GPU command submission in this component.
class GgttReservation {
public:
	explicit GgttReservation(GgttIo io,bool requireZero=false) : fIo(io), fRequireZero(requireZero) {}
	GgttReservation(const GgttReservation&) = delete;
	GgttReservation& operator=(const GgttReservation&) = delete;
	GgttInstall install(const GgttPlan& plan, GgttSpan scanout,
		const GgttSpan* forbidden, size_t count, const uint64_t (&entries)[7])
	{
		return installBcs(plan,scanout,forbidden,count,entries,nullptr);
	}
	static constexpr unsigned kRcsPteCount=17;
	GgttInstall installRcs(GgttSpan ring,GgttSpan context,GgttSpan scanout,
		const GgttSpan* forbidden,size_t count,const uint64_t (&entries)[kRcsPteCount]);
	bool intact(); // all staged words still match under the same retained writer
	bool restore(); // only before dispatch or after proven retirement
private:
	// Only the managed MMIO owner can supply ticket-bound originals.
	// Ordinary callers cannot bypass the configured zero-only policy.
	friend class NativeGpuMmio;
	GgttInstall installBcs(const GgttPlan&, GgttSpan scanout,
		const GgttSpan* forbidden, size_t count, const uint64_t (&entries)[7],
		const uint64_t (*original)[7]);
	struct Slot { uint64_t offset, original, staged; };
	bool current(const Slot&, uint64_t expected);
	GgttInstall installSpans(const GgttSpan*,const unsigned*,unsigned groups,GgttSpan scanout,
		const GgttSpan* forbidden,size_t count,const uint64_t*,unsigned entries,bool requireZero,const uint64_t* original=nullptr);
	const GgttIo fIo;
	const bool fRequireZero;
	Slot fSlots[kRcsPteCount]{};
	unsigned fAttempted = 0;
	bool fComplete=false;
};
} // namespace n150_copy
#endif
