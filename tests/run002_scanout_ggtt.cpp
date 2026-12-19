// SPDX-License-Identifier: MIT
#include "../experiments/run002/ScanoutGgtt.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;

int main()
{
	const DmaRange regs{0x40000000,kGen12BarBytes}, aperture{0x80000000,0x10000000};
	ScanoutWindow w{};
	assert(scanoutWindow(regs,aperture,0x80200000,1U<<6,w));
	assert(w.mmio == regs.start+kGen12GttOffset+4096 && w.firstEntry == 0
		&& w.tableKiB == 2048 && w.bytes == 5*kGpuPage);
	assert(scanoutWindow(regs,aperture,0x80201000,2U<<6,w) && w.firstEntry == 1
		&& w.tableKiB == 4096);
	assert(!scanoutWindow(regs,aperture,0x80201100,3U<<6,w));
	assert(!scanoutWindow(regs,aperture,0x80200000,0xffff,w));
	assert(!scanoutWindow(regs,aperture,0x80200000,0,w));
	assert(!scanoutWindow({regs.start,0x10000},aperture,0x80200000,1U<<6,w));
	assert(!scanoutWindow(regs,aperture,aperture.start+aperture.bytes-4096,1U<<6,w));
	uint64_t entries[kScanoutPages];
	for (unsigned i=0;i<kScanoutPages;++i) entries[i] = 0x30000000+i*kGpuPage+1;
	ScanoutInventory d{};
	assert(collectScanout(entries,kScanoutPages,d) == ScanoutRead::Observed
		&& d.pages == 2250 && d.runs == 1 && d.physical[0].bytes == 4800*1920);
	const auto prev = entries[kScanoutPages-1];
	entries[kScanoutPages-1] = entries[0];
	assert(collectScanout(entries,kScanoutPages,d) == ScanoutRead::Alias && d.runs == 1);
	entries[kScanoutPages-1] = prev | 2;
	assert(collectScanout(entries,kScanoutPages,d) == ScanoutRead::UnsupportedPte && d.pages == 2250);
	entries[kScanoutPages-1] = 1;
	assert(collectScanout(entries,kScanoutPages,d) == ScanoutRead::UnsupportedPte);
	for (unsigned i=0;i<kScanoutPages;++i) entries[i] = 0x30000000+2*i*kGpuPage+1;
	assert(collectScanout(entries,kScanoutPages,d) == ScanoutRead::Fragmented);
	puts("PASS: native scanout GGTT window bounds, 2250-page backing, unknown flags/aliases/fragmentation");
}
