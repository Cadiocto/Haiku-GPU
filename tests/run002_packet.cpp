// SPDX-License-Identifier: MIT
#include "../experiments/run002/CopyPacket.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace n150_copy;
int main()
{
	const Allocation src{ UINT64_C(0x100002000), kBacking };
	const Allocation dst{ UINT64_C(0x100006000), kBacking };
	uint32_t words[11] = {};
	words[10] = 0xfedcba98;
	assert(packCopy(src, dst, words, 11));
	const uint32_t expected[] = {0x50800008, 0x03001000, 0, 0x00010400,
		0x6020, 1, 0, 0x1000, 0x2020, 1, 0xfedcba98};
	assert(memcmp(words, expected, sizeof words) == 0);
	assert(!packCopy(src, {src.va + 4096, kBacking}, words, 11));
	assert(!packCopy(src, {dst.va + 1, kBacking}, words, 11));
	assert(!packCopy(src, {dst.va, 4096}, words, 11));
	assert(!packCopy(src, {kVaLimit - 4096, kBacking}, words, 11));
	assert(!packCopy(src, {0, kBacking}, words, 11));
	assert(!packCopy(src, dst, words, 9));
	assert(!packCopy(src, dst, nullptr, 11));
	assert(memcmp(words, expected, sizeof words) == 0);
	puts("PASS: fixed BCS packet layout and boundary checks; no submission");
}
