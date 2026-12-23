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

// Only report the status of calls the panel path already makes. A successful
// display open and the result of the exercise are independent.
status_t panelTrace(const char* stage,status_t code)
{
	dprintf("n150_route stage=%s status=%d\n",stage,int(code));
	return code;
}

status_t claimPanelOwner(const pci_info& p)
{
	if (sBoundOwner || sRetained) return panelTrace("busy",B_BUSY);
	n150_display_owner_info* owner=nullptr;
	auto res=get_module(RENKU_N150_DISPLAY_OWNER,reinterpret_cast<module_info**>(&owner));
	panelTrace("owner_module",res);
	if (res!=B_OK) return res;
	// Reserve before reading display registers or mapping the GOP aperture.
	// Use a resident module cookie, not a pointer to a disposable intel_info.
	res=gPCI->reserve_device(p.bus,p.device,p.function,kCandidateTag,owner);
	panelTrace("pci_reserve",res);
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
	if (sPublisher && panelTrace("detach",sBoundOwner->detach(sPublisher))!=B_OK) {
		sRetained=true;
		return false;
	}
	sPublisher=0;
	const auto released=gPCI->unreserve_device(p.bus,p.device,p.function,kCandidateTag,sBoundOwner);
	if (panelTrace("pci_release",released)!=B_OK) {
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
	panelTrace("n150_open",res);
	if (res==B_OK) {
		res=sBoundOwner->attach(p->pci,p->panel_area,&sPublisher);
		panelTrace("attach",res);
		if (res!=B_OK) {
			panelTrace("panel_delete",delete_area(p->panel_area));
			p->panel_area=-1;
		}
	}
	if (res!=B_OK) unbindPanelOwner(*p->pci);
	else {
		n150_candidate_boot_exercise* exercise=nullptr;
		const auto loaded=get_module(RENKU_N150_BOOT_EXERCISE,
			reinterpret_cast<module_info**>(&exercise));
		if (panelTrace("exercise_module",loaded)==B_OK) {
			// This existing call can initiate hardware work. Never retry it here.
			dprintf("n150_route stage=exercise_enter\n");
			const auto result=exercise->start_once();
			panelTrace("exercise_return",result);
			put_module(RENKU_N150_BOOT_EXERCISE);
		}
	}
	return res;
}
}
