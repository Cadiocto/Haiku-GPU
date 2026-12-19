// SPDX-License-Identifier: MIT
// Included only in the alternative display driver. Stock RC2 is unchanged.
// Calls are serialized by the legacy driver's gLock.
#include "NativeDisplayOwner.h"
#include "CandidateBootExercise.h"
namespace {
n150_display_owner_info* sBoundOwner=nullptr;
uint64_t sPublisher=0;
bool sRetained=false;
constexpr char kCandidateTag[]="intel_extreme_n150_candidate";

status_t claimPanelOwner(const pci_info& p)
{
	if (sBoundOwner || sRetained) return B_BUSY;
	n150_display_owner_info* owner=nullptr;
	auto res=get_module(RENKU_N150_DISPLAY_OWNER,reinterpret_cast<module_info**>(&owner));
	if (res!=B_OK) return res;
	// Reserve before reading display registers or mapping the GOP aperture.
	// Use a resident module cookie, not a pointer to a disposable intel_info.
	res=gPCI->reserve_device(p.bus,p.device,p.function,kCandidateTag,owner);
	if (res!=B_OK) {
		put_module(RENKU_N150_DISPLAY_OWNER);
		return res;
	}
	sBoundOwner=owner;
	return B_OK;
}
bool unbindPanelOwner(const pci_info& p)
{
	if (sRetained) return false;
	if (!sBoundOwner) return true;
	// Unpublish BEFORE releasing the panel mapping. On quarantine keep
	// the mapping, PCI reservation and module ref until reboot.
	if (sPublisher && sBoundOwner->detach(sPublisher)!=B_OK) {
		sRetained=true;
		return false;
	}
	sPublisher=0;
	if (gPCI->unreserve_device(p.bus,p.device,p.function,kCandidateTag,sBoundOwner)!=B_OK) {
		sRetained=true;
		return false;
	}
	sBoundOwner=nullptr;
	put_module(RENKU_N150_DISPLAY_OWNER);
	return true;
}
status_t openOwnedPanel(intel_info* p)
{
	auto res=claimPanelOwner(*p->pci);
	if (res!=B_OK) return res;
	res=n150_open(p);
	if (res==B_OK) {
		res=sBoundOwner->attach(p->pci,p->panel_area,&sPublisher);
		if (res!=B_OK) {
			delete_area(p->panel_area);
			p->panel_area=-1;
		}
	}
	if (res!=B_OK) unbindPanelOwner(*p->pci);
	else {
		n150_candidate_boot_exercise* exercise=nullptr;
		if (get_module(RENKU_N150_BOOT_EXERCISE,reinterpret_cast<module_info**>(&exercise))==B_OK) {
			exercise->start_once(); // no profile, no DMA, no writes
			put_module(RENKU_N150_BOOT_EXERCISE);
		}
	}
	return res;
}
}
