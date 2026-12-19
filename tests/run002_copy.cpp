// SPDX-License-Identifier: MIT
#include "../experiments/run002/CopyCheck.h"
#include <assert.h>
#include <cstdio>
#include <cstring>

using namespace n150_copy;

int main()
{
	uint8_t src[kStorage], dst[kStorage];
	const uint32_t nonce = 0x7b51a402;
	const Completion good{17, 17, nonce, ~nonce, true, true};
	assert(!prepare(src, src + 1, kStorage, nonce));
	assert(!prepare(src, dst, kStorage - 1, nonce));
	assert(!prepare(src, dst, kStorage, 0));
	assert(prepare(src, dst, kStorage, nonce));
	assert(inspect(src, dst, kStorage, nonce, good).mismatches == kPayload);
	// Positive fixture only. Production verification contains no CPU fallback.
	memcpy(dst + kGuard, src + kGuard, kPayload);
	assert(inspect(src, dst, kStorage, nonce, good).result == Result::Passed);
	Completion bad = good;
	bad.sequence--;
	assert(inspect(src, dst, kStorage, nonce, bad).result == Result::NoCompletion);
	bad = good;
	bad.retired = false;
	assert(inspect(src, dst, kStorage, nonce, bad).result == Result::NoCompletion);
	bad = good;
	bad.complement ^= 1;
	assert(inspect(src, dst, kStorage, nonce, bad).result == Result::NoCompletion);
	bad = good;
	bad.cpuVisible = false;
	assert(inspect(src, dst, kStorage, nonce, bad).result == Result::NotVisible);
	dst[kGuard + 11] ^= 1;
	dst[kGuard + 29] ^= 1;
	const Check wrong = inspect(src, dst, kStorage, nonce, good);
	assert(wrong.result == Result::WrongDestination && wrong.mismatches == 2
		&& wrong.firstMismatch == 11);
	dst[kStorage - 1] ^= 1;
	assert(inspect(src, dst, kStorage, nonce, good).result == Result::GuardChanged);
	src[kGuard] ^= 1;
	assert(inspect(src, dst, kStorage, nonce, good).result == Result::SourceChanged);
	puts("PASS: copy verifier with simulated readback; no GPU or DMA exercised");
}
