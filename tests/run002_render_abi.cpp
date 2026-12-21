// SPDX-License-Identifier: MIT
#include "../experiments/run002/render/RenderAbi.h"
#include <assert.h>
#include <stdio.h>
int main()
{
	static_assert(sizeof(n150_render_blt)==52);
	static_assert(sizeof(n150_render_command)==4192);
	static_assert(offsetof(n150_render_command,source)==16);
	static_assert(offsetof(n150_render_command,blt)==32);
	n150_render_blt src{1,0,N150_RENDER_FORMAT_XRGB8888,48,32,0,192,0,0,
		0,N150_RENDER_SURFACE_BYTES,0,0};
	n150_render_blt dst{1,0,N150_RENDER_FORMAT_XRGB8888,32,24,0,256,0,0,
		0,N150_RENDER_SURFACE_BYTES,0,0};
	assert(n150_render_valid_surface_desc(src));
	assert(n150_render_valid_surface_desc(dst));
	assert(n150_render_rect_fits(32,192,8,8,48,32));
	assert(n150_render_rect_fits(96,256,8,8,32,24));
	assert(!n150_render_rect_fits(160,192,12,8,48,32));
	assert(!n150_render_rect_fits(96,256,9,8,32,24));
	assert(!n150_render_rect_fits(31,192,8,8,48,32));
	auto bad=dst; bad.destinationPitch=4;
	assert(!n150_render_valid_surface_desc(bad));
	bad=dst; bad.height=33;
	assert(!n150_render_valid_surface_desc(bad));
	bad=dst; bad.destinationBytes=4096;
	assert(!n150_render_valid_surface_desc(bad));
	bad=dst; bad.format=0;
	assert(!n150_render_valid_surface_desc(bad));
	bad=dst; bad.reserved=1;
	assert(!n150_render_valid_surface_desc(bad));
	puts("PASS: render ABI v1 size/offsets, kernel surface metadata and logical rectangle bounds");
}
