// SPDX-License-Identifier: MIT
#include "Run002Report.h"
#include "ScanoutGgtt.h"
#include "NativePinProof.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>

static const char* evidence(uint32_t state)
{
	switch (state) {
		case N150_CONFIRMED: return "confirmed";
		case N150_REJECTED: return "rejected";
		default: return "unknown";
	}
}

static const char* dmarStage(uint32_t stage)
{
	switch (stage) {
		case N150_DMAR_NOT_RUN: return "not_run";
		case N150_DMAR_MODULE: return "module";
		case N150_DMAR_ALLOCATION: return "allocation";
		case N150_DMAR_SNAPSHOT: return "snapshot";
		case N150_DMAR_MISSING: return "table_not_found";
		case N150_DMAR_DUPLICATE: return "duplicate";
		case N150_DMAR_EXTENT: return "provider_length";
		case N150_DMAR_ORIGIN_OR_COUNT: return "origin_or_reference_limit";
		case N150_DMAR_INVALID: return "provider_invalid_data";
		case N150_DMAR_LENGTH: return "length";
		case N150_DMAR_SIGNATURE: return "signature";
		case N150_DMAR_CHECKSUM: return "checksum";
		case N150_DMAR_REVISION: return "revision";
		case N150_DMAR_PROFILE: return "unsupported_rev2_layout";
		case N150_DMAR_LAYOUT: return "layout";
		case N150_DMAR_OK: return "parsed";
		default: return "invalid_stage";
	}
}

static const char* ggttSample(uint32_t value)
{
	switch (static_cast<n150_copy::ScanoutRead>(value)) {
		case n150_copy::ScanoutRead::NotRun: return "not_run";
		case n150_copy::ScanoutRead::NeedsIdentitySnapshot: return "no_identity_snapshot_or_scanout";
		case n150_copy::ScanoutRead::UnqualifiedPci: return "unqualified_pci";
		case n150_copy::ScanoutRead::UnsupportedWindow: return "unsupported_window";
		case n150_copy::ScanoutRead::MapFailed: return "map_failed";
		case n150_copy::ScanoutRead::Unstable: return "unstable";
		case n150_copy::ScanoutRead::UnsupportedPte: return "unsupported_pte";
		case n150_copy::ScanoutRead::Alias: return "alias";
		case n150_copy::ScanoutRead::Fragmented: return "too_many_runs";
		case n150_copy::ScanoutRead::Observed: return "observed";
	}
	return "invalid";
}

int main()
{
	const int fd = open(RENKU_N150_REPORT_FILE,O_RDONLY);
	if (fd < 0) { perror(RENKU_N150_REPORT_FILE); return 1; }
	n150_probe_report r{};
	auto* bytes = reinterpret_cast<char*>(&r);
	size_t have = 0;
	while (have < sizeof(r)) {
		const ssize_t n = read(fd,bytes + have,sizeof(r) - have);
		if (n < 0 && errno == EINTR) continue;
		if (n <= 0) break;
		have += n;
	}
	char extra;
	const bool eof = read(fd,&extra,1) == 0;
	n150_efi_inventory_status inventory{};
	const bool gotInventory=ioctl(fd,RENKU_N150_READ_EFI_INVENTORY,&inventory,sizeof(inventory))==0
		&& inventory.version==1;
	close(fd);
	if (have != sizeof(r) || !eof || r.magic != N150_REPORT_MAGIC
		|| r.version != N150_REPORT_VERSION || r.bytes != sizeof(r) || r.drhdCount > 16
		|| r.rmrrCount > 16 || r.dmarStage > N150_DMAR_OK
		|| (r.dmarStage == N150_DMAR_OK) != (r.dmar == N150_CONFIRMED)
		|| r.ggttSample > static_cast<uint32_t>(n150_copy::ScanoutRead::Observed)
		|| r.ggttScanoutPages > n150_copy::kScanoutPages || r.ggttScanoutRuns > n150_copy::kScanoutRuns
		|| r.nativePinProof>static_cast<uint32_t>(n150_copy::PinProof::Busy)
		|| r.nativeDisplayModule>1 || r.nativeDisplayState>3
		|| (!r.nativeDisplayModule && r.nativeDisplayState) || r.submissionEnabled) {
		fputs("invalid or incompatible no-submit report\n",stderr);
		return 2;
	}
	printf("RENKU-N150 RUN002 read-only report v%u\n",r.version);
	if (gotInventory) {
		printf("efi_boot_inventory=%s records=%u bytes=%u authority=none\n",
			inventory.state==1 ? "valid" : inventory.state==0 ? "missing" : "invalid",
			inventory.count,inventory.bytes);
	} else puts("efi_boot_inventory=unavailable authority=none");
	printf("pci_8086_46d4_1e50_8039=%s source=pci.bus_manager matches=%u revision=%u\n",
		evidence(r.device),r.deviceMatches,r.revision);
	printf("dmar=%s source=ACPICA stage=%s status=%d\n",
		evidence(r.dmar),dmarStage(r.dmarStage),int(r.dmarStatus));
	if (r.dmarLength >= 48)
		printf("table_bytes=%u revision=%u flags=%02x header_checksum=%02x\n",
			r.dmarLength,r.dmarRevision,r.dmarFlags,r.dmarHeaderChecksum);
	if (r.dmarStage == N150_DMAR_OK)
		printf("DRHD=%u RMRR=%u address_bits=%u\n",
			r.drhdCount,r.rmrrCount,r.hostAddressBits);
	else
		puts("DRHD=unknown RMRR=unknown address_bits=unknown");
	printf("firmware_scope_0000_00_02_0=%s source=DMAR (not an OS attachment)\n",evidence(r.firmwareCoverage));
	for (unsigned i = 0; i < r.drhdCount; ++i) {
		const auto& u = r.units[i];
		printf("drhd[%u]: segment=%u endpoint=%u include_all=%u vtd_sample=%s VER=%08x GSTS=%08x\n",
			i,u.segment,u.endpoint,u.includeAll,evidence(u.sample),u.version,u.status);
	}
	printf("vtd_snapshot=%s identity_dma_candidate=%s\n",evidence(r.vtd),evidence(r.identityDma));
	printf("boot_layout=%s boot_area=%s stride=%u active_scanout=%s\n",
		evidence(r.bootLayoutMatch),evidence(r.bootAreaMatch),r.bootStride,evidence(r.activeScanout));
	printf("protected_dma_ranges=%s dma_owner=%s ggtt_owner=%s bcs_owner=%s bcs_context_46d4=%s\n",
		evidence(r.protectedRanges),evidence(r.dmaOwner),evidence(r.ggttOwner),
		evidence(r.bcsOwner),evidence(r.bcsContext));
	printf("ggtt_scanout_sample=%s table_kib=%u pages=%u runs=%u (not ownership)\n",
		ggttSample(r.ggttSample),r.ggttTableKiB,r.ggttScanoutPages,r.ggttScanoutRuns);
	printf("native_pin_selftest=%u display_owner_module=%u display_owner_state=%u (no GPU DMA)\n",
		r.nativePinProof,r.nativeDisplayModule,r.nativeDisplayState);
	printf("probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=%u\n",r.blocker);
	return fflush(stdout)!=0 || ferror(stdout) ? 3 : 0;
}
