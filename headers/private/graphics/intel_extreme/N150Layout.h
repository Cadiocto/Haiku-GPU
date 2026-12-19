// SPDX-License-Identifier: MIT
#ifndef N150_LAYOUT_H
#define N150_LAYOUT_H

// No dependency on kernel or accelerant types, also built by the host tests.
static inline bool
n150_board(unsigned device, unsigned vendor, unsigned board)
{
	return device == 0x46d4 && vendor == 0x1e50 && board == 0x8039;
}

static inline bool
n150_layout(int width, int height, int depth, int stride,
	unsigned long long aperture, unsigned long long size,
	unsigned long long address)
{
	if (width != 1200 || height != 1920 || depth != 32
		|| stride < width * 4 || stride > 32768 || (stride & 63)
		|| aperture == 0 || address < aperture || (address & 4095)
		|| size > ~0ULL - aperture)
		return false;

	const unsigned long long bytes = (unsigned long long)stride * height;
	return bytes <= size && address - aperture <= size - bytes;
}

static inline bool
n150_plane(unsigned control, unsigned pitch, unsigned position,
	unsigned dimensions, unsigned surface, unsigned offset,
	unsigned long long expected, unsigned stride)
{
	// Enabled, XRGB8888, BGR byte order, linear, no reflection/rotation,
	// no decompression. No sub-page offset or panning.
	return (control & 0x8f109d13U) == 0x84000000U
		&& pitch == stride / 64 && position == 0
		&& dimensions == ((1919U << 16) | 1199U)
		&& surface == expected && offset == 0;
}
#endif
