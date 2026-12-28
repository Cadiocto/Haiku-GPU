// SPDX-License-Identifier: MIT
// Included only in the alternative display driver. Stock RC2 is unchanged.
// Calls are serialized by the legacy driver's gLock.
#include "NativeDisplayOwner.h"
#include "CandidateBootExercise.h"
#ifdef N150_DESKTOP_SESSION
#include "NativeRenderService.h"
static n150_render_service_info* sDesktop=nullptr;
#endif
namespace {
n150_display_owner_info* sBoundOwner=nullptr;
uint64_t sPublisher=0;
bool sRetained=false;
bool sExerciseChecked=false;
constexpr char kCandidateTag[]="intel_extreme_n150_candidate";

// Only report the status of calls the panel path already makes. A successful
// display open and the result of the exercise are independent.
status_t panelTrace(const char* stage,status_t code)
{
	n150_session_tag prefix;
	const bool tagged=n150_session_prefix(prefix);
	dprintf("%sn150_route stage=%s status=%d%s\n",prefix,stage,int(code),tagged ? " end":"");
	return code;
}

status_t claimPanelOwner(const pci_info& p)
{
	if (p.bus || p.device!=2 || p.function || p.vendor_id!=0x8086
		|| p.device_id!=0x46d4 || p.revision || p.class_base!=PCI_display
		|| (p.header_type&0x7f) || p.u.h0.subsystem_vendor_id!=0x1e50
		|| p.u.h0.subsystem_id!=0x8039) return B_NOT_SUPPORTED;
	if (sBoundOwner || sRetained) return panelTrace("busy",B_BUSY);
	n150_display_owner_info* owner=nullptr;
	auto res=get_module(RENKU_N150_DISPLAY_OWNER,reinterpret_cast<module_info**>(&owner));
	panelTrace("owner_module",res);
	if (res!=B_OK) return res;
	if (!owner->panel || owner->panel->retained || !owner->screen || !owner->clone_ready) {
		put_module(RENKU_N150_DISPLAY_OWNER);
		return B_BUSY;
	}
	// Reserve before reading display registers or mapping the GOP aperture.
	// Use a resident module cookie, not a pointer to a disposable intel_info.
	const bool resident=owner->panel->nativeBcs;
	if (resident) {
		// Same kernel-only B_KEEP_LOADED cookie. Never re-reserve or
		// replace a live publisher, including after driver reload.
		if (owner->panel->area>=0 || owner->panel->temporary>=0 || owner->panel->address)
			res=B_BUSY;
	} else {
		res=gPCI->reserve_device(p.bus,p.device,p.function,kCandidateTag,owner);
		panelTrace("pci_reserve",res);
	}
	if (res!=B_OK) {
		put_module(RENKU_N150_DISPLAY_OWNER);
		return res;
	}
	sBoundOwner=owner;
	sPanel=owner->panel;
	*sPanel=n150_panel_record{};
	sPanel->nativeBcs=resident;
	return B_OK;
}
bool unbindPanelOwner(intel_info* info)
{
	if (!sBoundOwner || sRetained) return false;
	const pci_info& p=*info->pci;
#ifdef N150_DESKTOP_SESSION
	if (sDesktop) {
		if (!sPublisher || sDesktop->stop(sPublisher)!=B_OK
			|| put_module(RENKU_N150_RENDER_SERVICE)!=B_OK) {
			sRetained=sPanel->retained=true;
			return false;
		}
		sDesktop=nullptr;
	}
#endif
	// gLock -> owner mutex. Detach first drains picture() and revokes
	// new leases. The reservation and module ref are still ours.
	const bool detached=!sPublisher
		|| panelTrace("detach",sBoundOwner->detach(sPublisher))==B_OK;
	if (detached) sPublisher=0;
	const area_id area=sPanel->area;
	const bool revoked=area<0 || (area==info->panel_area
		&& panelTrace("revoke",vm_change_clones_to_null_areas(area))==B_OK);
	auto retain=[]() {
		sRetained=sPanel->retained=true;
		return false;
	};
	if (!detached || !revoked || sPanel->retained || sPanel->temporary>=0)
		return retain();
	if (area>=0) {
		if (panelTrace("panel_delete",delete_area(area))!=B_OK) return retain();
		info->panel_area=sPanel->area=-1;
		sPanel->address=nullptr;
	}
	if (!sPanel->nativeBcs) {
		const auto released=gPCI->unreserve_device(p.bus,p.device,p.function,kCandidateTag,sBoundOwner);
		if (panelTrace("pci_release",released)!=B_OK) return retain();
	}
	if (panelTrace("owner_put",put_module(RENKU_N150_DISPLAY_OWNER))!=B_OK)
		return retain();
	sPanel=nullptr;
	sBoundOwner=nullptr;
	return true;
}

status_t cloneOwnedPanel(intel_info* info,void* buffer,size_t length)
{
	mutex_lock(&gLock);
	const status_t result=info->open_count>0 && sPublisher && sBoundOwner
		&& !sRetained && sPanel && !sPanel->retained && info->panel_area==sPanel->area
		&& sBoundOwner->clone_ready && sBoundOwner->clone_ready(sPublisher)
		? n150_clone(info,buffer,length) : B_NOT_ALLOWED;
#ifdef N150_DESKTOP_SESSION
	// Authorization follows verified clone and copyout, never clone_ready.
	if (result==B_OK && sDesktop) panelTrace("desktop_bind",sDesktop->cloned(sPublisher));
#endif
	mutex_unlock(&gLock);
	return result;
}

// Called by the first open path only, after releasing gLock. This never
// touches the panel, reopens a device or attempts to start the exercise.
inline void emitPanelFinal()
{
	n150_session_tag prefix;
	n150_session_prefix(prefix);
	n150_candidate_boot_trace* trace=nullptr;
	if (get_module(RENKU_N150_BOOT_TRACE,reinterpret_cast<module_info**>(&trace))!=B_OK) {
		dprintf("%sn150_trace unavailable=module\n",prefix);
		return;
	}
	if (trace && trace->emit) trace->emit();
	if (put_module(RENKU_N150_BOOT_TRACE)!=B_OK)
		dprintf("%sn150_trace unavailable=release\n",prefix);
}

status_t openOwnedPanel(intel_info* p)
{
	auto res=claimPanelOwner(*p->pci);
	if (res!=B_OK) return res;
	p->panel_area=-1;
	res=n150_open(p);
	panelTrace("n150_open",res);
	if (res==B_OK) {
		res=sBoundOwner->attach(p->pci,p->panel_area,&sPublisher);
		panelTrace("attach",res);
	}
	if (res!=B_OK) unbindPanelOwner(p);
	else if (!sExerciseChecked && !sPanel->nativeBcs) {
		// Serialized by gLock. Reopening the panel must not recycle a
		// refused attempt even if the boot item later becomes readable.
		sExerciseChecked=true;
		n150_session_tag prefix;
		const bool haveSession=n150_session_prefix(prefix);
#ifdef N150_DESKTOP_SESSION
		n150_render_service_info* desktop=nullptr;
		if (haveSession && n150_session_matches(prefix)
			&& get_module(RENKU_N150_RENDER_SERVICE,reinterpret_cast<module_info**>(&desktop))==B_OK) {
			const auto rc=desktop && desktop->start && desktop->cloned && desktop->stop
				? desktop->start(sPublisher):B_NOT_SUPPORTED;
			panelTrace("desktop_start",rc);
			if (rc==B_OK) sDesktop=desktop;
			else if (put_module(RENKU_N150_RENDER_SERVICE)!=B_OK) sPanel->retained=true;
		}
#else
		n150_candidate_boot_exercise* exercise=nullptr;
		const auto loaded=get_module(RENKU_N150_BOOT_EXERCISE,
			reinterpret_cast<module_info**>(&exercise));
		if (panelTrace("exercise_module",loaded)==B_OK) {
			// A refused exercise does not fail the attached RC2 panel.
			if (!haveSession || !n150_session_matches(prefix)) {
				dprintf("n150_session_refused stage=panel reason=invalid_or_changed\n");
			} else if (exercise && exercise->start_once) {
				dprintf("%sn150_route stage=exercise_enter end\n",prefix);
				const auto result=exercise->start_once();
				panelTrace("exercise_return",result);
			} else panelTrace("exercise_invalid",B_BAD_DATA);
			if (put_module(RENKU_N150_BOOT_EXERCISE)!=B_OK)
				dprintf("%sn150_trace unavailable=exercise_release\n",prefix);
		}
#endif
	}
	return res;
}
}
