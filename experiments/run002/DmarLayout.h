// SPDX-License-Identifier: MIT
// DMAR layout cross-checked against ACPICA actbl1.h and IntelDmarInventory
// / IntelDmarReserved at 9fc9d65eaf65a80269180189d299a726644b8571.
#ifndef RENKU_N150_DMAR_LAYOUT_H
#define RENKU_N150_DMAR_LAYOUT_H
#include "PrivatePpgtt.h"

namespace n150_copy {
struct DmarLayout {
	struct Unit {
		uint64_t mmio;
		uint16_t segment;
		bool includeAll;
		bool endpointN150;
		bool ambiguousScope;
	};
	Unit units[16];
	DmaRange reserved[16];
	unsigned unitCount, rangeCount;
	unsigned addressBits;
};

inline uint64_t readLE(const uint8_t* src, unsigned bytes)
{
	uint64_t data = 0;
	for (unsigned i = 0; i < bytes; ++i)
		data |= uint64_t(src[i]) << (8 * i);
	return data;
}

// Only the inspected DRHD and RMRR forms are accepted. This is a conservative
// inventory, not PCI topology resolution or a claim that translation is off.
namespace dmar_detail {
inline bool decodeLayout(const uint8_t* b, size_t n, DmarLayout& out,
	uint8_t expectedRevision)
{
	if (!b || n < 48 || n > 4096 || readLE(b, 4) != 0x52414d44
		|| readLE(b + 4, 4) != n || b[8] != expectedRevision
		|| b[36] < 31 || b[36] > 51
		|| (b[37] & ~7))
		return false;
	for (unsigned i = 38; i < 48; i++)
		if (b[i]) return false;
	uint8_t checksum = 0;
	for (size_t i = 0; i < n; i++) checksum += b[i];
	if (checksum) return false;
	DmarLayout d{};
	d.addressBits = unsigned(b[36]) + 1;
	for (size_t at = 48; at < n;) {
		if (n - at < 4) return false;
		const unsigned type = readLE(b + at, 2), length = readLE(b + at + 2, 2);
		if (length > n - at || (type == 0 ? length < 16 :
			type == 1 ? length < 32 : true)) return false;
		const unsigned prefix = type ? 24 : 16;
		bool targetEndpoint = false, complexScope = false;
		for (unsigned s = prefix; s < length;) {
			if (length - s < 8) return false;
			const uint8_t* p = b + at + s;
			const unsigned bytes = p[1];
			if (p[0] < 1 || p[0] > 4 || p[2] || p[3]
				|| bytes < 8 || bytes > length - s || (bytes & 1))
				return false;
			for (unsigned i = 6; i < bytes; i += 2)
				if (p[i] > 31 || p[i + 1] > 7) return false;
			if (type == 0) {
				if (p[0] == 1 && bytes == 8 && p[5] == 0
					&& p[6] == 2 && p[7] == 0)
					targetEndpoint = true;
				if (p[0] == 2 || (p[0] == 1 && bytes != 8))
					complexScope = true;
			}
			s += bytes;
		}
		if (type == 0) {
			const auto flags = b[at + 4];
			const auto address = readLE(b + at + 8, 8);
			const uint16_t segment = readLE(b + at + 6, 2);
			if (d.unitCount == 16 || (flags & ~1) || b[at + 5]
				|| !address || (address & 4095) || (length == 16 && !flags))
				return false;
			for (unsigned i = 0; i < d.unitCount; i++)
				if (d.units[i].mmio == address || (flags && d.units[i].includeAll
					&& d.units[i].segment == segment)) return false;
			d.units[d.unitCount++] = {address, segment, bool(flags),
				targetEndpoint, complexScope};
		} else {
			const auto first = readLE(b + at + 8, 8);
			const auto last = readLE(b + at + 16, 8);
			if (d.rangeCount == 16 || readLE(b + at + 4, 2) || first > last
				|| (first & 4095) || (last & 4095) != 4095 || last >= kVaLimit)
				return false;
			d.reserved[d.rangeCount++] = {first, last - first + 1};
		}
		at += length;
	}
	if (!d.unitCount) return false;
	out = d;
	return true;
}
} // namespace dmar_detail

// Preserve the original policy for all non-probe callers.
inline bool decodeDmar(const uint8_t* b, size_t n, DmarLayout& out)
{
	return dmar_detail::decodeLayout(b, n, out, 1);
}
} // namespace n150_copy
#endif
