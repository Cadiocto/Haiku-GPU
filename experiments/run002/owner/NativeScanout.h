// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_SCANOUT_H
#define RENKU_RUN002_NATIVE_SCANOUT_H
#include "ScanoutGgtt.h"
#include "GgttPlan.h"
struct pci_info;
namespace n150_copy {
struct NativeScanoutInfo {
	DmaRange bar0,bar2,stolen,ecam;
	GgttSpan active;
	ScanoutInventory backing;
	uint32_t pciIdentity,pciSubsystem;
	uint8_t revision;
};
bool sampleNativeScanout(const pci_info&,int32_t panel,DmaRange stolen,uint32_t ggc,
	NativeScanoutInfo&,int32_t* retainedArea=nullptr);
bool sameNativeScanout(const NativeScanoutInfo&,const NativeScanoutInfo&);
}
#endif
