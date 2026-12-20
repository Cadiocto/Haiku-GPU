// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PROBE_H
#define RENKU_RUN002_PROBE_H
#include <module.h>
#define RENKU_N150_NO_SUBMIT_MODULE "generic/n150_offscreen_review/v5"
#include "Run002Report.h"
#include "PlatformEvidence.h"
struct n150_probe_snapshot {
	n150_probe_report report;
	uint64_t cap,ecap;
};
struct n150_probe_module_info {
	module_info info;
	status_t (*probe)(n150_probe_snapshot*, size_t);
};
#endif
