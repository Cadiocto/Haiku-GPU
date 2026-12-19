// SPDX-License-Identifier: MIT
#include "../experiments/run002/DmarLayout.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;
static void fixChecksum(uint8_t* t, size_t n)
{
	t[9] = 0;
	for (size_t i = 0; i < n; i++)
		if (i != 9) t[9] -= t[i];
}
int main()
{
	uint8_t table[96]{};
	table[0] = 'D'; table[1] = 'M'; table[2] = 'A'; table[3] = 'R';
	table[4] = sizeof(table);
	table[8] = 1; table[36] = 38;
	table[50] = 16; table[52] = 1; table[57] = 0x10;
	table[64] = 1; table[66] = 32; table[73] = 0x10;
	table[80] = 0xff; table[81] = 0x1f;
	table[88] = 1; table[89] = 8; table[94] = 2;
	fixChecksum(table, sizeof(table));
	DmarLayout d{};
	assert(decodeDmar(table, sizeof(table), d));
	assert(d.unitCount == 1 && d.rangeCount == 1 && d.addressBits == 39);
	assert(d.reserved[0].start == 4096 && d.reserved[0].bytes == 4096);
	assert(!decodeDmar(table, sizeof(table) - 1, d));
	table[89] = 7; fixChecksum(table, sizeof(table));
	assert(!decodeDmar(table, sizeof(table), d));
	assert(d.unitCount == 1 && d.rangeCount == 1);
	table[89] = 8; table[64] = 5; fixChecksum(table, sizeof(table));
	assert(!decodeDmar(table, sizeof(table), d));
	table[64] = 1; table[8] = 2; fixChecksum(table, sizeof(table));
	assert(!decodeDmar(table, sizeof(table), d));
	puts("PASS: bounded DRHD/RMRR decoding and fail-closed malformed input");
}
