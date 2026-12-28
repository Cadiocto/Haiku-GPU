// SPDX-License-Identifier: MIT
#include <OS.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <errno.h>
#include "RenderAbi.h"

static bool control(int fd,n150_render_command& command)
{
	return ioctl(fd,N150_RENDER_CONTROL,&command,sizeof(command))==0;
}
static bool surface(int fd,uint32_t width,uint32_t height,uint64_t& handle,uint32_t pitch=N150_RENDER_MAX_PITCH)
{
	n150_render_command command{};
	command.version=N150_RENDER_VERSION;
	command.operation=N150_RENDER_ALLOC;
	command.size=N150_RENDER_SURFACE_BYTES;
	command.blt={N150_RENDER_VERSION,0,N150_RENDER_FORMAT_XRGB8888,width,height,
		0,pitch,0,0,0,N150_RENDER_SURFACE_BYTES,0,0};
	if(!control(fd,command) || !command.destination) return false;
	handle=command.destination;
	return true;
}
static bool release(int fd,uint64_t handle)
{
	n150_render_command command{};
	command.version=N150_RENDER_VERSION;
	command.operation=N150_RENDER_FREE;
	command.destination=handle;
	return control(fd,command);
}
static bool transfer(int fd,uint32_t operation,uint64_t handle,uint8_t* bytes)
{
	for(uint32_t offset=0;offset<N150_RENDER_SURFACE_BYTES;offset+=N150_RENDER_CHUNK) {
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
static bool draw(int fd,uint32_t operation,uint64_t source,uint64_t destination,
	const n150_render_blt& blt)
{
	n150_render_command command{};
	command.version=N150_RENDER_VERSION;
	command.operation=operation;
	command.source=source;
	command.destination=destination;
	command.blt=blt;
	return control(fd,command);
}
static bool drawBatch(int fd,uint64_t source,uint64_t destination,const n150_render_batch& batch)
{
	n150_render_command c{};
	c.version=N150_RENDER_BATCH_VERSION;
	c.operation=N150_RENDER_BATCH;
	c.size=sizeof(batch);
	c.source=source;
	c.destination=destination;
	memcpy(c.data,&batch,sizeof(batch));
	return control(fd,c);
}

static bool same(const uint8_t* a,const uint8_t* b,size_t bytes)
{
	return memcmp(a,b,bytes)==0;
}

// This option belongs only to the separately built diagnostic client.
// Verify private surfaces outside app_server. Leave the owner alive for a
// bounded interval for a ready-only drawing client to take its own reference.
// A query never starts ownership or issues a BLT.
static bool readyWindow(int fd,uint32_t required)
{
	for (unsigned tick=0;tick<=40;++tick) {
		n150_render_command q{};
		q.version=N150_RENDER_VERSION;
		q.operation=N150_RENDER_QUERY;
		if (!control(fd,q) || q.backendState!=N150_RENDER_BACKEND_READY
			|| (q.capabilities&required)!=required) return false;
		if (!tick) {
			puts("render_window=READY samples=41 interval_us=100000");
			fflush(stdout);
		}
		if (tick!=40 && usleep(100000)!=0) return false;
	}
	return true;
}

int main(int argc,char** argv)
{
	const bool hold=argc==2 && !strcmp(argv[1],"--desktop-window");
	const bool packed=argc==2 && !strcmp(argv[1],"--batch");
	if (argc!=1 && !hold && !packed) {
		fputs("usage: n150-render-client [--desktop-window|--batch]\n",stderr);
		return 64;
	}
	const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	if(fd<0) { perror(RENKU_N150_RENDER_DEVICE); return 1; }
	n150_render_command query{};
	query.version=N150_RENDER_VERSION;
	query.operation=N150_RENDER_QUERY;
	const uint32_t required=N150_RENDER_CAP_SURFACES|N150_RENDER_CAP_FILL
		|N150_RENDER_CAP_COPY|N150_RENDER_CAP_XRGB8888;
	if(!control(fd,query)) {
		close(fd); puts("render_api=FAIL query"); return 2;
	}
	printf("render_api=v1 capabilities=0x%x backend_state=%u\n",
		query.capabilities,query.backendState);
	if(query.backendState==N150_RENDER_BACKEND_BLOCKED
		|| query.backendState==N150_RENDER_BACKEND_QUARANTINED) {
		close(fd); puts("render_backend=BLOCKED"); return 77;
	}

	if((query.capabilities&required)!=required || (packed && !(query.capabilities&N150_RENDER_CAP_BATCH))) {
		close(fd); puts("render_api=FAIL capabilities"); return 2;
	}
	uint64_t sourceHandle=0,destinationHandle=0;
	if(!surface(fd,48,32,sourceHandle,192)
		|| !surface(fd,32,24,destinationHandle)
		|| sourceHandle==destinationHandle) {
		if(sourceHandle) release(fd,sourceHandle);
		if(destinationHandle) release(fd,destinationHandle);
		close(fd); puts("render_api=FAIL allocate"); return 3;
	}

	uint8_t source[N150_RENDER_SURFACE_BYTES]{};
	uint8_t destination[N150_RENDER_SURFACE_BYTES]{};
	uint8_t sourceRead[N150_RENDER_SURFACE_BYTES]{};
	uint8_t destinationRead[N150_RENDER_SURFACE_BYTES]{};
	uint8_t expected[N150_RENDER_SURFACE_BYTES]{};
	for(size_t i=0;i<sizeof(source);++i) {
		source[i]=uint8_t(i*17u+9u);
		destination[i]=uint8_t(i*23u+5u);
	}
	memcpy(expected,destination,sizeof(expected));
	if(!transfer(fd,N150_RENDER_WRITE,sourceHandle,source)
		|| !transfer(fd,N150_RENDER_WRITE,destinationHandle,destination)) {
		release(fd,sourceHandle); release(fd,destinationHandle); close(fd);
		puts("render_api=FAIL upload"); return 4;
	}

	// The driver rejects an operation exceeding the destination's logical
	// width before asking the platform owner to initialize or submit.
	const n150_render_blt invalid{1,N150_RENDER_BLT_COPY,N150_RENDER_FORMAT_XRGB8888,
		12,8,192,256,32,160,N150_RENDER_SURFACE_BYTES,N150_RENDER_SURFACE_BYTES,0,0};
	const bool invalidRejected=!draw(fd,N150_RENDER_COPY,sourceHandle,destinationHandle,invalid);
	printf("render_negative_out_of_range=%s\n",invalidRejected?"PASS":"FAIL");
	if(!invalidRejected) {
		release(fd,sourceHandle); release(fd,destinationHandle); close(fd); return 5;
	}

	// A separate open gets a different handle namespace.
	const int other=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	uint64_t foreignDestination=0;
	bool crossOpenRejected=false;
	if(other>=0 && surface(other,32,24,foreignDestination)) {
		const n150_render_blt validCopy{1,N150_RENDER_BLT_COPY,
			N150_RENDER_FORMAT_XRGB8888,8,8,192,256,32,96,
			N150_RENDER_SURFACE_BYTES,N150_RENDER_SURFACE_BYTES,0,0};
		crossOpenRejected=!draw(other,N150_RENDER_COPY,sourceHandle,
			foreignDestination,validCopy);
		release(other,foreignDestination);
	}
	if(other>=0) close(other);
	printf("render_negative_cross_open=%s\n",crossOpenRejected?"PASS":"FAIL");
	if(!crossOpenRejected) {
		release(fd,sourceHandle); release(fd,destinationHandle); close(fd); return 6;
	}

	// First concrete offscreen workload: solid fill with full-buffer reference.
	const uint32_t color=0xff35a7c1;
	for(uint32_t y=0;y<8;++y) for(uint32_t x=0;x<8;++x)
		memcpy(expected+256+y*256+x*4,&color,4);
	const n150_render_blt fill{1,N150_RENDER_BLT_FILL,N150_RENDER_FORMAT_XRGB8888,
		8,8,0,256,0,256,0,N150_RENDER_SURFACE_BYTES,color,0};
	if(!draw(fd,N150_RENDER_FILL,0,destinationHandle,fill)) {
		printf("render_backend=BLOCKED errno=%d\n",errno);
		release(fd,sourceHandle); release(fd,destinationHandle); close(fd); return 77;
	}
	if(!transfer(fd,N150_RENDER_READ,destinationHandle,destinationRead)
		|| !same(destinationRead,expected,sizeof(expected))) {
		release(fd,sourceHandle); release(fd,destinationHandle); close(fd);
		puts("render_positive_fill=FAIL independent_full_pixels"); return 7;
	}
	puts("render_positive_fill=PASS retired=1 pixels=verified");

	// Copy between distinct surfaces using independent source/destination strides.
	const n150_render_blt copy{1,N150_RENDER_BLT_COPY,N150_RENDER_FORMAT_XRGB8888,
		8,8,192,256,32,96,N150_RENDER_SURFACE_BYTES,N150_RENDER_SURFACE_BYTES,0,0};
	for(uint32_t y=0;y<copy.height;++y)
		memcpy(expected+copy.destinationOffset+y*copy.destinationPitch,
			source+copy.sourceOffset+y*copy.sourcePitch,copy.width*4);
	if(!draw(fd,N150_RENDER_COPY,sourceHandle,destinationHandle,copy)
		|| !transfer(fd,N150_RENDER_READ,destinationHandle,destinationRead)
		|| !transfer(fd,N150_RENDER_READ,sourceHandle,sourceRead)
		|| !same(destinationRead,expected,sizeof(expected))
		|| !same(sourceRead,source,sizeof(source))) {
		release(fd,sourceHandle); release(fd,destinationHandle); close(fd);
		puts("render_positive_copy=FAIL source_or_destination"); return 8;
	}
	puts("render_positive_copy=PASS unequal_pitches=1 source_preserved=1 full_buffer=verified");

	if (packed) {
		n150_render_batch batch{};
		batch.count=16;
		for (unsigned i=0;i<batch.count;++i) {
			const bool isCopy=i%2;
			const unsigned dst=(i/4)*6*256+(i%4)*32;
			const unsigned src=(i/4)*6*192+(i%4)*32;
			const unsigned tint=0xff712354u+i;
			batch.jobs[i]={1,isCopy ? 2u:1u,1,8,6,isCopy ? 192u:0u,256,isCopy ? src:0u,
				dst,isCopy ? 8192u:0u,8192,isCopy ? 0u:tint,0};
			for (unsigned y=0;y<6;++y) for (unsigned x=0;x<8;++x) {
				auto* p=expected+dst+y*256+x*4;
				if (isCopy) memcpy(p,source+src+y*192+x*4,4);
				else memcpy(p,&tint,4);
			}
		}
		if (!drawBatch(fd,sourceHandle,destinationHandle,batch)
			|| !transfer(fd,N150_RENDER_READ,destinationHandle,destinationRead)
			|| !transfer(fd,N150_RENDER_READ,sourceHandle,sourceRead)
			|| !same(destinationRead,expected,sizeof(expected))
			|| !same(sourceRead,source,sizeof(source))) {
			release(fd,sourceHandle); release(fd,destinationHandle); close(fd);
			puts("render_batch=FAIL"); return 10;
		}
		puts("render_batch=PASS packets=16 copy=8 fill=8 full_buffer=verified");
	}

	const bool freed=release(fd,sourceHandle);
	n150_render_command stale{};
	stale.version=N150_RENDER_VERSION;
	stale.operation=N150_RENDER_READ;
	stale.destination=sourceHandle;
	stale.offset=0;
	stale.size=4;
	const bool staleRejected=freed && !control(fd,stale);
	const bool doubleFreeRejected=freed && !release(fd,sourceHandle);
	printf("render_negative_stale_handle=%s double_free=%s\n",
		staleRejected?"PASS":"FAIL",doubleFreeRejected?"PASS":"FAIL");
	const bool released=release(fd,destinationHandle);
	const bool clean=released && staleRejected && doubleFreeRejected;
	const bool observed=clean && (!hold || readyWindow(fd,required));
	const int closed=close(fd);
	if (!observed || closed!=0) {
		puts("render_api=FAIL release_or_readiness"); return 9;
	}
	if (hold) puts("render_window=CLOSED peer_not_assumed=1");

	// Reopening creates a new generation namespace; the previous handle stays stale.
	const int reopened=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	uint64_t newHandle=0;
	const bool reopenedOk=reopened>=0 && surface(reopened,32,24,newHandle);
	n150_render_command staleAfterReopen{};
	staleAfterReopen.version=N150_RENDER_VERSION;
	staleAfterReopen.operation=N150_RENDER_READ;
	staleAfterReopen.destination=sourceHandle;
	staleAfterReopen.size=4;
	const bool reopenGenerationRejected=reopenedOk && newHandle!=sourceHandle
		&& !control(reopened,staleAfterReopen);
	if(reopenedOk) release(reopened,newHandle);
	if(reopened>=0) close(reopened);
	printf("render_negative_reopen_generation=%s\n",
		reopenGenerationRejected?"PASS":"FAIL");
	return staleRejected && doubleFreeRejected && reopenGenerationRejected ? 0 : 9;
}
