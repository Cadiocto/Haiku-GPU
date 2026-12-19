// SPDX-License-Identifier: MIT
#ifndef TEST_KERNEL_EXPORT_H
#define TEST_KERNEL_EXPORT_H
#include <stddef.h>
#include <stdint.h>
using area_id = int32_t;
using status_t = int32_t;
struct physical_entry { uint64_t address; size_t size; };
enum { B_PAGE_SIZE = 4096, B_OK = 0, B_BUSY = -1, B_NOT_SUPPORTED = -2,
	B_BAD_VALUE = -3, B_BAD_DATA = -4, B_NO_MEMORY = -5, B_NOT_ALLOWED = -6, B_ANY_KERNEL_ADDRESS = 4,
	B_FULL_LOCK = 2, B_KERNEL_READ_AREA = 16, B_KERNEL_WRITE_AREA = 32 };
area_id create_area(const char*, void**, unsigned, size_t, unsigned, unsigned);
status_t delete_area(area_id);
int32_t get_memory_map(const void*, size_t, physical_entry*, int32_t);
#endif
