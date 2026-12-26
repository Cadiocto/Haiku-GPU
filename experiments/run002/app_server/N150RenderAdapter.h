// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_APP_SERVER_RENDER_ADAPTER_H
#define RENKU_N150_APP_SERVER_RENDER_ADAPTER_H
#include <GraphicsDefs.h>
#include <stddef.h>
#include <Rect.h>
#include <SupportDefs.h>

// True means the operation retired through the native BCS0 owner and the
// complete offscreen bitmap snapshot matched an independent CPU reference.
// False means the caller must use the existing CPU drawing path.
bool n150_try_offscreen_solid_fill(void* bits,size_t bytes,uint32 width,uint32 height,
	uint32 bytesPerRow,color_space format,BRect rect,const rgb_color& color);

// Source and destination belong to the same locked offscreen bitmap.
// On failure neither the pixels nor the caller's damage rectangle change.
bool n150_try_offscreen_copy(void* bits,size_t bytes,uint32 width,uint32 height,
	uint32 pitch,color_space format,BRect source,int32 dx,int32 dy,BRect& touched);

#endif
