// SPDX-License-Identifier: MIT
#include "BcsDispatch.h"

namespace n150_copy {
BcsDispatchResult dispatchBcs(BcsLifetime& state, BcsLifetime::Ticket ticket,
	const BcsLease& lease, const BcsProfile& profile, const GgttPlan& plan,
	const BcsBroker& broker, uint64_t deadlineUs, uint64_t clockFloorUs)
{
	BcsDispatchResult result{BcsDispatchState::NotPublished, 0, false, 0};
	constexpr uint64_t descriptorAddressMask = UINT64_C(0xfffff000);
	constexpr uint64_t descriptorTagMask = UINT64_C(0x7ff) << 37;
	if (!broker.nowUs || !broker.stillOwned || !broker.makeVisible || !broker.write32
		|| !lease.cookie || lease.vendor != 0x8086 || lease.device != 0x46d4
		|| lease.subsystemVendor != 0x1e50 || lease.subsystemDevice != 0x8039
		|| profile.qualifiedRevision != lease.revision
		|| profile.port0Low != 0x22510 || profile.port0High != 0x22514
		|| profile.port1Low != 0x22518 || profile.port1High != 0x2251c
		|| profile.load != 0x22550
		|| profile.descriptorBits != UINT64_C(0x600000000000011d)
		|| (profile.descriptorBits & (descriptorAddressMask | descriptorTagMask))
		|| !ggttSpan(plan.context) || plan.context.bytes != 16384
		|| !plan.context.offset || (plan.context.offset & 4095)
		|| !ticket.sequence || !ticket.tag || ticket.tag > kBcsMaxTag
		|| state.state() != BcsLifetime::Prepared)
		return result;

	const uint64_t start = broker.nowUs(broker.cookie);
	// CopyJob supplies its first submit sample. Time spent entering
	// dispatch must not extend the end-to-end execution budget.
	const uint64_t origin=clockFloorUs ? clockFloorUs:start;
	if (!start || start < clockFloorUs || deadlineUs <= start
		|| deadlineUs > INT64_MAX || deadlineUs - origin > 90000)
		return result;
	uint64_t previous = start;
	const auto allowed = [&]() {
		const uint64_t before = broker.nowUs(broker.cookie);
		if (before < previous || before >= deadlineUs
			|| !broker.stillOwned(broker.cookie, lease, profile, plan))
			return false;
		const uint64_t after = broker.nowUs(broker.cookie);
		if (after < before || after >= deadlineUs)
			return false;
		previous = after;
		return true;
	};
	if (!allowed() || !broker.makeVisible(broker.cookie) || !allowed()
		|| !state.publish(ticket))
		return result;

	// Nonzero hardware tag, never reused in this bounded owner epoch.
	// The platform broker must reject stale active / completion state.
	const uint64_t tag = ticket.tag;
	const uint64_t descriptor = plan.context.offset | profile.descriptorBits | (tag << 37);
	const uint32_t registers[] = {
		profile.port1Low, profile.port1High, profile.port0Low, profile.port0High, profile.load
	};
	const uint32_t values[] = {0, 0, uint32_t(descriptor), uint32_t(descriptor >> 32), 1};
	bool loadAccepted=false;
	for (unsigned i = 0; i < 5; i++) {
		if (!allowed())
			break;
		result.attemptedWrites++;
		if (i == 4)
			result.loadAttempted = true;
		if (!broker.write32(broker.cookie, registers[i], values[i])) break;
		loadAccepted=i==4;
		// No callback or device access between iterations. The next
		// pre-store check also covers the preceding descriptor store.
		// Close the descriptor group separately. Preserve the final
		// pre-LOAD and post-LOAD checks around the irreversible store.
		if (i == 3 && !allowed()) break;
		if (i == 4) {
			if (!allowed()) break;
			result.state = BcsDispatchState::Published;
			result.lastClockUs = previous;
			return result;
		}
	}
	// A refused write32 may have reached MMIO. Only its serialized
	// provider knows whether the actual LOAD store was ever attempted.
	// Keep every page pinned through a separate park and detach, even
	// for a proven withdrawal. Never reconstruct a lost receipt.
	if (!loadAccepted && state.withdraw(ticket,broker.cookie,broker.withdraw)) {
		result.state=BcsDispatchState::Withdrawn;
		return result;
	}
	state.timeout(ticket);
	result.state = BcsDispatchState::Quarantined;
	return result;
}
} // namespace n150_copy
