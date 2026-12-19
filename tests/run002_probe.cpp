// SPDX-License-Identifier: MIT
#include "../experiments/run002/kernel/ProbePolicy.h"
#include "../experiments/run002/kernel/Run002Report.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;
int main()
{
	const VtdSnapshot a{0x10,0x80000000,0x100000,1};
	auto b = a;
	assert(stableVtd(a,b));
	b.status = 0;
	assert(!stableVtd(a,b));
	b = a; b.status = UINT32_MAX;
	assert(!stableVtd(b,b));
	b = a; b.cap = UINT64_MAX;
	assert(!stableVtd(b,b));
	b = a; b.version = 0;
	assert(!stableVtd(b,b));
	b = a; b.ecap++;
	assert(!stableVtd(a,b));
	DmarLayout d{}; d.addressBits = 39; d.rangeCount = 1;
	d.reserved[0] = {0x400000,4096};
	const DmaRange r{0x800000,0x4000};
	assert(drhdWindow(0xfed90000,d,&r,1));
	assert(!drhdWindow(0x800000,d,&r,1));
	assert(!drhdWindow(0x803000,d,&r,1));
	assert(drhdWindow(0x804000,d,&r,1));
	assert(!drhdWindow(0x400000,d,&r,1));
	assert(!drhdWindow(0x1000,d,&r,1));
	assert(!drhdWindow(0xfed90001,d,&r,1));
	assert(!drhdWindow(UINT64_C(1)<<39,d,&r,1));
	assert(!drhdWindow(0xfed90000,d,nullptr,1));
	n150_probe_report report{};
	assert(report.submissionEnabled == 0 && report.bcsContext == N150_UNKNOWN);
	puts("PASS: probe ABI, balanced VT-d sampling policy and bounded MMIO exclusions (synthetic data)");
}
