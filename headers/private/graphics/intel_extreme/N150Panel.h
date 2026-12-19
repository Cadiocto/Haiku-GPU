// SPDX-License-Identifier: MIT
#ifndef N150_PANEL_H
#define N150_PANEL_H
#define N150_CLONE_PANEL (B_DEVICE_OP_CODES_END + 0x150)
#define N150_SIGNATURE "intel_extreme_n150.accelerant"
struct n150_mapping {
	area_id area;
	uint32 stride;
};
#endif
