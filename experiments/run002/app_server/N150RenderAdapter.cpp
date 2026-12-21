// SPDX-License-Identifier: MIT
#include "N150RenderAdapter.h"

#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "RenderAbi.h"

namespace {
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
}

bool
n150_try_offscreen_solid_fill(void* bits,uint32 width,uint32 height,
	uint32 bytesPerRow,color_space format,BRect rect,const rgb_color& color)
{
	// A fixed 64x32 XRGB private surface. Larger or non-RGB32 bitmaps retain
	// the original CPU implementation. This function never sees scanout memory.
	if(!bits || format!=B_RGB32 || width==0 || height==0
		|| width>N150_RENDER_MAX_WIDTH || height>N150_RENDER_MAX_HEIGHT
		|| bytesPerRow<width*4 || width*4>N150_RENDER_MAX_PITCH)
		return false;
	if(!rect.IsValid()) return false;
	// Match the pinned Painter::FillRect(BRect,rgb_color) endpoint conversion.
	const int32 left=static_cast<int32>(rect.left);
	const int32 top=static_cast<int32>(rect.top);
	const int32 right=static_cast<int32>(rect.right);
	const int32 bottom=static_cast<int32>(rect.bottom);
	if(left<0 || top<0 || right<left || bottom<top
		|| uint32(right)>=width || uint32(bottom)>=height || (left&7))
		return false;
	const uint32 rectWidth=uint32(right-left+1);
	const uint32 rectHeight=uint32(bottom-top+1);
	const uint32 destinationOffset=uint32(top)*N150_RENDER_MAX_PITCH
		+uint32(left)*4;

	uint8 surface[N150_RENDER_SURFACE_BYTES]{};
	uint8 expected[N150_RENDER_SURFACE_BYTES]{};
	const auto* bitmap=static_cast<const uint8*>(bits);
	for(uint32 y=0;y<height;++y)
		memcpy(surface+y*N150_RENDER_MAX_PITCH,bitmap+y*bytesPerRow,width*4);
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
	if(!control(fd,query) || (query.capabilities&required)!=required
		|| (query.backendState!=N150_RENDER_BACKEND_NOT_STARTED
			&& query.backendState!=N150_RENDER_BACKEND_READY))
		goto done;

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
	if(!transfer(fd,N150_RENDER_WRITE,handle,surface))
		goto done;
	{
		const uint32 pixel=(uint32(color.alpha)<<24)|(uint32(color.red)<<16)
			|(uint32(color.green)<<8)|uint32(color.blue);
		for(uint32 y=0;y<rectHeight;++y)
			for(uint32 x=0;x<rectWidth;++x)
				memcpy(expected+destinationOffset+y*N150_RENDER_MAX_PITCH+x*4,
					&pixel,sizeof(pixel));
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
		memcpy(bitmap+y*bytesPerRow,surface+y*N150_RENDER_MAX_PITCH,width*4);
	return true;
}
