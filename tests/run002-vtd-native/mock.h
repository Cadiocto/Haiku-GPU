// SPDX-License-Identifier: MIT
#pragma once
#include <KernelExport.h>
#include <cstdlib>
#include <cstring>
struct pci_info;
using int32=int32_t;
struct module_info { const char* name; unsigned flags; status_t (*ops)(int32,...); };
enum {B_MODULE_INIT=1,B_MODULE_UNINIT,B_KEEP_LOADED,B_ENTRY_NOT_FOUND=-10};
extern bool gKernelShutdown;
status_t get_module(const char*,module_info**);
status_t put_module(const char*);
constexpr unsigned B_UNCACHED_MEMORY=128, PAGE_STATE_UNUSED=0;
struct vm_page { unsigned State() const { return 1; } };
const vm_page* vm_lookup_page(uint64_t);
area_id map_physical_memory(const char*,uint64_t,size_t,unsigned,unsigned,void**);
const void* get_boot_item(const char*,size_t*);
uint64_t system_time();
inline void snooze(unsigned) {}
