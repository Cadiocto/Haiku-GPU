// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PROBE_H
#define RENKU_RUN002_PROBE_H
#include <module.h>
#define RENKU_N150_NO_SUBMIT_MODULE "generic/n150_offscreen_review/v1"
struct n150_probe_report {
	uint32 version, deviceMatches, revision, drhdCount, rmrrCount, hostAddressBits;
	uint32 dmarState, blocker, submissionEnabled;
	uint32 bootLayoutMatch, bootAreaMatch, bootStride;
};
struct n150_probe_module_info {
	module_info info;
	status_t (*probe)(n150_probe_report*, size_t);
};
#endif
