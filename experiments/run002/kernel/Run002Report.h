// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_REPORT_H
#define RENKU_RUN002_REPORT_H
#include <stdint.h>
#define RENKU_N150_REPORT_FILE "/dev/misc/n150_run002"
enum n150_evidence : uint32_t { N150_UNKNOWN, N150_CONFIRMED, N150_REJECTED };
enum : uint32_t { N150_REPORT_VERSION = 2, N150_REPORT_MAGIC = 0x3035314e };
struct n150_drhd_evidence {
	uint32_t segment, endpoint, includeAll, sample, status, version;
};
struct n150_probe_report {
	uint32_t magic, version, bytes, deviceMatches, revision, drhdCount, rmrrCount, hostAddressBits;
	uint32_t device, dmar, firmwareCoverage, vtd, identityDma, bootLayoutMatch, bootAreaMatch, bootStride;
	uint32_t activeScanout, protectedRanges, dmaOwner, ggttOwner, bcsOwner, bcsContext;
	uint32_t blocker, submissionEnabled;
	n150_drhd_evidence units[16];
};
static_assert(sizeof(n150_probe_report) == 480);
#endif
