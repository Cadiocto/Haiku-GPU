// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_COPY_CHECK_H
#define RENKU_N150_COPY_CHECK_H

#include <stddef.h>
#include <stdint.h>

namespace n150_copy {
constexpr size_t kPayload = 4096;
constexpr size_t kGuard = 32;
constexpr size_t kStorage = kPayload + 2 * kGuard;

enum class Result { Passed, BadInput, NoCompletion, NotVisible, GuardChanged,
	SourceChanged, WrongDestination };

struct Completion {
	uint32_t expectedSequence;
	uint32_t sequence;
	uint32_t nonce;
	uint32_t complement;
	bool retired;
	bool cpuVisible;
};

struct Pattern {
	bool solid = false;
	uint32_t pixel = 0;
	bool nativeSolid = false; // set by a qualified kernel job, not the caller
};

struct Check {
	Result result;
	size_t mismatches;
	size_t firstMismatch;
};

// All samples are byte-defined; no host endianness or alignment dependency.
inline uint8_t sample(uint32_t nonce, size_t i)
{
	uint32_t x = nonce ^ (uint32_t)(i + 1) * UINT32_C(0x9e3779b9);
	x ^= x >> 16;
	x *= UINT32_C(0x7feb352d);
	x ^= x >> 15;
	return (uint8_t)(x ^ (x >> 8));
}

inline uint8_t guard(uint32_t nonce, size_t i, bool source)
{
	return sample(nonce ^ (source ? UINT32_C(0x61abcd90) : UINT32_C(0x8e9b802f)), i);
}

inline uint8_t expectedByte(uint32_t nonce, size_t i, Pattern pattern)
{
	return pattern.solid ? uint8_t(pattern.pixel >> (8 * (i & 3)))
		: sample(nonce, i);
}

inline bool disjoint(const uint8_t* src, const uint8_t* dst, size_t size)
{
	if (!src || !dst || size != kStorage)
		return false;
	const uintptr_t a = reinterpret_cast<uintptr_t>(src);
	const uintptr_t b = reinterpret_cast<uintptr_t>(dst);
	return a < b ? b - a >= size : a - b >= size;
}

inline bool prepare(uint8_t* src, uint8_t* dst, size_t size, uint32_t nonce,
	Pattern pattern = {})
{
	if (!nonce || !disjoint(src, dst, size))
		return false;
	for (size_t i = 0; i < size; ++i) {
		const bool payload = i >= kGuard && i < kGuard + kPayload;
		if (payload) {
			const auto want=expectedByte(nonce, i-kGuard, pattern);
			dst[i]=want ^ UINT8_C(0xff);
			src[i]=pattern.solid && pattern.nativeSolid ? dst[i] : want;
		} else {
			src[i] = guard(nonce, i, true);
			dst[i] = guard(nonce, i, false);
		}
	}
	return true;
}

// The caller must separately prove hardware retirement, DMA/cache visibility
// and buffer ownership; this routine neither submits nor simulates GPU work.
inline Check inspect(const uint8_t* src, const uint8_t* dst, size_t size,
	uint32_t nonce, const Completion& c, Pattern pattern = {})
{
	if (!nonce || !disjoint(src, dst, size))
		return {Result::BadInput, 0, size};
	if (!c.retired || !c.expectedSequence || c.sequence != c.expectedSequence
		|| c.nonce != nonce || c.complement != ~nonce)
		return {Result::NoCompletion, 0, size};
	if (!c.cpuVisible)
		return {Result::NotVisible, 0, size};
	size_t mismatch = 0, first = size;
	for (size_t i = 0; i < size; ++i) {
		if (i < kGuard || i >= kGuard + kPayload) {
			if (src[i] != guard(nonce, i, true) || dst[i] != guard(nonce, i, false))
				return {Result::GuardChanged, 0, i};
			continue;
		}
		const uint8_t want = expectedByte(nonce, i - kGuard, pattern);
		const auto wantSource=pattern.solid && pattern.nativeSolid ? want ^ UINT8_C(0xff) : want;
		if (src[i] != wantSource)
			return {Result::SourceChanged, 0, i};
		if (dst[i] != want) {
			if (mismatch++ == 0)
				first = i - kGuard;
		}
	}
	return {mismatch ? Result::WrongDestination : Result::Passed, mismatch, first};
}
} // namespace n150_copy
#endif
