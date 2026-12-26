// SPDX-License-Identifier: MIT
#pragma once
#include <KernelExport.h>
struct module_info { const char* name; uint32_t flags; status_t (*ops)(int32_t,...); };
status_t get_module(const char*,module_info**);
status_t put_module(const char*);
