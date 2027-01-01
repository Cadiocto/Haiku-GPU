// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <lock.h>
#include <vm/vm.h>
#include <boot_item.h>
#include <frame_buffer_console.h>
#include "NativeDisplayOwner.h"
#include "DisplayOwnerState.h"
#include "NativePciLease.h"
#include "NativeScanout.h"
#include "GgttGate.h"

namespace {
mutex sLock;
n150_copy::DisplayOwnerState sState;
area_id sArea=-1;
n150_pci_lease_info* sPciLease=nullptr;
uint64_t sConfigEpoch=0;
pci_info sPci{};
// Scratch belongs to the serialized resident module, never the kernel stack.
n150_copy::NativeScanoutInfo sBacking{},sNow{};
n150_panel_record sPanel{},sExpected{};
int32_t sScanTemporary=-1;
bool sShared=false;
#ifdef N150_DESKTOP_SESSION
// One kernel-owned RAM publisher under sLock. The DAC/PCI lease, the
// scanout gate and the RAM generation are distinct lifetimes. No receipt
// is supplied by the caller. A revoked FINISH is never a clean return.
struct RamOwner {
	const n150_cpu_display* service;
	n150_cpu_binding binding;
	uint64_t lease,finishedToken;
	bool paused,taken,confirmed,presented;
};
RamOwner sRam{};
#endif
const n150_scanout_gate* sGate=nullptr;
bool sCaptured=false;
n150_gate_backing sRuns{};
void backing()
{
	static_assert(n150_copy::kScanoutRuns==sizeof(sRuns.ranges)/sizeof(sRuns.ranges[0]));
	sRuns.aperture={sBacking.bar2.start,sBacking.bar2.bytes};
	sRuns.count=sBacking.backing.runs;
	for (uint32_t i=0;i<sRuns.count;++i) {
		const auto& range=sBacking.backing.physical[i];
		sRuns.ranges[i]={range.start,range.bytes};
	}
}
uint64_t sGateToken=0,sGateEpoch=0;
const n150_scanout_gate* gateService()
{
	size_t n=0;
	auto* gate=static_cast<const n150_scanout_gate*>(get_boot_item(RENKU_SCANOUT_GATE_ITEM,&n));
	if (!gate || n!=sizeof(*gate) || gate->version!=kN150ScanoutVersion || gate->size!=n || !gate->acquire
		|| !gate->confirm || !gate->check || !gate->enter || !gate->leave || !gate->finish || !gate->share)
		return nullptr;
	return gate;
}
constexpr size_t kBytes=4800*1920;

bool exact(const pci_info& p)
{
	return p.vendor_id==0x8086 && p.device_id==0x46d4 && p.revision==0
		&& p.bus==0 && p.device==2 && !p.function && !(p.header_type & 0x7f)
		&& p.class_base==PCI_display
		&& p.u.h0.subsystem_vendor_id==0x1e50 && p.u.h0.subsystem_id==0x8039;
}

bool surface(area_id area,const n150_panel_record& m,bool physical=true)
{
	// WC is provenance of a successful *strong* map request, not a bit
	// in area_info. No VM type mutation, user grant or second BAR2 map.
	area_info info{};
	if (area<0 || area!=m.area || !m.address || (uintptr_t(m.address)&4095)
		|| m.pitch!=4800 || !m.physical || (m.physical&4095)
		|| m.spec!=(B_ANY_KERNEL_ADDRESS|B_WRITE_COMBINING_MEMORY)
		|| m.protection!=B_KERNEL_READ_AREA || sScanTemporary>=0
		|| get_area_info(area,&info)!=B_OK || info.area!=area
		|| info.team!=B_SYSTEM_TEAM || info.lock!=B_FULL_LOCK
		|| info.size!=kBytes || info.address!=m.address
		|| (info.protection&~uint32_t(B_SHARED_AREA))!=B_KERNEL_READ_AREA)
		return false;
	if (!physical) return true;
	// Only query a live, exclusively managed fully wired kernel mapping.
	// get_memory_map() must never be used to probe an arbitrary user VA.
	physical_entry region{};
	size_t length=0;
	const auto* fb=static_cast<const frame_buffer_boot_info*>(
		get_boot_item(FRAME_BUFFER_BOOT_INFO,&length));
	return fb && length>=sizeof(*fb) && fb->physical_frame_buffer==m.physical
		&& fb->width==1200 && fb->height==1920 && fb->depth==32 && fb->bytes_per_row==4800
		&& get_memory_map(m.address,kBytes,&region,1)==B_OK
		&& region.address==m.physical && region.size==kBytes;
}

status_t attach(const pci_info* pci, int32_t area, uint64_t* serial)
{
	if (!pci || !serial || !exact(*pci)) return B_BAD_VALUE;
	mutex_lock(&sLock);
	const status_t r = sPanel.retained || !surface(area,sPanel) ? B_BAD_DATA
		: sState.attach(UINT64_C(0x80391e5046d48086),*serial) ? B_OK : B_BUSY;
	if (r==B_OK) { sArea=area; sExpected=sPanel; sPci=*pci; sShared=false; }
	mutex_unlock(&sLock);
	return r;
}

status_t detach(uint64_t serial)
{
	mutex_lock(&sLock);
	const bool ok=sState.detach(serial);
	if (ok) { sArea=-1; sPci={}; }
	bool retain=sState.renderBound() || sState.lost() || sPciLease || sGate || sScanTemporary>=0;
#ifdef N150_DESKTOP_SESSION
	if (ok && sRam.service) retain=sPanel.retained=true;
#endif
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
	if (!sPciLease || !sPciLease->check(sConfigEpoch) || !surface(sArea,sExpected)
		|| sPciLease->stolen(sConfigEpoch,&stolen.start,&stolen.bytes,&ggc,&ecam)!=B_OK
		|| !ecam || !n150_copy::sampleNativeScanout(sPci,sArea,stolen,ggc,out,&sScanTemporary)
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
		ok=sample(sNow) && n150_copy::sameNativeScanout(sBacking,sNow);
		if (ok) *out=sNow;
		else sState.drop(serial,false);
	}
	mutex_unlock(&sLock);
	return ok ? B_OK : B_NOT_ALLOWED;
}

bool current(uint64_t lease)
{
	if (!sState.held(lease)) return false;
	const bool ok=sample(sNow)
		&& n150_copy::sameNativeScanout(sBacking,sNow)
		&& surface(sArea,sExpected) && sPciLease->check(sConfigEpoch);
	// A stale caller cannot poison a valid holder. A failed check on
	// the *live* generation cannot be repaired by observing it again.
	if (!ok) sState.drop(lease,false);
	return ok;
}

#ifdef N150_DESKTOP_SESSION
// Caller holds the panel driver lock before sLock. The console callbacks
// touch only kernel-owned memory and never call back into this module.
class RamGuard {
public:
	RamGuard() { mutex_lock(&sLock); }
	~RamGuard() { mutex_unlock(&sLock); }
	RamGuard(const RamGuard&)=delete;
	RamGuard& operator=(const RamGuard&)=delete;
};
bool ramIdentity(const n150_cpu_binding& b)
{
	return b.publisher && b.publisher==sState.display() && b.generation
		&& b.panel>=0 && b.panel==sArea && b.team>0 && b.team!=B_SYSTEM_TEAM
		&& !sState.lost() && !sShared && !sPanel.retained && sPanel.area==sArea
		&& sPanel.address==sExpected.address && sPanel.physical==sExpected.physical
		&& sPanel.pitch==sExpected.pitch && sPanel.protection==sExpected.protection
		&& sPanel.spec==sExpected.spec;
}
bool ramBound(const n150_cpu_binding& b)
{
	return sRam.service && ramIdentity(b) && b.publisher==sRam.binding.publisher
		&& b.panel==sRam.binding.panel && b.team==sRam.binding.team
		&& b.generation==sRam.binding.generation;
}
bool ramIdle()
{
	return !sState.renderBound() && !sPciLease && !sGate && !sGateToken && !sGateEpoch
		&& sScanTemporary<0 && surface(sArea,sExpected);
}
status_t ramOpen(const n150_cpu_binding& b,int32_t* staging)
{
	RamGuard guard;
	if (!staging || !ramIdentity(b) || sRam.service || !ramIdle() || sPanel.nativeBcs)
		return B_NOT_ALLOWED;
	size_t n=0;
	const auto* r=static_cast<const n150_cpu_display*>(get_boot_item(RENKU_CPU_DISPLAY_ITEM,&n));
	if (!r || n!=sizeof(*r) || r->size!=n || r->version!=2 || !r->open || !r->publish
		|| !r->pause || !r->activate || !r->resume || !r->close) return B_NOT_SUPPORTED;
	int32_t id=-1;
	const auto rc=r->open(b,&id);
	if (rc!=B_OK) return rc;
	// The driver may clone only the new, private staging area. A GOP
	// mapping has similar geometry and permissions. Exclude it by ID
	// and by address independently of the console's page checks.
	size_t length=0;
	const auto* fb=static_cast<const frame_buffer_boot_info*>(
		get_boot_item(FRAME_BUFFER_BOOT_INFO,&length));
	area_info info{};
	if (id<0 || id==sArea || !fb || length<sizeof(*fb) || id==fb->area
		|| get_area_info(id,&info)!=B_OK || info.area!=id || info.team!=B_SYSTEM_TEAM
		|| !info.address || (uintptr_t(info.address)&4095) || info.lock!=B_FULL_LOCK
		|| info.address==sExpected.address || uintptr_t(info.address)==fb->frame_buffer
		|| info.size!=kBytes || info.protection!=(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA)) {
		if (r->close(b)!=B_OK) sPanel.retained=true;
		return B_BAD_DATA;
	}
	sRam.service=r;
	sRam.binding=b;
	*staging=id;
	return B_OK;
}
status_t ramPublish(const n150_cpu_update& q)
{
	RamGuard guard;
	if (!ramBound(q.binding)) return B_NOT_ALLOWED;
	if (sRam.paused) {
		if (!sRam.presented || !sRam.confirmed || !sGate || sGateEpoch!=sRam.lease
			|| !current(sRam.lease) || sGate->check(sGateToken,false)!=N150_GATE_OK)
			return B_NOT_ALLOWED;
	} else if (!ramIdle()) return B_NOT_ALLOWED;
	return sRam.service->publish(q);
}
status_t ramPause(const n150_cpu_binding& b)
{
	RamGuard guard;
	if (!ramBound(b) || sRam.paused || sRam.lease || !ramIdle()) return B_NOT_ALLOWED;
	const auto rc=sRam.service->pause(b);
	if (rc==B_OK) sRam.paused=true;
	return rc;
}
status_t ramResume(const n150_cpu_binding& b,uint64_t generation)
{
	RamGuard guard;
	// No hold or an abandoned hold before TAKE needs no scanout token.
	// After TAKE, FINISH and release_display must BOTH have succeeded.
	if (!ramBound(b) || generation<=b.generation || !sRam.paused || !ramIdle()
		|| (sRam.taken && (!sRam.finishedToken || !sRam.lease))) return B_NOT_ALLOWED;
	const auto rc=sRam.service->resume(b,generation,sRam.finishedToken,
		sRam.taken ? sRam.lease:0);
	if (rc==B_OK) {
		sRam.binding.generation=generation;
		sRam.paused=sRam.presented=false;
	}
	return rc;
}
status_t ramClose(const n150_cpu_binding& b)
{
	RamGuard guard;
	if (!ramBound(b) || sRam.paused || !ramIdle()) return B_NOT_ALLOWED;
	const auto rc=sRam.service->close(b);
	if (rc==B_OK) sRam={};
	return rc;
}

bool present(uint64_t serial,uint64_t epoch)
{
	mutex_lock(&sLock);
	bool ok=serial && serial==sState.display() && epoch && epoch==sGateEpoch
		&& sCaptured && !sShared && sGate && sGate->present && !sPanel.retained
		&& current(epoch);
	if (ok && sRam.service) {
		// Exclusive RAM session. No transition to Shared or MayClone.
		ok=ramBound(sRam.binding) && sRam.paused && sRam.lease==epoch && sRam.confirmed
			&& !sRam.presented && sGate->check(sGateToken,false)==N150_GATE_OK
			&& sRam.service->activate(sRam.binding,sGateToken,epoch)==B_OK;
		if (ok) sRam.presented=true;
	} else if (ok) {
		ok=sGate->present(serial,epoch,sGateToken,sArea)==N150_GATE_OK;
		if (ok) sShared=true;
	}
	mutex_unlock(&sLock);
	return ok;
}
bool mutablePanel(uint64_t epoch)
{
	mutex_lock(&sLock);
	const bool ram=sRam.presented && ramBound(sRam.binding) && sRam.lease==epoch;
	const bool result=(sShared || ram) && sGate && epoch==sGateEpoch && current(epoch)
		&& sGate->check(sGateToken,true)==N150_GATE_OK;
	mutex_unlock(&sLock);
	return result;
}
#endif
bool cloneReady(uint64_t serial)
{
	mutex_lock(&sLock);
#ifdef N150_DESKTOP_SESSION
	if (sRam.service) {
		mutex_unlock(&sLock);
		return false;
	}
	if (sGate && sShared) {
		const bool ok=serial && serial==sState.display() && !sPanel.retained
			&& current(sGateEpoch) && sGate->check(sGateToken,false)==N150_GATE_OK;
		mutex_unlock(&sLock);
		return ok;
	}
#endif
	const auto* gate=gateService();
	const bool ok=serial && serial==sState.display() && !sState.lost()
		&& !sState.renderBound() && !sPciLease && !sGate && surface(sArea,sExpected)
		&& gate && gate->share(sArea)==N150_GATE_OK;
	if (ok) sShared=true; // irrevocable even on a failed user copyout
	mutex_unlock(&sLock);
	return ok;
}

// gLock -> platform mutex -> owner mutex. The kernel service never calls
// back into a driver. The service's range barrier survives module teardown.
int32_t screenLocked(uint64_t e,n150_screen_op op,bool recovery)
{
	if (!e) return N150_GATE_LOST;
	// Even a lost lease must balance an already linearized operation.
	if (op==N150_SCREEN_LEAVE && sGate && e==sGateEpoch)
		return sGate->leave(sGateToken,recovery);
	if (!sState.held(e) || !sPciLease) return N150_GATE_LOST;
	// One fresh double hardware sample per confirmed observation. No
	// borrowing across calls, even with an unchanged lease generation.
	if ((op==N150_SCREEN_AUDIT && !surface(sArea,sExpected,false))
		|| !sPciLease->check(sConfigEpoch)) {
		sState.drop(e,false);
		return N150_GATE_LOST;
	}
	if (op==N150_SCREEN_TAKE) {
		if (sGate || sShared) return N150_GATE_ALIAS;
#ifdef N150_DESKTOP_SESSION
		if (sRam.service && (!ramBound(sRam.binding) || !sRam.paused || sRam.lease!=e
			|| sRam.taken)) return N150_GATE_BUSY;
#endif
		auto* service=gateService();
		if (!service) return N150_GATE_UNAVAILABLE;
		size_t length=0;
		const auto* fb=static_cast<const frame_buffer_boot_info*>(
			get_boot_item(FRAME_BUFFER_BOOT_INFO,&length));
		area_info gop{},primary{};
		if (!current(e) || !fb || length<sizeof(*fb) || fb->area<0
			|| get_area_info(fb->area,&gop)!=B_OK || gop.area!=fb->area
			|| gop.team!=B_SYSTEM_TEAM || uintptr_t(gop.address)!=fb->frame_buffer
			|| gop.size!=kBytes || gop.lock!=B_FULL_LOCK
			|| gop.protection!=(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA)
			|| get_area_info(sArea,&primary)!=B_OK || primary.protection!=B_KERNEL_READ_AREA)
			return N150_GATE_ALIAS;
		uint64_t token=0;
		backing();
		const auto r=service->acquire(sState.display(),e,sExpected.physical,
			kBytes,fb->area,sArea,&sRuns,&token);
		if (r!=N150_GATE_OK) return r;
		sCaptured=false;
		sGate=service; sGateToken=token; sGateEpoch=e;
#ifdef N150_DESKTOP_SESSION
		if (sRam.service) sRam.taken=true;
#endif
		if (!token) { sState.drop(e,false); return N150_GATE_LOST; }
#if defined(__HAIKU__) && defined(N150_DESKTOP_RCS)
		// Already retained pci_info. The boot ledger records the vendor
		// and subsystem IDs. Add only the file identity fields it omits.
		const auto& h=sPci.u.h0;
		dprintf("N150_BCS_PCI publisher=%llu gen=%llu bus=%u slot=%u function=%u class=%u bar0_flags=%u bar2_flags=%u\n",
			(unsigned long long)sState.display(),(unsigned long long)e,
			unsigned(sPci.bus),unsigned(sPci.device),unsigned(sPci.function),
			(unsigned(sPci.class_base)<<16)|(unsigned(sPci.class_sub)<<8)|sPci.class_api,
			unsigned(h.base_register_flags[0]),unsigned(h.base_register_flags[2]));
#endif
		return N150_GATE_OK;
	}
	if (!sGate || e!=sGateEpoch || !sGateToken) return N150_GATE_LOST;
	if (op==N150_SCREEN_CONFIRM) {
		if (!current(e)) return N150_GATE_LOST;
		backing();
		// This call follows proof of a cold remapper, under the same lease.
		const auto& mem=sBacking.stolen;
		for (uint32_t i=0;i<sRuns.count;++i) {
			const auto& range=sRuns.ranges[i];
			if (range.start<mem.start || range.bytes>mem.bytes
				|| range.start-mem.start>mem.bytes-range.bytes) return N150_GATE_ALIAS;
		}
		const auto result=sGate->confirm(sGateToken,&sRuns);
		if (result!=N150_GATE_OK) return result;
		// Bind a verified, PCI-leased GTTMMADR only after the backing
		// barrier is confirmed. No GGTT page is granted by this call.
		const auto* gate=n150_copy::ggttGate();
		if (!gate || !gate->bind || !gate->allocate || !gate->control
			|| !gate->attach || !gate->detach) return N150_GATE_UNAVAILABLE;
		if (!gate->bind(e,sBacking.bar0.start,sBacking.ggc)) return N150_GATE_ALIAS;
#ifdef N150_DESKTOP_SESSION
		if (sRam.service) sRam.confirmed=true;
#endif
		return N150_GATE_OK;
	}
	if (op==N150_SCREEN_KEEP_PCI) {
		// During the serialized first open only. A single resident
		// publisher already has the reservation and the PCI config lease.
		if (recovery || sShared || !current(e) || sPanel.nativeBcs
			|| sGate->check(sGateToken,false)!=N150_GATE_OK) return N150_GATE_LOST;
		sPanel.nativeBcs=true;
		return N150_GATE_OK;
	}
	if (op==N150_SCREEN_AUDIT) {
		if (recovery || sGate->check(sGateToken,true)!=N150_GATE_OK)
			return N150_GATE_LOST;
		return sGate->check(sGateToken,false)==N150_GATE_OK
			? N150_GATE_OK : N150_SCREEN_RECOVERY_ONLY;
	}
	if (op==N150_SCREEN_CHECK) return sGate->check(sGateToken,recovery);
	if (op==N150_SCREEN_ENTER) return sGate->enter(sGateToken,recovery);
	if (op!=N150_SCREEN_FINISH || !current(e)) return N150_GATE_LOST;
	const auto result=sGate->finish(sGateToken);
	if (result==N150_GATE_OK || result==N150_GATE_RETURNED_REVOKED) {
#ifdef N150_DESKTOP_SESSION
		if (sRam.service && result==N150_GATE_OK && sRam.taken && sRam.lease==e)
			sRam.finishedToken=sGateToken;
#endif
		sGate=nullptr; sGateToken=sGateEpoch=0;
	}
	return result;
}
int32_t screen(uint64_t e,n150_screen_op op,bool recovery)
{
	mutex_lock(&sLock);
#ifdef __HAIKU__
	static unsigned long long audits,elapsed;
	const auto start=system_time();
#endif
	const int32_t r=screenLocked(e,op,recovery);
#ifdef __HAIKU__
	if (op==N150_SCREEN_AUDIT) { ++audits; elapsed+=system_time()-start; }
	const auto count=audits,us=elapsed;
	if (op==N150_SCREEN_FINISH) audits=elapsed=0;
#endif
	mutex_unlock(&sLock);
#ifdef __HAIKU__
	if (op==N150_SCREEN_FINISH)
		dprintf("tl17_owner audits=%llu inclusive_us=%llu\n",count,us);
#endif
	return r;
}
bool exclusive(uint64_t e)
{
	return screen(e,N150_SCREEN_CHECK,false)==N150_GATE_OK;
}

status_t picture(uint64_t lease,void* copy,bool compare)
{
	mutex_lock(&sLock);
	status_t status=B_NOT_ALLOWED;
	const size_t bytes=kBytes;
	const uintptr_t dstBase=uintptr_t(copy), srcBase=uintptr_t(sExpected.address);
	// Only an already captured baseline may be read during recovery.
	const bool recovery=sCaptured;
	if ((!compare || sCaptured) && copy && !(dstBase&3) && dstBase<=UINTPTR_MAX-bytes
		&& (dstBase+bytes<=srcBase || (dstBase>=srcBase && dstBase-srcBase>=bytes))
		&& current(lease) && sGate && sGateEpoch==lease
		&& screenLocked(lease,N150_SCREEN_ENTER,recovery)==N150_GATE_OK) {
		// WC aperture. Read only the exact active linear surface.
		asm volatile("mfence" ::: "memory");
		auto* src=static_cast<const volatile uint32_t*>(sExpected.address);
		auto* dst=static_cast<uint32_t*>(copy);
		status=B_OK;
		for (size_t i=0;i<bytes/4;++i) {
			if (!compare) dst[i]=src[i];
			else if (dst[i]!=src[i]) { status=B_BAD_DATA; break; }
		}
		asm volatile("mfence" ::: "memory");
		if (screenLocked(lease,N150_SCREEN_LEAVE,recovery)!=N150_GATE_OK
			|| !current(lease)) status=B_NOT_ALLOWED;
		if (status==B_OK && !compare) sCaptured=true;
	}
	mutex_unlock(&sLock);
	return status;
}

status_t hold(uint64_t* lease)
{
	if (!lease) return B_BAD_VALUE;
	mutex_lock(&sLock);
	const auto result=[&]() -> status_t {
#ifdef N150_DESKTOP_SESSION
		if (sRam.service && (!ramBound(sRam.binding) || !sRam.paused || sRam.lease)) return B_BUSY;
#endif
		if (sPanel.nativeBcs || !sState.display() || sState.renderBound() || sState.lost()
			|| sPciLease || !surface(sArea,sExpected)) return B_BUSY;
		auto status=get_module(RENKU_N150_PCI_LEASE,
			reinterpret_cast<module_info**>(&sPciLease));
		if (status!=B_OK) { sPciLease=nullptr; return status; }
		status=sPciLease->acquire(&sConfigEpoch);
		if (status!=B_OK) {
			if (put_module(RENKU_N150_PCI_LEASE)==B_OK) sPciLease=nullptr;
			else sPanel.retained=true;
			return status;
		}
		if (sample(sBacking) && sState.take(sState.display(),*lease)) {
#ifdef N150_DESKTOP_SESSION
			if (sRam.service) sRam.lease=*lease;
#endif
			return B_OK;
		}
		if (sScanTemporary>=0 || sPciLease->release(sConfigEpoch)!=B_OK) return B_BUSY;
		if (put_module(RENKU_N150_PCI_LEASE)!=B_OK) {
			sPanel.retained=true;
			return B_BUSY;
		}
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
	if (ok && (!surface(sArea,sExpected,false) || !sPciLease->check(sConfigEpoch))) {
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
		if (knownUnpublishedOrRetired && !sGate && sScanTemporary<0 && sPciLease->release(sConfigEpoch)==B_OK
			&& put_module(RENKU_N150_PCI_LEASE)==B_OK) {
			sPciLease=nullptr; sConfigEpoch=0; sBacking={};
			ok=sState.drop(lease,true);
#ifdef N150_DESKTOP_SESSION
			// Platform qualification probes the PCI/display lease before
			// NativeIdentityBackend takes the real screen epoch. Only the
			// fully released, pre-TAKE probe can admit another hold.
			if (ok && sRam.service && !sRam.taken && sRam.lease==lease) sRam.lease=0;
#endif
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
		if (sState.display() || sState.renderBound() || sState.lost() || sPciLease || sGate || sPanel.retained || sPanel.nativeBcs) return B_BUSY;
#ifdef N150_DESKTOP_SESSION
		if (sRam.service) return B_BUSY;
#endif
		mutex_destroy(&sLock);
		return B_OK;
	}
	return B_BAD_VALUE;
}
n150_display_owner_info sOwner={{RENKU_N150_DISPLAY_OWNER,B_KEEP_LOADED,ops},
	attach,detach,observe,hold,check,release,scanout,picture,&sPanel,exclusive,cloneReady,screen
#ifdef N150_DESKTOP_SESSION
	,present,mutablePanel,ramOpen,ramPublish,ramPause,ramResume,ramClose
#endif
};
}
extern "C" {
module_info* modules[]={&sOwner.info,nullptr};
}
