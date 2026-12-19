#pragma once
#include <stddef.h>
#include <stdint.h>
using area_id=int32_t;
using status_t=int32_t;
enum { B_OK=0,B_BUSY=-1,B_NOT_ALLOWED=-2,B_BAD_DATA=-3,B_TIMED_OUT=-4,
	B_PAGE_SIZE=4096,B_ANY_KERNEL_ADDRESS=1,B_UNCACHED_MEMORY=2,
	B_KERNEL_READ_AREA=4,B_KERNEL_WRITE_AREA=8 };
struct module_info { int unused; };
status_t get_module(const char*,module_info**);
status_t put_module(const char*);
area_id map_physical_memory(const char*,uint64_t,size_t,unsigned,unsigned,void**);
status_t delete_area(area_id);
int64_t system_time();
status_t snooze(int64_t);
struct area_info { void* address; size_t size; };
struct physical_entry { uint64_t address; size_t size; };
status_t get_area_info(area_id,area_info*);
status_t get_memory_map(const void*,size_t,physical_entry*,int32_t);
