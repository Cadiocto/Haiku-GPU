// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <PCI.h>
#include <boot_item.h>
#include <frame_buffer_console.h>
#include <stdlib.h>
#include <vm/vm_page.h>
#include "NativeScanout.h"
#include "N150Layout.h"

namespace n150_copy {
namespace {
DmaRange getBar(const pci_info& p,unsigned b)
{
	const auto& h=p.u.h0;
	const unsigned flags=h.base_register_flags[b];
	if (flags&PCI_address_space || (flags&PCI_address_type)!=PCI_address_type_64) return {};
	return {uint64_t(h.base_registers[b])|(uint64_t(h.base_registers[b+1])<<32),
		uint64_t(h.base_register_sizes[b])|(uint64_t(h.base_register_sizes[b+1])<<32)};
}
bool validRange(DmaRange r)
{
	return r.start && r.bytes && ((r.start|r.bytes)&4095)==0 && r.start<kVaLimit
		&& r.bytes<=kVaLimit-r.start;
}
bool contains(DmaRange parent,DmaRange child)
{
	return validRange(parent) && validRange(child) && child.start>=parent.start
		&& child.bytes<=parent.bytes && child.start-parent.start<=parent.bytes-child.bytes;
}
bool disjoint(DmaRange a,DmaRange b)
{
	return a.start>=b.start+b.bytes || b.start>=a.start+a.bytes;
}
bool reserved(DmaRange r)
{
	if (!validRange(r)) return false;
	for (uint64_t n=0;n<r.bytes;n+=4096) {
		const auto* p=vm_lookup_page((r.start+n)/4096);
		if (p && p->State()!=PAGE_STATE_UNUSED) return false;
	}
	return true;
}
bool removeTemporary(area_id area,int32_t* retained)
{
	if (delete_area(area)==B_OK) return true;
	if (retained) *retained=area;
	return false;
}
// ADL-N uses the ADL-P Xe_LPD display (v13). See Linux i915 v6.18
// display/{intel_display_device.c,skl_universal_plane_regs.h,intel_cursor_regs.h}.
// Admit only a single linear RGB primary in the render lease. Even an
// inactive surface with a stale/pending base is outside this boot profile.
// The ordinary RC2 panel open and the frozen layout helpers are unchanged.
bool plane(DmaRange bar,uint64_t offset,uint8_t& active,int32_t* retained)
{
	const DmaRange r{bar.start+0x70000,0x4000};
	if (!contains(bar,r) || !reserved(r)) return false;
	void* map=nullptr;
	const auto area=map_physical_memory("n150 held scanout plane UC",r.start,r.bytes,
		B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&map);
	if (area<0) return false;
	if (!map) { removeTemporary(area,retained); return false; }
	uint8_t found=0;
	bool stable=true;
	for (unsigned i=0;i<4 && stable;++i) {
		const auto* cursor=reinterpret_cast<const volatile uint32_t*>(
			static_cast<const uint8_t*>(map)+i*4096+0x80);
		// CURCNTR mode, CURBASE and CURSURFLIVE.
		const auto mode=cursor[0];
		if ((mode&0x27) || cursor[1] || cursor[11] || cursor[0]!=mode
			|| cursor[1] || cursor[11]) {
			stable=false;
			break;
		}
		for (unsigned n=1;n<=5;++n) {
			const auto* p=cursor+n*(0x100/4);
			const auto ctl=p[0],surf=p[7],live=p[11];
			if (ctl==UINT32_MAX || surf!=live || p[0]!=ctl || p[7]!=surf || p[11]!=live) {
				stable=false;
				break;
			}
			if (!(ctl&0x80000000U)) {
				if (surf) { stable=false; break; }
				continue;
			}
			const auto pitch=p[2],pos=p[3],dim=p[4],off=p[9];
			// Also exclude ICL+ extended format, YUV420 Y and ASYNC_FLIP.
			if (n!=1 || found || (ctl&0x00880200U) || p[2]!=pitch || p[3]!=pos
				|| p[4]!=dim || p[9]!=off || p[0]!=ctl || p[7]!=surf || p[11]!=live
				|| !n150_plane(ctl,pitch,pos,dim,surf,off,offset,4800)) {
				stable=false;
				break;
			}
			found=uint8_t(i+1);
		}
	}
	if (!removeTemporary(area,retained) || !stable || !found || (active && active!=found))
		return false;
	active=found;
	return true;
}
bool equal(DmaRange a,DmaRange b) { return a.start==b.start && a.bytes==b.bytes; }
}

bool sampleNativeScanout(const pci_info& p,int32_t panel,DmaRange stolen,uint32_t ggc,
	NativeScanoutInfo& out,int32_t* retained)
{
	if (retained && *retained>=0) return false;
	NativeScanoutInfo tmp{};
	tmp.bar0=getBar(p,0); tmp.bar2=getBar(p,2); tmp.stolen=stolen;
	if (!validRange(tmp.bar0) || !validRange(tmp.bar2) || stolen.bytes>(UINT64_C(512)<<20)
		|| !reserved(stolen) || !disjoint(stolen,tmp.bar0) || !disjoint(stolen,tmp.bar2)
		|| panel<0) return false;
	size_t length=0;
	const auto* boot=static_cast<const frame_buffer_boot_info*>(
		get_boot_item(FRAME_BUFFER_BOOT_INFO,&length));
	if (!boot || length<sizeof(*boot) || boot->area<0 || boot->bytes_per_row!=4800
		|| !n150_layout(boot->width,boot->height,boot->depth,boot->bytes_per_row,
			tmp.bar2.start,tmp.bar2.bytes,boot->physical_frame_buffer)) return false;
	area_info info{};
	physical_entry region{};
	if (get_area_info(panel,&info)!=B_OK || !info.address || info.size!=4800*1920
		|| get_memory_map(info.address,4800*1920,&region,1)!=B_OK
		|| region.address!=boot->physical_frame_buffer || region.size!=4800*1920) return false;
	const auto start=region.address-tmp.bar2.start;
	ScanoutWindow window{};
	if (!disjoint(tmp.bar0,tmp.bar2)
		|| !scanoutWindow(tmp.bar0,tmp.bar2,region.address,ggc,window)
		|| !reserved({window.mmio,window.bytes})
		|| !plane(tmp.bar0,start,tmp.pipe,retained)) return false;
	tmp.ggc=uint16_t(ggc);
	auto* words=static_cast<uint64_t*>(malloc(kScanoutPages*sizeof(uint64_t)));
	if (!words) return false;
	void* map=nullptr;
	const auto area=map_physical_memory("n150 held scanout GGTT UC",window.mmio,window.bytes,
		B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&map);
	if (area<0) { free(words); return false; }
	if (!map) { removeTemporary(area,retained); free(words); return false; }
	const auto* ptes=static_cast<const volatile uint64_t*>(map)+window.firstEntry;
	for (unsigned i=0;i<kScanoutPages;++i) words[i]=ptes[i];
	bool ok=true;
	for (unsigned i=0;i<kScanoutPages;++i) {
		if (ptes[i]!=words[i]) { ok=false; break; }
	}
	if (!removeTemporary(area,retained)) ok=false;
	if (ok) ok=collectScanout(words,kScanoutPages,tmp.backing)==ScanoutRead::Observed;
	free(words);
	if (!ok || !plane(tmp.bar0,start,tmp.pipe,retained)) return false;
	// Preliminary profile rejection only. Address identity is not granted
	// here. The owner qualifies these ranges at CONFIRM after TES-off.
	for (unsigned i=0;i<tmp.backing.runs;++i)
		if (!contains(stolen,tmp.backing.physical[i])) return false;
	tmp.active={start,4800*1920};
	out=tmp;
	return true;
}

bool sameNativeScanout(const NativeScanoutInfo& a,const NativeScanoutInfo& b)
{
	if (a.pciIdentity!=b.pciIdentity || a.pciSubsystem!=b.pciSubsystem || a.revision!=b.revision
		|| a.pipe!=b.pipe || a.ggc!=b.ggc
		|| !a.backing.pages || a.backing.pages!=b.backing.pages || !a.backing.runs
		|| a.backing.runs>kScanoutRuns || a.backing.runs!=b.backing.runs
		|| a.active.offset!=b.active.offset || a.active.bytes!=b.active.bytes
		|| !equal(a.bar0,b.bar0) || !equal(a.bar2,b.bar2) || !equal(a.stolen,b.stolen) || !equal(a.ecam,b.ecam))
		return false;
	for (unsigned i=0;i<a.backing.runs;++i)
		if (!equal(a.backing.physical[i],b.backing.physical[i])) return false;
	return true;
}
}
