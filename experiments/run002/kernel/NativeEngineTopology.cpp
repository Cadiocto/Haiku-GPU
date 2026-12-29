// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <vm/vm_page.h>
#include "NativeEngineTopology.h"
#include "BcsDeviceState.h"
#include "ScanoutGgtt.h"

namespace n150_copy {
int32_t NativeEngineTopology::open(DmaRange bar,const BcsLease& lease)
{
	if (fArea>=0) return B_BUSY;
	if (lease.vendor!=0x8086 || lease.device!=0x46d4 || lease.subsystemVendor!=0x1e50
		|| lease.subsystemDevice!=0x8039 || lease.revision || !lease.cookie
		|| !bar.start || (bar.start&(kGen12BarBytes-1)) || bar.bytes!=kGen12BarBytes
		|| bar.start>kVaLimit-bar.bytes || !fOwner.held || !fOwner.held(fOwner.cookie,lease.cookie))
		return B_NOT_ALLOWED;
	const auto at=bar.start+0x9000; // 0x913c and 0x9140 are in the Gen12 GT wake read range
	const auto* page=vm_lookup_page(at/B_PAGE_SIZE);
	if (page && page->State()!=PAGE_STATE_UNUSED) return B_NOT_ALLOWED;
	fArea=map_physical_memory("n150 leased topology UC",at,B_PAGE_SIZE,
		B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&fRegisters);
	if (fArea<0) return fArea;
	if (!fRegisters) return close()==B_OK ? B_BAD_DATA:B_BUSY;
	fLease=lease;
	return B_OK;
}
bool NativeEngineTopology::read(Topology46d4& out)
{
	out={};
	const auto e=fLease.cookie;
	if (!e || fArea<0 || !fRegisters || !fOwner.held(fOwner.cookie,e))
		return false;
	const auto* r=static_cast<volatile const uint32_t*>(fRegisters);
	const TopologyFuseWords a{r[0x13c/4],r[0x140/4]},b{r[0x13c/4],r[0x140/4]};
	return fOwner.held(fOwner.cookie,e) && topology46d4(fLease.device,fLease.subsystemVendor,
		fLease.subsystemDevice,fLease.revision,e,a,b,out);
}
#if defined(N150_DESKTOP_SESSION) && defined(N150_DESKTOP_RCS)
bool NativeEngineTopology::sampleRcsFuses(uint64_t e,RenderPower& out)
{
	if (!e || e!=fLease.cookie || fArea<0 || !fRegisters || !fOwner.held(fOwner.cookie,e))
		return false;
	const auto* r=static_cast<volatile const uint32_t*>(fRegisters);
	const RenderPower observed{r[0x134/4],r[0x138/4],r[0x13c/4]};
	if (!fOwner.held(fOwner.cookie,e)) return false;
	out=observed;
	return true;
}
#endif
int32_t NativeEngineTopology::close()
{
	if (fArea>=0 && delete_area(fArea)!=B_OK) return B_BUSY;
	fArea=-1; fRegisters=nullptr; fLease={};
	return B_OK;
}
}
