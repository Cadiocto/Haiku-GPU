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
constexpr unsigned B_UNCACHED_MEMORY=128;
enum {
	PAGE_STATE_ACTIVE=0, PAGE_STATE_INACTIVE=1, PAGE_STATE_MODIFIED=2,
	PAGE_STATE_CACHED=3, PAGE_STATE_FREE=4, PAGE_STATE_CLEAR=5,
	PAGE_STATE_WIRED=6, PAGE_STATE_UNUSED=7
};
struct vm_page {
	unsigned state;
	bool permanentlyClaimed;
	bool busy, busy_io;
	unsigned State() const { return state; }
	bool IsPermanentlyClaimed() const { return permanentlyClaimed; }
};
vm_page* vm_lookup_page(uint64_t);
status_t vm_page_claim_range_inuse(uint64_t startPage, uint64_t length);
area_id map_physical_memory(const char*,uint64_t,size_t,unsigned,unsigned,void**);
const void* get_boot_item(const char*,size_t*);
uint64_t system_time();
inline void snooze(unsigned) {}
constexpr status_t B_TIMED_OUT=-11;
constexpr status_t B_ERROR=-12;
