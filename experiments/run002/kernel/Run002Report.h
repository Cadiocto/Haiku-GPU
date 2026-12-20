// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_REPORT_H
#define RENKU_RUN002_REPORT_H
#include <stdint.h>
#define RENKU_N150_REPORT_FILE "/dev/misc/n150_run002"
// Read-only ioctl. Do not copy any firmware physical addresses to userspace.
enum : uint32_t { RENKU_N150_READ_EFI_INVENTORY = 0x4e150044 };
struct n150_efi_inventory_status {
	uint32_t version,state,count,bytes;
};
static_assert(sizeof(n150_efi_inventory_status)==16);
enum n150_evidence : uint32_t { N150_UNKNOWN, N150_CONFIRMED, N150_REJECTED };
enum : uint32_t { N150_REPORT_VERSION = 5, N150_REPORT_MAGIC = 0x3035314e };
enum n150_dmar_stage : uint32_t {
	N150_DMAR_NOT_RUN, N150_DMAR_MODULE, N150_DMAR_ALLOCATION,
	N150_DMAR_SNAPSHOT, N150_DMAR_MISSING, N150_DMAR_DUPLICATE,
	N150_DMAR_EXTENT, N150_DMAR_ORIGIN_OR_COUNT, N150_DMAR_INVALID,
	N150_DMAR_LENGTH, N150_DMAR_SIGNATURE, N150_DMAR_CHECKSUM,
	N150_DMAR_REVISION, N150_DMAR_PROFILE, N150_DMAR_LAYOUT, N150_DMAR_OK
};
struct n150_drhd_evidence {
	uint32_t segment, endpoint, includeAll, sample, status, version;
};
struct n150_probe_report {
	uint32_t magic, version, bytes, deviceMatches, revision, drhdCount, rmrrCount, hostAddressBits;
	uint32_t device, dmar, firmwareCoverage, vtd, identityDma, bootLayoutMatch, bootAreaMatch, bootStride;
	uint32_t activeScanout, protectedRanges, dmaOwner, ggttOwner, bcsOwner, bcsContext;
	uint32_t blocker, submissionEnabled;
	n150_drhd_evidence units[16];
	uint32_t dmarStage, dmarLength, dmarRevision, dmarFlags, dmarHeaderChecksum;
	int32_t dmarStatus;
	uint32_t ggttSample, ggttTableKiB, ggttScanoutPages, ggttScanoutRuns;
	uint32_t nativePinProof,nativeDisplayModule,nativeDisplayState;
};
static_assert(sizeof(n150_probe_report) == 532);
#endif
