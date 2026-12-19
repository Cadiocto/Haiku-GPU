#pragma once
#include <stdint.h>
struct frame_buffer_boot_info {
	int32_t area;
	uint64_t physical_frame_buffer;
	int32_t width,height,depth,bytes_per_row;
};
