// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_DMAR_SNAPSHOT_H
#define RENKU_RUN002_DMAR_SNAPSHOT_H
#include <module.h>
// Kernel-only ABI; keep the existing ACPI module_info size unchanged.
#define RENKU_N150_DMAR_MODULE "bus_managers/acpi/n150_dmar_snapshot/v1"
#define RENKU_N150_DMAR_CAPACITY 4096
#define RENKU_N150_MCFG_MODULE "bus_managers/acpi/n150_mcfg_snapshot/v1"
struct n150_dmar_snapshot_module_info {
	module_info info;
	// B_OK with exact bytes; B_ENTRY_NOT_FOUND absent, B_NAME_IN_USE duplicate,
	// B_BAD_DATA malformed, B_BUFFER_OVERFLOW for an unsupported extent.
	status_t (*snapshot)(void*, size_t, size_t*);
};
#endif
