// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <lock.h>
#include "NativeDisplayOwner.h"
#include "DisplayOwnerState.h"
#include "NativePciLease.h"
#include "NativeScanout.h"

namespace {
mutex sLock;
n150_copy::DisplayOwnerState sState;
area_id sArea=-1;
n150_pci_lease_info* sPciLease=nullptr;
uint64_t sConfigEpoch=0;
pci_info sPci{};
n150_copy::NativeScanoutInfo sBacking{};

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
	if (r==B_OK) { sArea=area; sPci=*pci; }
	mutex_unlock(&sLock);
	return r;
}

status_t detach(uint64_t serial)
{
	mutex_lock(&sLock);
	const bool ok=sState.detach(serial);
	if (ok) { sArea=-1; sPci={}; }
	const bool retain=sState.renderBound() || sState.lost() || sPciLease;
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

bool sample(n150_copy::NativeScanoutInfo& out)
{
	n150_copy::DmaRange stolen{};
	uint32_t ggc=0;
	uint64_t ecam=0;
	if (!sPciLease || sPciLease->stolen(sConfigEpoch,&stolen.start,&stolen.bytes,&ggc,&ecam)!=B_OK
		|| !ecam || !n150_copy::sampleNativeScanout(sPci,sArea,stolen,ggc,out)
		|| !sPciLease->check(sConfigEpoch)) return false;
	out.ecam={ecam,4096};
	out.pciIdentity=uint32_t(sPci.device_id)<<16|sPci.vendor_id;
	out.pciSubsystem=uint32_t(sPci.u.h0.subsystem_id)<<16|sPci.u.h0.subsystem_vendor_id;
	out.revision=sPci.revision;
	return true;
}

status_t scanout(uint64_t serial,n150_copy::NativeScanoutInfo* out)
{
	if (!out) return B_BAD_VALUE;
	mutex_lock(&sLock);
	bool ok=sState.held(serial) && sPciLease;
	if (ok) {
		n150_copy::NativeScanoutInfo now{};
		ok=sample(now) && n150_copy::sameNativeScanout(sBacking,now);
		if (ok) *out=now;
		else sState.drop(serial,false);
	}
	mutex_unlock(&sLock);
	return ok ? B_OK : B_NOT_ALLOWED;
}

status_t picture(uint64_t lease,void* copy,bool compare)
{
	mutex_lock(&sLock);
	area_info info{};
	status_t status=B_NOT_ALLOWED;
	const size_t bytes=4800*1920;
	if (copy && sState.held(lease) && sPciLease && sPciLease->check(sConfigEpoch)
		&& get_area_info(sArea,&info)==B_OK && info.address && info.size>=bytes) {
		// WC aperture. Read only the exact active linear surface.
		asm volatile("mfence" ::: "memory");
		auto* src=static_cast<const volatile uint32_t*>(info.address);
		auto* dst=static_cast<uint32_t*>(copy);
		status=B_OK;
		for (size_t i=0;i<bytes/4;++i) {
			if (!compare) dst[i]=src[i];
			else if (dst[i]!=src[i]) { status=B_BAD_DATA; break; }
		}
		if (!sPciLease->check(sConfigEpoch)) status=B_NOT_ALLOWED;
	}
	mutex_unlock(&sLock);
	return status;
}

status_t hold(uint64_t* lease)
{
	if (!lease) return B_BAD_VALUE;
	mutex_lock(&sLock);
	const auto result=[&]() -> status_t {
		if (!sState.display() || sState.renderBound() || sState.lost()
			|| sPciLease || !surface(sArea)) return B_BUSY;
		auto status=get_module(RENKU_N150_PCI_LEASE,
			reinterpret_cast<module_info**>(&sPciLease));
		if (status!=B_OK) { sPciLease=nullptr; return status; }
		status=sPciLease->acquire(&sConfigEpoch);
		if (status!=B_OK) {
			put_module(RENKU_N150_PCI_LEASE);
			sPciLease=nullptr;
			return status;
		}
		if (sample(sBacking) && sState.take(sState.display(),*lease)) return B_OK;
		if (sPciLease->release(sConfigEpoch)!=B_OK) return B_BUSY;
		put_module(RENKU_N150_PCI_LEASE);
		sPciLease=nullptr; sConfigEpoch=0; sBacking={};
		return B_BUSY;
	}();
	mutex_unlock(&sLock);
	return result;
}

bool check(uint64_t lease)
{
	mutex_lock(&sLock);
	bool ok=sState.held(lease) && sPciLease;
	if (ok && (!surface(sArea) || !sPciLease->check(sConfigEpoch))) {
		sState.drop(lease,false); // irreversible revocation on a live mismatch
		ok=false;
	}
	mutex_unlock(&sLock);
	return ok;
}

status_t release(uint64_t lease,bool knownUnpublishedOrRetired)
{
	mutex_lock(&sLock);
	bool ok=false;
	if (sState.held(lease) && sPciLease) {
		if (knownUnpublishedOrRetired && sPciLease->release(sConfigEpoch)==B_OK) {
			put_module(RENKU_N150_PCI_LEASE);
			sPciLease=nullptr; sConfigEpoch=0; sBacking={};
			ok=sState.drop(lease,true);
		} else sState.drop(lease,false);
	}
	mutex_unlock(&sLock);
	return ok ? B_OK : B_BUSY;
}

status_t ops(int32 op,...)
{
	if (op==B_MODULE_INIT) { mutex_init(&sLock,"n150 display owner"); return B_OK; }
	if (op==B_MODULE_UNINIT) {
		// Live/detaching clients retain their module reference. Do not
		// unload on loss even if an erroneous caller drops its reference.
		if (sState.display() || sState.renderBound() || sState.lost() || sPciLease) return B_BUSY;
		mutex_destroy(&sLock);
		return B_OK;
	}
	return B_BAD_VALUE;
}
n150_display_owner_info sOwner={{RENKU_N150_DISPLAY_OWNER,0,ops},
	attach,detach,observe,hold,check,release,scanout,picture};
}
extern "C" {
module_info* modules[]={&sOwner.info,nullptr};
}
