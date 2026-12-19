// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_AML_VTD_H
#define RENKU_RUN002_NATIVE_AML_VTD_H
#include <module.h>
#include "VtdAmlFence.h"
#define RENKU_N150_AML_VTD "bus_managers/acpi/n150_vtd_aml_fence/v1"
struct n150_aml_vtd_info {
	module_info info;
	status_t (*hold)(uint64_t,const n150_copy::AmlRange*,size_t);
	bool (*live)(uint64_t);
	status_t (*drop)(uint64_t);
};
#endif
