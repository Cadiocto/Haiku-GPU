// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <lock.h>
#include "NativeDisplayOwner.h"
#include "DisplayOwnerState.h"

namespace {
mutex sLock;
n150_copy::DisplayOwnerState sState;
area_id sArea=-1;

bool exact(const pci_info& p)
{
	return p.vendor_id==0x8086 && p.device_id==0x46d4 && p.revision==0
		&& p.bus==0 && p.device==2 && !p.function && !(p.header_type & 0x7f)
		&& p.class_base==PCI_display
		&& p.u.h0.subsystem_vendor_id==0x1e50 && p.u.h0.subsystem_id==0x8039;
}

bool surface(area_id area)
{
	area_info info{};
	return area>=0 && get_area_info(area,&info)==B_OK && info.address
		&& info.size >= size_t(4800*1920);
}

status_t attach(const pci_info* pci, int32_t area, uint64_t* serial)
{
	if (!pci || !serial || !exact(*pci)) return B_BAD_VALUE;
	mutex_lock(&sLock);
	const status_t r = !surface(area) ? B_BAD_DATA
		: sState.attach(UINT64_C(0x80391e5046d48086),*serial) ? B_OK : B_BUSY;
	if (r==B_OK) sArea=area;
	mutex_unlock(&sLock);
	return r;
}

status_t detach(uint64_t serial)
{
	mutex_lock(&sLock);
	const bool ok=sState.detach(serial);
	if (ok) sArea=-1;
	const bool retain=sState.renderBound() || sState.lost();
	mutex_unlock(&sLock);
	return !ok ? B_BAD_VALUE : retain ? B_BUSY : B_OK;
}

status_t observe(uint32_t* state)
{
	if (!state) return B_BAD_VALUE;
	mutex_lock(&sLock);
	*state=sState.lost() ? 3 : sState.renderBound() ? 2 : sState.display() ? 1 : 0;
	mutex_unlock(&sLock);
	return B_OK;
}

status_t hold(uint64_t* lease)
{
	if (!lease) return B_BAD_VALUE;
	mutex_lock(&sLock);
	const bool ok=surface(sArea) && sState.take(sState.display(),*lease);
	mutex_unlock(&sLock);
	return ok ? B_OK : B_BUSY;
}

bool check(uint64_t lease)
{
	mutex_lock(&sLock);
	const bool ok=sState.held(lease) && surface(sArea);
	mutex_unlock(&sLock);
	return ok;
}

status_t release(uint64_t lease,bool knownUnpublishedOrRetired)
{
	mutex_lock(&sLock);
	const bool ok=sState.drop(lease,knownUnpublishedOrRetired);
	mutex_unlock(&sLock);
	return ok ? B_OK : B_BUSY;
}

status_t ops(int32 op,...)
{
	if (op==B_MODULE_INIT) { mutex_init(&sLock,"n150 display owner"); return B_OK; }
	if (op==B_MODULE_UNINIT) {
		// Live/detaching clients retain their module reference. Do not
		// unload on loss even if an erroneous caller drops its reference.
		if (sState.display() || sState.renderBound() || sState.lost()) return B_BUSY;
		mutex_destroy(&sLock);
		return B_OK;
	}
	return B_BAD_VALUE;
}
n150_display_owner_info sOwner={{RENKU_N150_DISPLAY_OWNER,0,ops},
	attach,detach,observe,hold,check,release};
}
extern "C" {
module_info* modules[]={&sOwner.info,nullptr};
}
