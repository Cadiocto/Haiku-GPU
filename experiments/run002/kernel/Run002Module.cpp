// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <PCI.h>
#include <stdlib.h>
#include "CopyJob.h"
#include "DmaAdmission.h"
#include "Run002DmarSnapshot.h"
#include "Run002Probe.h"

using namespace n150_copy;

namespace {
Preflight probePlatform(n150_probe_report& report)
{
	pci_module_info* pci = nullptr;
	if (get_module(B_PCI_MODULE_NAME, reinterpret_cast<module_info**>(&pci)) != B_OK)
		return Preflight::NoOwner;
	pci_info info{};
	unsigned at = 0;
	for (; at < 4096 && pci->get_nth_pci_info(at,&info) == B_OK; ++at) {
		if (info.bus != 0 || info.device != 2 || info.function != 0) continue;
		if (info.vendor_id != 0x8086 || info.device_id != 0x46d4
			|| (info.header_type & 0x7f) || info.class_base != 3
			|| info.u.h0.subsystem_vendor_id != 0x1e50 || info.u.h0.subsystem_id != 0x8039)
			continue;
		report.revision = info.revision;
		++report.deviceMatches;
	}
	put_module(B_PCI_MODULE_NAME);
	// The enumerated PCI tuple does not identify a DMA-remapping segment
	// or pin a device owner. This step only filters the intended SKU.
	if (at == 4096 || report.deviceMatches != 1) return Preflight::UnsupportedDevice;

	n150_dmar_snapshot_module_info* acpi = nullptr;
	if (get_module(RENKU_N150_DMAR_MODULE,reinterpret_cast<module_info**>(&acpi)) != B_OK)
		return Preflight::DmarUnavailable;
	auto* bytes = static_cast<uint8_t*>(malloc(RENKU_N150_DMAR_CAPACITY));
	size_t actual = 0;
	const status_t status = bytes ? acpi->snapshot(bytes,RENKU_N150_DMAR_CAPACITY,&actual)
		: B_NO_MEMORY;
	put_module(RENKU_N150_DMAR_MODULE);
	DmarLayout layout{};
	const bool valid = status == B_OK && decodeDmar(bytes,actual,layout);
	free(bytes);
	report.dmarState = valid ? 2 : 1;
	if (!valid) return Preflight::DmarUnavailable;
	report.drhdCount = layout.unitCount;
	report.rmrrCount = layout.rangeCount;
	report.hostAddressBits = layout.addressBits;
	switch (assessIdentityDma(layout,nullptr,0)) {
		case IdentityDma::AmbiguousScope:
		case IdentityDma::NoOwner:
		case IdentityDma::BadInventory:
			return Preflight::DrhdUnresolved;
		default:
			// A DMAR table does not supply live GSTS, attachment ownership or
			// DMA pin/translation retention. No MMIO mapping here.
			return Preflight::TranslationUnverified;
	}
}

Preflight inspect(void* opaque, JobProof&)
{
	return probePlatform(*static_cast<n150_probe_report*>(opaque));
}

status_t probe(n150_probe_report* result, size_t size)
{
	if (!result || size != sizeof(*result)) return B_BAD_VALUE;
	n150_probe_report report{};
	report.version = 1;
	const JobPlatform platform{&report,inspect,{},{},nullptr,nullptr,nullptr,nullptr};
	// This is an inspection-only platform. No submit API in the module ABI;
	// it cannot create a pinned area, acquire forcewake, or program GGTT/BCS.
	const CopyJob job(platform);
	JobProof proof{};
	report.blocker = static_cast<uint32>(job.preflight(proof));
	*result = report;
	return B_OK;
}

status_t ops(int32 op, ...)
{
	return op == B_MODULE_INIT || op == B_MODULE_UNINIT ? B_OK : B_BAD_VALUE;
}

n150_probe_module_info sInfo = {{RENKU_N150_NO_SUBMIT_MODULE,0,ops},probe};
}
extern "C" {
module_info* modules[] = {&sInfo.info, nullptr};
}
