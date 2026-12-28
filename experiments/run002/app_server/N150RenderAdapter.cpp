// SPDX-License-Identifier: MIT
#include "N150RenderAdapter.h"
#include "N150TiledRenderer.h"

#include <algorithm>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "RenderAbi.h"

namespace {
// BitmapDrawingEngine can reach this adapter before the desktop queue.
// Bound work after clipping, before opening a file or copying the bitmap.
bool withinBudget(uint32 width,uint32 height)
{
	const uint64_t columns=1+(width-1)/N150_RENDER_MAX_WIDTH;
	const uint64_t rows=1+(height-1)/N150_RENDER_MAX_HEIGHT;
	return columns*rows<=n150_render::TiledRenderer::maxSyncTiles;
}

bool control(int fd,n150_render_command& command)
{
	return ioctl(fd,N150_RENDER_CONTROL,&command,sizeof(command))==0;
}

bool transfer(int fd,uint32 operation,uint64 handle,uint8* bytes)
{
	for(uint32 offset=0;offset<N150_RENDER_SURFACE_BYTES;offset+=N150_RENDER_CHUNK) {
		n150_render_command command{};
		command.version=N150_RENDER_VERSION;
		command.operation=operation;
		command.destination=handle;
		command.offset=offset;
		command.size=N150_RENDER_CHUNK;
		if(operation==N150_RENDER_WRITE)
			memcpy(command.data,bytes+offset,N150_RENDER_CHUNK);
		if(!control(fd,command)) return false;
		if(operation==N150_RENDER_READ)
			memcpy(bytes+offset,command.data,N150_RENDER_CHUNK);
	}
	return true;
}

bool tiledFill(uint8* bitmap,uint32 pitch,uint32 left,uint32 top,
	uint32 width,uint32 height,uint32 color)
{
	// The BitmapDrawingEngine contract is all-or-nothing. Keep even a
	// verified prefix off the bitmap if a later tile or close fails.
	n150_render::TiledRenderer renderer;
	if (!renderer.openReady()) return false;
	const size_t row=size_t(width)*4,bytes=row*height;
	auto* temporary=static_cast<uint8*>(malloc(bytes));
	if (!temporary) return false;
	const bool complete=renderer.fill({temporary,bytes,width,height,uint32(row)},
		{0,0,width,height},color);
	const auto& counts=renderer.counts();
	const bool verified=renderer.close() && complete && !counts.cpuTiles
		&& counts.verifiedPixels==uint64_t(width)*height;
	if (verified) {
		for (uint32 y=0;y<height;++y)
			memcpy(bitmap+size_t(top+y)*pitch+size_t(left)*4,temporary+y*row,row);
	}
	free(temporary);
	return verified;
}
}

bool
n150_try_offscreen_solid_fill(void* bits,size_t bytes,uint32 width,uint32 height,
	uint32 bytesPerRow,color_space format,BRect rect,const rgb_color& color)
{
	// Offscreen XRGB only. Validate before narrowing floating coordinates.
	if(!bits || format!=B_RGB32 || width==0 || height==0
		|| width>INT32_MAX || height>INT32_MAX || bytesPerRow<uint64_t(width)*4
		|| uint64_t(bytesPerRow)*height>bytes || uint64_t(bytesPerRow)*height>PTRDIFF_MAX
		|| uintptr_t(bits)>UINTPTR_MAX-uint64_t(bytesPerRow)*height)
		return false;
	if(!rect.IsValid() || !(rect.left>=0 && rect.top>=0 && double(rect.right)<width
		&& double(rect.bottom)<height)) return false;
	// Match the pinned Painter::FillRect(BRect,rgb_color) endpoint conversion.
	const int32 left=static_cast<int32>(rect.left);
	const int32 top=static_cast<int32>(rect.top);
	const int32 right=static_cast<int32>(rect.right);
	const int32 bottom=static_cast<int32>(rect.bottom);
	if(left<0 || top<0 || right<left || bottom<top
		|| uint32(right)>=width || uint32(bottom)>=height)
		return false;
	const uint32 rectWidth=uint32(right-left+1);
	const uint32 rectHeight=uint32(bottom-top+1);
	if (!withinBudget(rectWidth,rectHeight)) return false;
	auto* bitmap=static_cast<uint8*>(bits);
	const uint32 pixel=(uint32(color.alpha)<<24)|(uint32(color.red)<<16)
		|(uint32(color.green)<<8)|uint32(color.blue);
	if(width>N150_RENDER_MAX_WIDTH || height>N150_RENDER_MAX_HEIGHT || (left&7))
		return tiledFill(bitmap,bytesPerRow,left,top,rectWidth,rectHeight,pixel);
	const uint32 destinationOffset=uint32(top)*N150_RENDER_MAX_PITCH
		+uint32(left)*4;

	uint8 surface[N150_RENDER_SURFACE_BYTES]{};
	uint8 expected[N150_RENDER_SURFACE_BYTES]{};
	for(uint32 y=0;y<height;++y)
		memcpy(surface+y*N150_RENDER_MAX_PITCH,bitmap+size_t(y)*bytesPerRow,width*4);
	memcpy(expected,surface,sizeof(expected));

	const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	if(fd<0) return false;
	bool succeeded=false;
	uint64 handle=0;
	n150_render_command query{};
	query.version=N150_RENDER_VERSION;
	query.operation=N150_RENDER_QUERY;
	const uint32 required=N150_RENDER_CAP_SURFACES|N150_RENDER_CAP_FILL
		|N150_RENDER_CAP_XRGB8888;
	if(!control(fd,query) || (query.capabilities&required)!=required)
		goto done;
	switch(query.backendState) {
		case N150_RENDER_BACKEND_READY: break;
		// A drawing request is never an ownership request.
		case N150_RENDER_BACKEND_NOT_STARTED:
		default: goto done;
	}

	{
		n150_render_command allocate{};
		allocate.version=N150_RENDER_VERSION;
		allocate.operation=N150_RENDER_ALLOC;
		allocate.size=N150_RENDER_SURFACE_BYTES;
		allocate.blt={N150_RENDER_VERSION,0,N150_RENDER_FORMAT_XRGB8888,
			width,height,0,N150_RENDER_MAX_PITCH,0,0,0,
			N150_RENDER_SURFACE_BYTES,0,0};
		if(!control(fd,allocate) || !allocate.destination)
			goto done;
		handle=allocate.destination;
	}
	{
		// Even an already solid rectangle must require a fresh write.
		const uint32 poison=~pixel;
		for(uint32 y=0;y<rectHeight;++y)
			for(uint32 x=0;x<rectWidth;++x) {
				const uint32 at=destinationOffset+y*N150_RENDER_MAX_PITCH+x*4;
				memcpy(expected+at,&pixel,sizeof(pixel));
				memcpy(surface+at,&poison,sizeof(poison));
			}
		if(!transfer(fd,N150_RENDER_WRITE,handle,surface))
			goto done;
		n150_render_command fill{};
		fill.version=N150_RENDER_VERSION;
		fill.operation=N150_RENDER_FILL;
		fill.destination=handle;
		fill.blt={N150_RENDER_VERSION,N150_RENDER_BLT_FILL,N150_RENDER_FORMAT_XRGB8888,
			rectWidth,rectHeight,0,N150_RENDER_MAX_PITCH,0,destinationOffset,0,
			N150_RENDER_SURFACE_BYTES,pixel,0};
		if(!control(fd,fill))
			goto done;
	}
	if(!transfer(fd,N150_RENDER_READ,handle,surface)
		|| memcmp(surface,expected,sizeof(surface))!=0)
		goto done;
	succeeded=true;
done:
	if(handle) {
		n150_render_command release{};
		release.version=N150_RENDER_VERSION;
		release.operation=N150_RENDER_FREE;
		release.destination=handle;
		if(!control(fd,release))
			succeeded=false;
	}
	if(close(fd)!=0)
		succeeded=false;
	if(!succeeded) return false;
	for(uint32 y=0;y<height;++y)
		memcpy(bitmap+size_t(y)*bytesPerRow,surface+y*N150_RENDER_MAX_PITCH,width*4);
	return true;
}

