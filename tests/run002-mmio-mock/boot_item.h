#pragma once
#include <stddef.h>
#define FRAME_BUFFER_BOOT_INFO "frame buffer"
const void* get_boot_item(const char*,size_t*);
