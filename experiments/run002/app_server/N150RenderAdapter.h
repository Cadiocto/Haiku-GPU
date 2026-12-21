// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_APP_SERVER_RENDER_ADAPTER_H
#define RENKU_N150_APP_SERVER_RENDER_ADAPTER_H
#include <GraphicsDefs.h>
#include <Rect.h>
#include <SupportDefs.h>

// True means the operation retired through the native BCS0 owner and the
// complete offscreen bitmap snapshot matched an independent CPU reference.
// False means the caller must use the existing CPU drawing path.
bool n150_try_offscreen_solid_fill(void* bits,uint32 width,uint32 height,
	uint32 bytesPerRow,color_space format,BRect rect,const rgb_color& color);

#endif
