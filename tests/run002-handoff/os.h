// SPDX-License-Identifier: MIT
// Minimal host types for the pinned KMessage implementation. No IPC.
#pragma once
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/types.h>
using int8 = int8_t;
using int16 = int16_t;
using int32 = int32_t;
using int64 = int64_t;
using uint8 = uint8_t;
using uint32 = uint32_t;
using status_t = int32;
using port_id = int32;
using team_id = int32;
using addr_t = uintptr_t;
using bigtime_t = int64;
using type_code = uint32;
enum {
	B_OK = 0, B_ERROR = -1, B_BAD_VALUE = -2, B_BAD_INDEX = -3, B_BAD_TYPE = -4,
	B_BAD_DATA = -5, B_NAME_IN_USE = -6, B_NAME_NOT_FOUND = -7,
	B_NO_MEMORY = -8, B_NOT_ALLOWED = -9, B_BUFFER_OVERFLOW = -10
};
enum {
	B_ANY_TYPE = 0, B_BOOL_TYPE, B_INT8_TYPE, B_INT16_TYPE, B_INT32_TYPE,
	B_INT64_TYPE, B_POINTER_TYPE, B_STRING_TYPE, B_RAW_TYPE
};
#define B_HOST_TO_BENDIAN_INT32 __builtin_bswap32
#define B_PRIx32 "x"
#define B_PRId32 "d"
[[noreturn]] inline void panic(const char*) { std::abort(); }
struct port_message_info;
