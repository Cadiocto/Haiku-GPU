// SPDX-License-Identifier: MIT
#include "../experiments/run002/DmaAdmission.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;
int main()
{
	DmarLayout d{};
	d.addressBits = 39;
	d.unitCount = 2;
	d.units[0] = {0xfed90000, 0, true, false, false};
	d.units[1] = {0xfed91000, 0, false, true, false};
	DrhdObservation reads[] = {{0xfed91000, 0, true}, {0xfed90000, 0, true}};
	assert(assessIdentityDma(d, reads, 2) == IdentityDma::Candidate);
	assert(assessIdentityDma(d, reads, 1) == IdentityDma::UnknownStatus);
	reads[0].globalStatus = UINT32_MAX;
	assert(assessIdentityDma(d, reads, 2) == IdentityDma::UnknownStatus);
	reads[0].globalStatus = 0x80000000;
	assert(assessIdentityDma(d, reads, 2) == IdentityDma::TranslationEnabled);
	reads[0].globalStatus = 0;
	d.units[0].endpointN150 = true;
	assert(assessIdentityDma(d, reads, 2) == IdentityDma::AmbiguousScope);
	d.units[0].endpointN150 = false;
	d.units[1].ambiguousScope = true;
	assert(assessIdentityDma(d, reads, 2) == IdentityDma::AmbiguousScope);
	d.units[1].ambiguousScope = false;
	d.units[0].includeAll = false;
	d.units[1].endpointN150 = false;
	assert(assessIdentityDma(d, reads, 2) == IdentityDma::NoOwner);
	puts("PASS: fail-closed VT-d inventory, scope, coverage, duplicate and status admission");
}
