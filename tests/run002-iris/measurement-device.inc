// SPDX-License-Identifier: MIT
// RAM device identity shared by the standalone validator and desktop tests.
#ifdef N150_BOOTSTRAP_PCI
using MeasuredPci=pci_info;
#elif defined(N150_PCI_RECORD)
using uchar=unsigned char;
using uint32=uint32_t;
#include "PciInfo.inc"
#else
struct MeasuredPci {
	uint16_t vendor_id,device_id;
	uint8_t bus,device,function,revision,class_api,class_sub,class_base,header_type;
	struct { struct {
		uint16_t subsystem_id,subsystem_vendor_id;
		uint32_t base_registers[6],base_register_sizes[6];
		uint8_t base_register_flags[6];
	} h0; } u;
};
#endif

constexpr Qualified46d4 profile{0x46d4,0x1e50,0x8039,0,0,EngineLayout::AdlNGen12Lp,
	{UINT64_C(0x160000000),16u<<20},{UINT64_C(0x270000000),256u<<20},{0x50010000,4096},
	{254u<<20,2u<<20},{0xfed90000,0xfed91000}};
DmarLayout dmar{};
NativeScanoutInfo scan{};
MeasuredPci pci{};
void initDevice()
{
	dmar.addressBits=39;
	dmar.unitCount=2;
	for (unsigned i=0;i<2;++i) dmar.units[i].mmio=profile.remapper[i];
	scan.pciIdentity=0x46d48086;
	scan.pciSubsystem=0x80391e50;
	scan.bar0=profile.bar0;
	scan.bar2=profile.bar2;
	scan.ecam=profile.ecam;
	scan.backing.pages=kScanoutPages;
	scan.active={4096,kScanoutPages*4096};
	pci.vendor_id=0x8086;
	pci.device_id=profile.device;
	pci.device=2;
	pci.class_base=3;
	for (unsigned n:{0u,2u}) {
		auto bar=n?profile.bar2:profile.bar0;
		pci.u.h0.base_register_flags[n]=4;
		pci.u.h0.base_registers[n]=uint32_t(bar.start);
		pci.u.h0.base_registers[n+1]=uint32_t(bar.start>>32);
		pci.u.h0.base_register_sizes[n]=uint32_t(bar.bytes);
	}
	pci.u.h0.subsystem_vendor_id=profile.subsystemVendor;
	pci.u.h0.subsystem_id=profile.subsystemDevice;
}
