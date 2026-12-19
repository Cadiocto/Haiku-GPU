// SPDX-License-Identifier: MIT
// Synthetic read-only DMAR input. No firmware addresses from the owner.
#include "../experiments/run002/kernel/ProbeDmar.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
using namespace n150_copy;

static void fixChecksum(uint8_t* b)
{
	b[9] = 0;
	for (size_t i = 0; i < 136; ++i)
		if (i != 9) b[9] -= b[i];
}

int main()
{
	uint8_t b[136]{};
	memcpy(b, "DMAR", 4);
	b[4] = sizeof b; b[8] = 2; b[36] = 38; b[37] = 5;
	memcpy(b + 10, "INTEL EDK2    ", 14);
	b[50] = 24; b[58] = 0x10;
	b[64] = 1; b[65] = 8; b[70] = 2;
	b[74] = 32; b[76] = 1; b[82] = 0x20;
	b[88] = 3; b[89] = 8; b[96] = 4; b[97] = 8;
	b[104] = 1; b[106] = 32; b[114] = 0x30;
	b[120] = 0xff; b[121] = 0x0f; b[122] = 0x30;
	b[128] = 1; b[129] = 8; b[134] = 2;
	fixChecksum(b);
	DmarLayout d{};
	n150_probe_report r{};
	assert(!decodeDmar(b, sizeof b, d));
	assert(decodeProbeDmar(b,sizeof b,sizeof b,r,d) == N150_DMAR_OK);
	assert(d.addressBits == 39 && d.unitCount == 2 && d.rangeCount == 1
		&& d.units[0].endpointN150 && d.units[1].includeAll);
	assert(r.dmarRevision == 2 && r.dmarLength == sizeof b && r.dmarFlags == 5);
	assert(!r.submissionEnabled && !r.bcsOwner && !r.dmaOwner && !r.ggttOwner);
	d.unitCount = 99;
	for (size_t n = 0; n < sizeof b; ++n) {
		assert(decodeProbeDmar(b,n,n,r,d) == N150_DMAR_LENGTH);
		assert(d.unitCount == 99);
	}
	assert(decodeProbeDmar(b,sizeof b,48,r,d) == N150_DMAR_LENGTH);
	assert(decodeProbeDmar(nullptr,sizeof b,sizeof b,r,d) == N150_DMAR_LENGTH);
	assert(decodeProbeDmar(b,4097,4097,r,d) == N150_DMAR_LENGTH);
	r.revision = 1;
	assert(decodeProbeDmar(b,sizeof b,sizeof b,r,d) == N150_DMAR_PROFILE);
	r.revision = 0;
	const auto change = [&](unsigned index, uint8_t value, n150_dmar_stage stage) {
		const auto saved = b[index];
		b[index] = value; fixChecksum(b);
		assert(decodeProbeDmar(b,sizeof b,sizeof b,r,d) == stage);
		assert(d.unitCount == 99);
		b[index] = saved; fixChecksum(b);
	};
	change(0,0,N150_DMAR_SIGNATURE);
	change(4,135,N150_DMAR_LENGTH);
	change(8,3,N150_DMAR_REVISION);
	change(10,0,N150_DMAR_PROFILE);
	change(36,39,N150_DMAR_PROFILE);
	change(37,13,N150_DMAR_PROFILE);
	change(38,1,N150_DMAR_LAYOUT);
	change(53,1,N150_DMAR_PROFILE);
	change(70,3,N150_DMAR_PROFILE);
	change(82,0x10,N150_DMAR_LAYOUT);
	change(88,5,N150_DMAR_PROFILE);
	change(95,8,N150_DMAR_LAYOUT);
	change(104,7,N150_DMAR_PROFILE);
	change(112,2,N150_DMAR_LAYOUT);
	change(120,1,N150_DMAR_LAYOUT);
	change(134,3,N150_DMAR_PROFILE);
	b[9]++;
	assert(decodeProbeDmar(b,sizeof b,sizeof b,r,d) == N150_DMAR_CHECKSUM);
	assert(d.unitCount == 99);
	b[8] = 1; fixChecksum(b);
	assert(decodeDmar(b,sizeof b,d));
	assert(decodeProbeDmar(b,sizeof b,sizeof b,r,d) == N150_DMAR_OK);
	puts("PASS: probe-only DMAR rev2, standard rev1, 136 truncations, malformed layouts, unchanged output on errors");
}
