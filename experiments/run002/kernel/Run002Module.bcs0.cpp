// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <PCI.h>
#include <stdlib.h>
#include <boot_item.h>
#include <frame_buffer_console.h>
#include <vm/vm_page.h>
#include "N150Layout.h"
#include "CopyJob.h"
#include "ProbePolicy.h"
#include "VtdWalk.h"
#include "Run002DmarSnapshot.h"
#include "Run002Probe.h"
#include "ProbeDmar.h"
#include "ScanoutGgtt.h"
#include "NativeDisplayOwner.h"
#include "NativePinProof.h"
#include "CandidateBootExercise.h"
#ifdef N150_M2_LIVE
#include "CandidateM2Module.h"
#endif
#include "CandidateBootProfile.h"
extern n150_candidate_boot_exercise gN150BootExercise;
extern n150_candidate_boot_profile gN150VendorProfile;

using namespace n150_copy;

// x86_64 has four usable kernel stack pages. Limit each local frame
// here to one page and leave room for the caller and nested inspections.
#if defined(__GNUC__) && !defined(__clang__)
# pragma GCC diagnostic error "-Wframe-larger-than=4096"
#endif

namespace {
DmaRange pciBar(const pci_info& gpu, unsigned i)
{
	const auto& h = gpu.u.h0;
	const uint8 type = h.base_register_flags[i];
	if (type & PCI_address_space) return {};
	uint64 base = h.base_registers[i], size = h.base_register_sizes[i];
	if ((type & PCI_address_type) == PCI_address_type_64) {
		if (i >= 5) return {};
		base |= uint64(h.base_registers[i+1]) << 32;
		size |= uint64(h.base_register_sizes[i+1]) << 32;
	}
	if (!base || !size || base >= kVaLimit || size > kVaLimit-base) return {};
	return {base,size};
}

bool nonRam(uint64_t base, size_t size)
{
	if (!base || !size || (base | size) & (B_PAGE_SIZE-1)
		|| base >= kVaLimit || size > kVaLimit-base) return false;
	for (size_t i = 0; i < size; i += B_PAGE_SIZE) {
		const auto* page = vm_lookup_page((base+i)/B_PAGE_SIZE);
		if (page && page->State() != PAGE_STATE_UNUSED) return false;
	}
	return true;
}

void probeBootFramebuffer(DmaRange regs, DmaRange aperture, bool pciMemory,
	n150_probe_report& report)
{
	size_t length = 0;
	const auto* fb = static_cast<const frame_buffer_boot_info*>(
		get_boot_item(FRAME_BUFFER_BOOT_INFO,&length));
	if (!fb || length < sizeof(*fb) || fb->area < 0) return;
	if (!n150_layout(fb->width,fb->height,fb->depth,fb->bytes_per_row,
			aperture.start,aperture.bytes,fb->physical_frame_buffer)) {
		report.bootLayoutMatch = N150_REJECTED;
		return;
	}
	report.bootLayoutMatch = N150_CONFIRMED;
	area_info area{};
	if (get_area_info(fb->area,&area) != B_OK
		|| reinterpret_cast<uintptr_t>(area.address) != fb->frame_buffer
		|| area.size < size_t(fb->bytes_per_row) * fb->height) {
		report.bootAreaMatch = N150_REJECTED;
		return;
	}
	report.bootAreaMatch = N150_CONFIRMED;
	report.bootStride = fb->bytes_per_row;
	if (!pciMemory || regs.bytes < 0x74000 || !nonRam(regs.start+0x70000,0x4000)) return;
	void* mapped = nullptr;
	const auto id = map_physical_memory("n150 review display RO",regs.start+0x70000,
		0x4000,B_ANY_KERNEL_ADDRESS | B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&mapped);
	if (id < 0) return;
	unsigned enabled = 0, matched = 0;
	bool stable = true;
	for (unsigned i = 0; i < 4; ++i) {
		const auto* p = reinterpret_cast<const volatile uint32_t*>(
			static_cast<const uint8_t*>(mapped) + i*0x1000 + 0x180);
		const uint32_t ctl=p[0], pitch=p[2], pos=p[3], dim=p[4], surf=p[7], off=p[9];
		if (p[0]!=ctl || p[2]!=pitch || p[3]!=pos || p[4]!=dim || p[7]!=surf || p[9]!=off
			|| ctl == UINT32_MAX) { stable = false; break; }
		if (!(ctl & UINT32_C(0x80000000))) continue;
		++enabled;
		matched += n150_plane(ctl,pitch,pos,dim,surf,off,
			fb->physical_frame_buffer-aperture.start,fb->bytes_per_row);
	}
	if (delete_area(id) == B_OK && stable)
		report.activeScanout = enabled == 1 && matched == 1 ? N150_CONFIRMED : N150_REJECTED;
	// A snapshot is not a reservation or proof of unchanged protected PTEs.
}

bool sampleVtd(uint64_t mmio, VtdSnapshot& out)
{
	if (!nonRam(mmio,B_PAGE_SIZE)) return false;
	void* mapped = nullptr;
	const auto id = map_physical_memory("n150 review remapper RO",mmio,B_PAGE_SIZE,
		B_ANY_KERNEL_ADDRESS | B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&mapped);
	if (id < 0) return false;
	const auto* reg = static_cast<const volatile uint32_t*>(mapped);
	const auto load = [&]() -> VtdSnapshot {
		const uint32_t version = reg[0], capLow = reg[2], capHigh = reg[3],
			ecapLow = reg[4], ecapHigh = reg[5], status = reg[7];
		return {version,status,uint64_t(capLow)|(uint64_t(capHigh)<<32),
			uint64_t(ecapLow)|(uint64_t(ecapHigh)<<32)};
	};
	const auto a = load(), b = load();
	if (delete_area(id) != B_OK || !stableVtd(a,b)) return false;
	out = b;
	return true;
}

// Read only after the independent platform checks. This is diagnostic,
// not a held owner or permission to write an invalid-looking slot.
ScanoutRead snapshotScanout(DmaRange regs,DmaRange aperture,
	const DmarLayout& layout,const DrhdObservation* before,n150_probe_report& report)
{
	if (report.identityDma != N150_CONFIRMED || report.activeScanout != N150_CONFIRMED)
		return ScanoutRead::NeedsIdentitySnapshot;
	if (report.revision != 0) return ScanoutRead::UnqualifiedPci;
	size_t length = 0;
	const auto* boot = static_cast<const frame_buffer_boot_info*>(
		get_boot_item(FRAME_BUFFER_BOOT_INFO,&length));
	if (!boot || length < sizeof(*boot)) return ScanoutRead::UnsupportedWindow;
	const auto fb = boot->physical_frame_buffer;
	pci_module_info* pci = nullptr;
	if (get_module(B_PCI_MODULE_NAME,reinterpret_cast<module_info**>(&pci)) != B_OK)
		return ScanoutRead::UnqualifiedPci;
	const auto cfg = [&](unsigned off,unsigned bytes) {
		return pci->read_pci_config(0,2,0,off,bytes);
	};
	const uint32_t ggc = cfg(0x50,2), cmd = cfg(PCI_command,2);
	const auto target = [&]() {
		return cfg(0,4) == UINT32_C(0x46d48086)
			&& cfg(0x2c,4) == UINT32_C(0x80391e50) && cmd < 0xffff
			&& (cmd & PCI_command_memory) && cfg(PCI_command,2) == cmd && cfg(0x50,2) == ggc;
	};
	const auto take = [&]() {
		if (!target()) return ScanoutRead::UnqualifiedPci;
		ScanoutWindow w{};
		if (!scanoutWindow(regs,aperture,fb,ggc,w) || !nonRam(w.mmio,w.bytes))
			return ScanoutRead::UnsupportedWindow;
		report.ggttTableKiB = w.tableKiB;
		auto* words = static_cast<uint64_t*>(malloc(kScanoutPages*sizeof(uint64_t)));
		if (!words) return ScanoutRead::MapFailed;
		void* mapped = nullptr;
		const area_id id = map_physical_memory("n150 review scanout GGTT RO",w.mmio,w.bytes,
			B_ANY_KERNEL_ADDRESS | B_UNCACHED_MEMORY,B_KERNEL_READ_AREA,&mapped);
		if (id < 0) { free(words); return ScanoutRead::MapFailed; }
		const auto* ptes = static_cast<const volatile uint64_t*>(mapped) + w.firstEntry;
		for (unsigned i = 0; i < kScanoutPages; ++i) words[i] = ptes[i];
		bool stable = true;
		for (unsigned i = 0; i < kScanoutPages; ++i)
			if (words[i] != ptes[i]) { stable = false; break; }
		const auto unmapped = delete_area(id);
		ScanoutInventory d{};
		const auto result = stable && unmapped == B_OK
			? collectScanout(words,kScanoutPages,d) : ScanoutRead::Unstable;
		free(words);
		if (result != ScanoutRead::Observed) return result;
		n150_probe_report updated{};
		probeBootFramebuffer(regs,aperture,(cmd & PCI_command_memory) != 0,updated);
		if (!target() || updated.activeScanout != N150_CONFIRMED
			|| boot->physical_frame_buffer != fb)
			return ScanoutRead::Unstable;
		// Check both remappers again; status after the mapping isn't a lock.
		for (unsigned i = 0; i < layout.unitCount; ++i) {
			VtdSnapshot raw{};
			if (!sampleVtd(layout.units[i].mmio,raw)
				|| raw.status != before[i].globalStatus)
				return ScanoutRead::Unstable;
		}
		report.ggttScanoutPages = d.pages;
		report.ggttScanoutRuns = d.runs;
		return ScanoutRead::Observed;
	};
	const auto result = take();
	put_module(B_PCI_MODULE_NAME);
	return result;
}


Preflight probePlatform(n150_probe_snapshot& snapshot)
{
	auto& report=snapshot.report;
	pci_module_info* pci = nullptr;
	if (get_module(B_PCI_MODULE_NAME, reinterpret_cast<module_info**>(&pci)) != B_OK)
		return Preflight::NoOwner;
	pci_info info{}, gpu{};
	unsigned at = 0;
	for (; at < 4096 && pci->get_nth_pci_info(at,&info) == B_OK; ++at) {
		if (info.bus != 0 || info.device != 2 || info.function != 0) continue;
		if (info.vendor_id != 0x8086 || info.device_id != 0x46d4
			|| (info.header_type & 0x7f) || info.class_base != 3
			|| info.u.h0.subsystem_vendor_id != 0x1e50 || info.u.h0.subsystem_id != 0x8039)
			continue;
		gpu = info;
		report.revision = info.revision;
		++report.deviceMatches;
	}
	const auto pciCommand = report.deviceMatches == 1
		? pci->read_pci_config(0,2,0,PCI_command,2) : UINT32_MAX;
	put_module(B_PCI_MODULE_NAME);
	// The enumerated PCI tuple does not identify a DMA-remapping segment
	// or pin a device owner. This step only filters the intended SKU.
	if (at == 4096 || report.deviceMatches != 1) {
		report.device = N150_REJECTED;
		return Preflight::UnsupportedDevice;
	}
	report.device = N150_CONFIRMED;
	const DmaRange protectedMmio[] = {pciBar(gpu,0),pciBar(gpu,2)};
	probeBootFramebuffer(protectedMmio[0],protectedMmio[1],
		pciCommand != UINT32_MAX && pciCommand != 0xffff && (pciCommand & PCI_command_memory),report);

	n150_dmar_snapshot_module_info* acpi = nullptr;
	report.dmarStage = N150_DMAR_MODULE;
	report.dmarStatus = get_module(RENKU_N150_DMAR_MODULE,
		reinterpret_cast<module_info**>(&acpi));
	if (report.dmarStatus != B_OK)
		return Preflight::DmarUnavailable;
	auto* bytes = static_cast<uint8_t*>(malloc(RENKU_N150_DMAR_CAPACITY));
	size_t actual = 0;
	const status_t status = bytes ? acpi->snapshot(bytes,RENKU_N150_DMAR_CAPACITY,&actual)
		: B_NO_MEMORY;
	put_module(RENKU_N150_DMAR_MODULE);
	report.dmarStatus = status;
	if (status != B_OK) {
		report.dmarStage = N150_DMAR_SNAPSHOT;
		if (!bytes || status == B_NO_MEMORY) report.dmarStage = N150_DMAR_ALLOCATION;
		else if (status == B_ENTRY_NOT_FOUND) report.dmarStage = N150_DMAR_MISSING;
		else if (status == B_NAME_IN_USE) report.dmarStage = N150_DMAR_DUPLICATE;
		else if (status == B_BUFFER_OVERFLOW) report.dmarStage = N150_DMAR_EXTENT;
		else if (status == B_NOT_SUPPORTED) report.dmarStage = N150_DMAR_ORIGIN_OR_COUNT;
		else if (status == B_BAD_DATA) report.dmarStage = N150_DMAR_INVALID;
		free(bytes);
		return Preflight::DmarUnavailable;
	}
	DmarLayout layout{};
	report.dmarStage = decodeProbeDmar(bytes,actual,RENKU_N150_DMAR_CAPACITY,
		report,layout);
	free(bytes);
	report.dmar = report.dmarStage == N150_DMAR_OK ? N150_CONFIRMED : N150_REJECTED;
	if (report.dmarStage != N150_DMAR_OK) return Preflight::DmarUnavailable;
	report.drhdCount = layout.unitCount;
	report.rmrrCount = layout.rangeCount;
	report.hostAddressBits = layout.addressBits;
	const auto coverage = assessIdentityDma(layout,nullptr,0);
	report.firmwareCoverage = coverage == IdentityDma::UnknownStatus
		? N150_CONFIRMED : N150_REJECTED;
	DrhdObservation observed[16]{};
	unsigned known = 0;
	for (unsigned i = 0; i < layout.unitCount; ++i) {
		const auto& unit = layout.units[i];
		auto& dst = report.units[i];
		dst.segment = unit.segment;
		dst.endpoint = unit.endpointN150;
		dst.includeAll = unit.includeAll;
		observed[i].mmio = unit.mmio;
		if (coverage != IdentityDma::UnknownStatus
			|| !drhdWindow(unit.mmio,layout,protectedMmio,2)) continue;
		VtdSnapshot raw{};
		if (!sampleVtd(unit.mmio,raw)) continue;
		// Record capabilities from the existing stable RO sample. Never
		// log RTADDR, physical addresses, or infer ownership from this.
		if (!unit.segment && unit.endpointN150 && !unit.includeAll) {
			snapshot.cap=raw.cap; snapshot.ecap=raw.ecap;
			dprintf("n150_run002: IGD CAP=%08x%08x ECAP=%08x%08x "
				"SAGAW=%02x MGAW=%u preferred_AW=%u\n",
				unsigned(raw.cap>>32),unsigned(raw.cap),
				unsigned(raw.ecap>>32),unsigned(raw.ecap),
				unsigned((raw.cap>>8)&31),unsigned((raw.cap>>16)&63)+1,
				unsigned(vtdPreferred(vtdWalks(raw.cap))));
		}
		++known;
		dst.sample = N150_CONFIRMED; dst.status = raw.status; dst.version = raw.version;
		observed[i] = {unit.mmio,raw.status,true};
	}
	if (report.firmwareCoverage != N150_CONFIRMED) return Preflight::DrhdUnresolved;
	if (known != layout.unitCount) return Preflight::TranslationUnverified;
	report.vtd = N150_CONFIRMED; // complete status snapshot, not an attachment
	switch (assessIdentityDma(layout,observed,layout.unitCount)) {
		case IdentityDma::TranslationEnabled:
			report.identityDma = N150_REJECTED;
			return Preflight::DmaOwnershipUnverified;
		case IdentityDma::Candidate:
			report.identityDma = N150_CONFIRMED;
			report.ggttSample = static_cast<uint32_t>(
				snapshotScanout(protectedMmio[0],protectedMmio[1],layout,observed,report));
			return Preflight::DmaOwnershipUnverified;
		default:
			return Preflight::TranslationUnverified;
	}

}

status_t probe(n150_probe_snapshot* result, size_t size)
{
	if (!result || size != sizeof(*result)) return B_BAD_VALUE;
	n150_probe_snapshot snapshot{};
	auto& report=snapshot.report;
	report.magic = N150_REPORT_MAGIC;
	report.version = N150_REPORT_VERSION;
	report.bytes = sizeof(report);
	// Diagnostics have no lease or submit authority. A CopyJob contains
	// two full BLT reference buffers and cannot live on the kernel stack.
	// Keep the old empty JobProof rejection if inspection ever says Ready.
	const auto reason = probePlatform(snapshot);
	report.blocker = static_cast<uint32>(reason == Preflight::Ready
		? Preflight::UnsupportedDevice : reason);
	report.submissionEnabled = 0;
	report.nativePinProof=static_cast<uint32_t>(nativePinProof());
	n150_display_owner_info* owner=nullptr;
	if (get_module(RENKU_N150_DISPLAY_OWNER,reinterpret_cast<module_info**>(&owner))==B_OK) {
		report.nativeDisplayModule=1;
		owner->observe(&report.nativeDisplayState);
		put_module(RENKU_N150_DISPLAY_OWNER);
	}

	*result = snapshot;
	return B_OK;
}

status_t ops(int32 op, ...)
{
	return op == B_MODULE_INIT || op == B_MODULE_UNINIT ? B_OK : B_BAD_VALUE;
}

n150_probe_module_info sInfo = {{RENKU_N150_NO_SUBMIT_MODULE,0,ops},probe};
}
extern "C" {
module_info* modules[] = {&gN150BootExercise.info,&gN150VendorProfile.info,
	&sInfo.info,&gN150BootTrace.info,&gN150BootSubmission.info,
#ifdef N150_M2_LIVE
	&gN150BootM2.info,
#endif
	nullptr};
}
