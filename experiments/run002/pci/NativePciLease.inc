// SPDX-License-Identifier: MIT
// Included once in native pci.cpp, before the PCI::WriteConfig definition.
#include "NativePciLease.h"
#include "PciLeaseState.h"

namespace {
spinlock sN150ConfigLock=B_SPINLOCK_INITIALIZER;
n150_copy::PciLeaseState sN150Config;

bool n150ConfigTarget(uint8 domain,uint8 bus,uint8 device,uint8 function)
{
	return domain==0 && bus==0 && device==2 && !function;
}

bool n150SampleConfig(n150_copy::PciConfig& out)
{
	// Resolve through the real native resource tree. Never identify an
	// ACPI/IOMMU segment from this OS domain number.
	uint8 domain=255,bus=255,pm=0;
	if (!gPCI || gPCI->ResolveVirtualBus(0,&domain,&bus)!=B_OK
		|| !n150ConfigTarget(domain,bus,2,0)) return false;
	auto* dev=gPCI->FindDevice(domain,bus,2,0);
	if (!dev || !dev->parent || dev->parent->parent
		|| gPCI->FindCapability(dev,PCI_cap_id_pm,&pm)!=B_OK
		|| pm<0x40 || pm>0xf8 || (pm&3)) return false;
	const auto read=[&](uint16 off,uint8 size) { return gPCI->ReadConfig(dev,off,size); };
	out={read(0,4),read(0x2c,4),read(8,4),read(PCI_command,2),
		read(pm+PCI_pm_status,2),read(0x10,4),read(0x14,4),read(0x18,4),
		read(0x1c,4),read(0x50,2)};
	return out.admitted();
}

status_t n150AcquireConfig(uint64_t* serial)
{
	if (!serial) return B_BAD_VALUE;
	InterruptsSpinLocker _(sN150ConfigLock);
	if (sN150Config.writeBlocked()) return B_BUSY;
	n150_copy::PciConfig a{},b{};
	return n150SampleConfig(a) && n150SampleConfig(b) && sN150Config.acquire(a,b,*serial)
		? B_OK : B_NOT_ALLOWED;
}
bool n150CheckConfig(uint64_t serial)
{
	InterruptsSpinLocker _(sN150ConfigLock);
	n150_copy::PciConfig a{},b{};
	if (!sN150Config.writeBlocked()) return false;
	if (!n150SampleConfig(a) || !n150SampleConfig(b)) a={};
	return sN150Config.check(serial,a,b);
}
status_t n150ReleaseConfig(uint64_t serial)
{
	InterruptsSpinLocker _(sN150ConfigLock);
	n150_copy::PciConfig a{},b{};
	if (!sN150Config.writeBlocked()) return B_BUSY;
	if (!n150SampleConfig(a) || !n150SampleConfig(b)) a={};
	return sN150Config.check(serial,a,b) && sN150Config.release(serial) ? B_OK : B_BUSY;
}
status_t n150LeaseOps(int32 op,...)
{
	if (op==B_MODULE_INIT) return B_OK;
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	InterruptsSpinLocker _(sN150ConfigLock);
	return sN150Config.writeBlocked() ? B_BUSY : B_OK;
}
}
n150_pci_lease_info gN150PciLease={{RENKU_N150_PCI_LEASE,0,n150LeaseOps},
	n150AcquireConfig,n150CheckConfig,n150ReleaseConfig};
