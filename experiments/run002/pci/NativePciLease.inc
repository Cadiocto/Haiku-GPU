// SPDX-License-Identifier: MIT
// Included once in native pci.cpp, before the PCI::WriteConfig definition.
#include "Run002DmarSnapshot.h"
#include <lock.h>
#include <vm/vm_page.h>
#include "NativePciLease.h"
#include "Segment0.h"
#include "PciLeaseState.h"

namespace {
spinlock sN150ConfigLock=B_SPINLOCK_INITIALIZER;
n150_copy::PciLeaseState sN150Config;
mutex sN150ViewLock;
area_id sN150View=-1;
uint64_t sN150EcamPhysical=0;
const volatile uint32_t* sN150Ecam=nullptr;

status_t n150MapEcam()
{
	if (sN150View>=0) return B_OK;
	n150_dmar_snapshot_module_info* acpi=nullptr;
	auto s=get_module(RENKU_N150_MCFG_MODULE,reinterpret_cast<module_info**>(&acpi));
	if (s!=B_OK) return s;
	uint8_t table[60]{};
	size_t bytes=0;
	s=acpi->snapshot(table,sizeof(table),&bytes);
	put_module(RENKU_N150_MCFG_MODULE);
	n150_copy::Ecam0 ecam{};
	if (s!=B_OK || !n150_copy::segment0(table,bytes,ecam)) return B_BAD_DATA;
	const auto* page=vm_lookup_page(ecam.config/B_PAGE_SIZE);
	if (page && page->State()!=PAGE_STATE_UNUSED) return B_BAD_DATA;
	void* map=nullptr;
	const auto a=map_physical_memory("n150 segment 0 ECAM",ecam.config,B_PAGE_SIZE,
		B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&map);
	if (a<0) return a;
	{
		InterruptsSpinLocker _(sN150ConfigLock);
		sN150View=a;
		sN150EcamPhysical=ecam.config;
		sN150Ecam=static_cast<const volatile uint32_t*>(map);
	}
	return B_OK;
}

#ifdef __HAIKU__
// All updates under sN150ConfigLock. Emit only after leaving the spin lock.
struct N150ConfigCounts {
	unsigned long long checks,reads,ecam,us;
};
N150ConfigCounts sConfigCounts{};
#endif
bool n150ConfigTarget(uint8 domain,uint8 bus,uint8 device,uint8 function)
{
	return domain==0 && bus==0 && device==2 && !function;
}

bool n150SampleConfig(n150_copy::PciConfig& out)
{
	// Resolve through the real native resource tree. Never identify an
	// ACPI/IOMMU segment from this OS domain number.
	uint8 domain=255,bus=255,pm=0;
	if (!sN150Ecam || !gPCI || gPCI->ResolveVirtualBus(0,&domain,&bus)!=B_OK
		|| !n150ConfigTarget(domain,bus,2,0)) return false;
	auto* dev=gPCI->FindDevice(domain,bus,2,0);
	if (!dev || !dev->parent || dev->parent->parent
		|| gPCI->FindCapability(dev,PCI_cap_id_pm,&pm)!=B_OK
		|| pm<0x40 || pm>0xf8 || (pm&3)) return false;
	const auto read=[&](uint16 off,uint8 size) {
#ifdef __HAIKU__
		++sConfigCounts.reads;
#endif
		return gPCI->ReadConfig(dev,off,size);
	};
	out={read(0,4),read(0x2c,4),read(8,4),read(PCI_command,2),
		read(pm+PCI_pm_status,2),read(0x10,4),read(0x14,4),read(0x18,4),
		read(0x1c,4),read(0x50,2),read(0xc0,4),read(0xc4,4)};
	const auto reg=[&](unsigned off) {
#ifdef __HAIKU__
		++sConfigCounts.ecam;
#endif
		return sN150Ecam[off/4];
	};
	const auto word=[&](unsigned off) { return (reg(off)>>(8*(off&2)))&65535; };
	const n150_copy::PciConfig raw{reg(0),reg(0x2c),reg(8),word(PCI_command),
		word(pm+PCI_pm_status),reg(0x10),reg(0x14),reg(0x18),reg(0x1c),word(0x50),
		reg(0xc0),reg(0xc4)};
	return (reg(pm)&255)==PCI_cap_id_pm && out.admitted() && out.same(raw);
}

status_t n150AcquireConfig(uint64_t* serial)
{
	if (!serial) return B_BAD_VALUE;
	MutexLocker vm(sN150ViewLock);
	const auto status=n150MapEcam();
	if (status!=B_OK) return status;
	InterruptsSpinLocker _(sN150ConfigLock);
	if (sN150Config.writeBlocked()) return B_BUSY;
	n150_copy::PciConfig a{},b{};
	return n150SampleConfig(a) && n150SampleConfig(b) && sN150Config.acquire(a,b,*serial)
		? B_OK : B_NOT_ALLOWED;
}
bool n150CheckConfig(uint64_t serial)
{
	InterruptsSpinLocker _(sN150ConfigLock);
#ifdef __HAIKU__
	++sConfigCounts.checks;
	const auto start=system_time();
#endif
	n150_copy::PciConfig a{},b{};
	if (!sN150Config.writeBlocked()) return false;
	if (!n150SampleConfig(a) || !n150SampleConfig(b)) a={};
	const bool result=sN150Config.check(serial,a,b);
#ifdef __HAIKU__
	sConfigCounts.us+=system_time()-start;
#endif
	return result;
}
status_t n150ReleaseConfig(uint64_t serial)
{
#ifdef __HAIKU__
	N150ConfigCounts summary{};
	{
#endif
	InterruptsSpinLocker _(sN150ConfigLock);
	n150_copy::PciConfig a{},b{};
	if (!sN150Config.writeBlocked()) return B_BUSY;
	if (!n150SampleConfig(a) || !n150SampleConfig(b)) a={};
	if (!sN150Config.check(serial,a,b) || !sN150Config.release(serial)) return B_BUSY;
#ifdef __HAIKU__
	summary=sConfigCounts;
	sConfigCounts={};
	}
	dprintf("tl17_pci checks=%llu direct=%llu ecam=%llu check_us=%llu\n",
		summary.checks,summary.reads,summary.ecam,summary.us);
#endif
	return B_OK;
}
status_t n150ReadStolen(uint64_t serial,uint64_t* base,uint64_t* bytes,uint32_t* ggc,uint64_t* ecamPage)
{
	if (!base || !bytes || !ggc || !ecamPage) return B_BAD_VALUE;
	InterruptsSpinLocker _(sN150ConfigLock);
	n150_copy::PciConfig a{},b{};
	if (!sN150Config.writeBlocked()) return B_NOT_ALLOWED;
	if (!n150SampleConfig(a) || !n150SampleConfig(b)) a={};
	if (!sN150Config.check(serial,a,b)) return B_BUSY;
	if (!n150_copy::stolenAllocation(a.ggc,a.bdsmLo,a.bdsmHi,*base,*bytes)) return B_BAD_DATA;
	*ggc=a.ggc;
	*ecamPage=sN150EcamPhysical;
	return B_OK;
}
status_t n150LeaseOps(int32 op,...)
{
	if (op==B_MODULE_INIT) { mutex_init(&sN150ViewLock,"n150 ECAM view"); return B_OK; }
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	{
		InterruptsSpinLocker _(sN150ConfigLock);
		if (sN150Config.writeBlocked()) return B_BUSY;
		sN150Ecam=nullptr;
	}
	if (sN150View>=0 && delete_area(sN150View)!=B_OK) return B_BUSY;
	sN150View=-1;
	mutex_destroy(&sN150ViewLock);
	return B_OK;
}
}
n150_pci_lease_info gN150PciLease={{RENKU_N150_PCI_LEASE,0,n150LeaseOps},
	n150AcquireConfig,n150CheckConfig,n150ReleaseConfig,n150ReadStolen};
