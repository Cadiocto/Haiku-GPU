// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_DMA_ADMISSION_H
#define RENKU_N150_DMA_ADMISSION_H
#include "DmarLayout.h"

namespace n150_copy {
struct DrhdObservation {
	uint64_t mmio; // Same address/device identity as the trusted firmware snapshot.
	uint32_t globalStatus; // Read from GSTS by the trusted kernel broker.
	bool readable;
};
enum class IdentityDma { Candidate, BadInventory, AmbiguousScope, NoOwner,
	UnknownStatus, TranslationEnabled };

// Conservative identity-DMA policy. Not the API to read/enable VT-d. Explicit
// endpoint coverage wins over include-all for PCI 0000:00:02.0. Any in-segment
// unresolved bridge/path blocks because a bridge may own the target instead.
// Demand known disabled translation on *every* listed remapper. Candidate
// still requires held PCI ownership, a fresh observation and pinning.
inline IdentityDma assessIdentityDma(const DmarLayout& d,
	const DrhdObservation* samples, size_t count)
{
	if (!d.unitCount || d.unitCount > 16 || d.rangeCount > 16
		|| d.addressBits < 32 || d.addressBits > 52)
		return IdentityDma::BadInventory;
	unsigned explicitOwner = 0, wildcard = 0;
	for (unsigned i = 0; i < d.unitCount; i++) {
		const auto& unit = d.units[i];
		if (!unit.mmio || (unit.mmio & 4095)) return IdentityDma::BadInventory;
		for (unsigned j = 0; j < i; j++)
			if (unit.mmio == d.units[j].mmio) return IdentityDma::BadInventory;
		if (unit.segment == 0) {
			if (unit.ambiguousScope) return IdentityDma::AmbiguousScope;
			explicitOwner += unit.endpointN150;
			wildcard += unit.includeAll;
		}
	}
	if (explicitOwner > 1 || wildcard > 1) return IdentityDma::AmbiguousScope;
	if (!explicitOwner && !wildcard) return IdentityDma::NoOwner;
	if (!samples || count != d.unitCount) return IdentityDma::UnknownStatus;
	for (unsigned i = 0; i < d.unitCount; i++) {
		const DrhdObservation* match = nullptr;
		for (unsigned j = 0; j < count; j++) {
			if (samples[j].mmio != d.units[i].mmio) continue;
			if (match) return IdentityDma::UnknownStatus;
			match = &samples[j];
		}
		if (!match || !match->readable || match->globalStatus == UINT32_MAX)
			return IdentityDma::UnknownStatus;
		if (match->globalStatus & (UINT32_C(1) << 31))
			return IdentityDma::TranslationEnabled;
	}
	return IdentityDma::Candidate;
}
} // namespace n150_copy
#endif
