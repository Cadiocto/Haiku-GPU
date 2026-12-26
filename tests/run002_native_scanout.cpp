// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <PCI.h>
#include <boot_item.h>
#include <frame_buffer_console.h>
#include <vm/vm_page.h>
#include "../experiments/run002/owner/NativeScanout.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;

constexpr uint64_t kBar0=0x40000000,kBar2=0x80000000,kPhys=0x30000000,kOffset=0x200000;
constexpr size_t kBytes=4800*1920;
static uint32_t planes[4096];
static uint64_t ptes[5*4096/8];
static frame_buffer_boot_info boot{9,kBar2+kOffset,1200,1920,32,4800};
static unsigned maps,deletes;
static bool changeOnUnmap,aliasPanel;

const void* get_boot_item(const char*,size_t* s) { *s=sizeof(boot); return &boot; }
status_t get_area_info(area_id a,area_info* out)
{
	assert(a==17);
	*out={planes,kBytes}; // only the address is inspected; no pixel access
	return B_OK;
}
status_t get_memory_map(const void* ptr,size_t n,physical_entry* out,int32_t count)
{
	assert(ptr==planes && n==kBytes && count==1);
	*out={boot.physical_frame_buffer+unsigned(aliasPanel)*4096,kBytes};
	return B_OK;
}
const vm_page* vm_lookup_page(uint64_t) { return nullptr; }
area_id map_physical_memory(const char*,uint64_t at,size_t size,unsigned spec,unsigned protection,void** out)
{
	assert(spec==(B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY) && protection==B_KERNEL_READ_AREA);
	++maps;
	if (at==kBar0+0x70000) { assert(size==sizeof(planes)); *out=planes; return 1; }
	assert(at==kBar0+kGen12GttOffset+4096 && size==sizeof(ptes));
	*out=ptes; return 2;
}
status_t delete_area(area_id a)
{
	++deletes;
	if (a==2 && changeOnUnmap) planes[0x180/4+7]+=4096;
	return B_OK;
}
int main()
{
	pci_info p{};
	auto& h=p.u.h0;
	h.base_register_flags[0]=h.base_register_flags[2]=4;
	h.base_registers[0]=kBar0; h.base_register_sizes[0]=kGen12BarBytes;
	h.base_registers[2]=kBar2; h.base_register_sizes[2]=0x10000000;
	auto* plane=planes+0x180/4;
	plane[0]=0x84000000; plane[2]=75; plane[4]=1919U<<16|1199U; plane[7]=plane[11]=kOffset;
	for (unsigned i=0;i<kScanoutPages;++i) ptes[i]=kPhys+i*4096+1;
	const DmaRange stolen{kPhys,32u<<20};
	NativeScanoutInfo a{},b{};
	assert(sampleNativeScanout(p,17,stolen,64,a) && a.backing.pages==2250
		&& a.backing.runs==1 && a.active.offset==kOffset && maps==deletes);
	assert(!sampleNativeScanout(p,17,{kBar2,32u<<20},64,b)); // stolen aliases BAR aperture
	aliasPanel=true;
	assert(!sampleNativeScanout(p,17,stolen,64,b) && maps==3);
	aliasPanel=false;
	boot.bytes_per_row=4864;
	assert(!sampleNativeScanout(p,17,stolen,64,b) && maps==3);
	boot.bytes_per_row=4800;
	ptes[0]=(stolen.start+stolen.bytes)|1;
	assert(!sampleNativeScanout(p,17,stolen,64,b) && maps==deletes);
	ptes[0]=kPhys+1;
	changeOnUnmap=true;
	assert(!sampleNativeScanout(p,17,stolen,64,b) && maps==deletes);
	plane[7]=plane[11]=kOffset;
	changeOnUnmap=false;
	assert(sampleNativeScanout(p,17,stolen,64,b) && sameNativeScanout(a,b));
	// Only the primary pipeline remains eligible. Both the programmed
	// and the live surface must agree, even before the first PTE read.
	assert(a.pipe==1 && a.ggc==64);
	auto reject=[&](uint32_t& reg,uint32_t mask) {
		const auto before=maps;
		reg^=mask;
		assert(!sampleNativeScanout(p,17,stolen,64,b) && maps==deletes && maps==before+1);
		reg^=mask;
	};
	reject(plane[11],4096);
	reject(plane[0],1u<<23); reject(plane[0],1u<<19); reject(plane[0],1u<<9);
	for (unsigned i=0;i<4;++i) {
		auto* c=planes+i*1024+0x80/4;
		reject(c[0],0x22); reject(c[1],4096); reject(c[11],4096);
		for (unsigned j=2;j<=5;++j) {
			auto* s=c+j*64;
			reject(s[0],0x80000000U); reject(s[7],4096); reject(s[11],4096);
			s[7]=s[11]=4096;
			assert(!sampleNativeScanout(p,17,stolen,64,b));
			s[7]=s[11]=0;
		}
	}
	assert(sampleNativeScanout(p,17,stolen,128,b) && !sameNativeScanout(a,b));
	for (unsigned i=0;i<=11;++i) { plane[3072+i]=plane[i]; plane[i]=0; }
	assert(sampleNativeScanout(p,17,stolen,64,b) && b.pipe==4 && !sameNativeScanout(a,b));
	for (unsigned i=0;i<=11;++i) { plane[i]=plane[3072+i]; plane[3072+i]=0; }
	ptes[0]=(kPhys+16*1024*1024)|1;
	assert(sampleNativeScanout(p,17,stolen,64,b) && !sameNativeScanout(a,b));
	puts("PASS: native scanout gate matches BAR2, exact stride, unique live primary, four cursors, 16 sprite controls and stolen physical PTEs");
}