bool
n150_try_offscreen_copy(void* bits,size_t bytes,uint32 width,uint32 height,
	uint32 pitch,color_space format,BRect source,int32 dx,int32 dy,BRect& touched)
{
	const n150_render::Surface bitmap{static_cast<uint8*>(bits),bytes,width,height,pitch};
	if (format!=B_RGB32 || !bitmap.valid() || !source.IsValid()
		|| (!dx && !dy)) return false;
	// BRegion rectangles have integral, inclusive bounds. Stay in the
	// consecutive-integer range of BRect's floats, including after offset.
	const auto exact=[](double v) {
		return v>=-16777216.0 && v<=16777216.0 && int32(v)==v;
	};
	if (!exact(width) || !exact(height) || !exact(dx) || !exact(dy)
		|| !exact(source.left) || !exact(source.top)
		|| !exact(source.right) || !exact(source.bottom)
		|| !exact(double(source.left)+dx) || !exact(double(source.right)+dx)
		|| !exact(double(source.top)+dy) || !exact(double(source.bottom)+dy))
		return false;

	// Match DrawingEngine::CopyRect's independently clipped invalidation.
	// Clip the pixels to BOTH surfaces using the same translation.
	const int32 left=std::max<int32>(0,int32(source.left)+dx);
	const int32 top=std::max<int32>(0,int32(source.top)+dy);
	const int32 right=std::min(int32(width)-1,int32(source.right)+dx);
	const int32 bottom=std::min(int32(height)-1,int32(source.bottom)+dy);
	const int32 sx=std::max<int32>(0,left-dx),sy=std::max<int32>(0,top-dy);
	const int32 ex=std::min(int32(width)-1,right-dx);
	const int32 ey=std::min(int32(height)-1,bottom-dy);
	if (sx>ex || sy>ey) return false;

	const uint32 w=uint32(ex-sx+1),h=uint32(ey-sy+1),row=w*4;
	if (!withinBudget(w,h)) return false;
	const size_t size=size_t(row)*h; // <= the validated bitmap extent
	n150_render::TiledRenderer renderer;
	if (!renderer.openReady()) return false;
	auto* result=static_cast<uint8*>(malloc(size));
	if (!result) return false;
	// No early writes even for an overlapping scroll. A failed operation
	// can always re-enter the stock CPU path with the original source.
	const bool copied=renderer.copy({result,size,w,h,row},0,0,bitmap,{sx,sy,w,h});
	const auto& counts=renderer.counts();
	const bool ok=renderer.close() && copied && !counts.cpuTiles
		&& counts.verifiedPixels==uint64_t(w)*h;
	if (ok) {
		for (uint32 y=0;y<h;++y)
			memcpy(bitmap.pixels+size_t(sy+dy+y)*pitch+size_t(sx+dx)*4,
				result+size_t(y)*row,row);
		touched.left=left;
		touched.top=top;
		touched.right=right;
		touched.bottom=bottom;
	}
	free(result);
	return ok;
}
