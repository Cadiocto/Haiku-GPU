// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VTD_AML_HOOKS_H
#define RENKU_RUN002_VTD_AML_HOOKS_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Narrow internal hooks for ACPICA's two actual SystemMemory store paths. */
int n150_aml_memory_begin(uint64_t address,uint64_t bytes);
void n150_aml_write_end(void);
#ifdef __cplusplus
}
#endif
#endif
