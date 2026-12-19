// SPDX-License-Identifier: MIT
// Included only in the alternative display driver. Stock RC2 is unchanged.
#include "NativeDisplayOwner.h"
namespace {
n150_display_owner_info* sBoundOwner=nullptr;
intel_info* sBoundPanel=nullptr;
uint64_t sPublisher=0;

void bindPanelOwner(intel_info* p)
{
	if (sBoundOwner) return;
	n150_display_owner_info* candidate=nullptr;
	if (get_module(RENKU_N150_DISPLAY_OWNER,reinterpret_cast<module_info**>(&candidate))!=B_OK)
		return;
	// The separate candidate boot must not load stock RC2 alongside this
	// driver. PCI bus reservation excludes cooperating legacy drivers;
	// it does not prove a global IOMMU/PM lease.
	const auto& pci=*p->pci;
	constexpr char tag[]="intel_extreme_n150_candidate";
	if (gPCI->reserve_device(pci.bus,pci.device,pci.function,tag,p)!=B_OK) {
		put_module(RENKU_N150_DISPLAY_OWNER);
		return;
	}
	if (candidate->attach(p->pci,p->panel_area,&sPublisher)!=B_OK) {
		gPCI->unreserve_device(pci.bus,pci.device,pci.function,tag,p);
		put_module(RENKU_N150_DISPLAY_OWNER);
		return;
	}
	sBoundPanel=p;
	sBoundOwner=candidate;
}
void unbindPanelOwner()
{
	if (!sBoundOwner || !sBoundPanel) return;
	// Unpublish BEFORE releasing the panel mapping. On quarantine keep
	// the PCI reservation and module ref until reboot. The callback never
	// stores or invokes code in the unloading display add-on.
	if (sBoundOwner->detach(sPublisher)!=B_OK) return;
	const auto& pci=*sBoundPanel->pci;
	if (gPCI->unreserve_device(pci.bus,pci.device,pci.function,
			"intel_extreme_n150_candidate",sBoundPanel)!=B_OK)
		return;
	sBoundPanel=nullptr;
	sBoundOwner=nullptr;
	sPublisher=0;
	put_module(RENKU_N150_DISPLAY_OWNER);
}
}
