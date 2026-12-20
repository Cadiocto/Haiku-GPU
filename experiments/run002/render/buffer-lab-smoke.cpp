// SPDX-License-Identifier: MIT
#include <fcntl.h>
#include <OS.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <stdio.h>
#include "BufferLabAbi.h"

static int run(int a,int b)
{
	const auto request = [](int fd,n150_buffer_lab& cmd) {
		return ioctl(fd,N150_LAB_CONTROL,&cmd,sizeof(cmd))==0;
	};
	n150_buffer_lab c{N150_LAB_VERSION,N150_LAB_QUERY,0,0,0,0,0,{}};
	if (!request(a,c) || c.capabilities!=1) return 1;
	c={N150_LAB_VERSION,N150_LAB_ALLOC,4097,0,0,0,0,{}};
	if (!request(a,c) || !c.handle) return 2;
	const uint64_t handle=c.handle;
	c={N150_LAB_VERSION,N150_LAB_ALLOC,4097,0,0,0,0,{}};
	if (!request(b,c) || !c.handle || c.handle==handle) return 3;
	c={N150_LAB_VERSION,N150_LAB_READ,1,4096,handle,0,0,{}};
	if (request(b,c) || !request(a,c) || c.bytes[0]!=0) return 4;
	c={N150_LAB_VERSION,N150_LAB_WRITE,2,4096,handle,0,0,{42,19}};
	if (request(a,c)) return 5;
	c={N150_LAB_VERSION,N150_LAB_WRITE,1,4096,handle,0,0,{213}};
	if (!request(a,c)) return 6;
	c={N150_LAB_VERSION,N150_LAB_READ,1,4096,handle,0,0,{}};
	if (!request(a,c) || c.bytes[0]!=213 || c.bytes[1]!=0) return 7;
	n150_buffer_cpu_map mapping{N150_LAB_MAP_VERSION,0,handle,0,0,0,0,0};
	if (ioctl(b,N150_LAB_CPU_MAP,&mapping,sizeof(mapping))==0
		|| ioctl(a,N150_LAB_CPU_MAP,&mapping,sizeof(mapping))!=0 || !mapping.address
		|| mapping.length!=4097) return 10;
	const auto* view=reinterpret_cast<const volatile uint8_t*>(uintptr_t(mapping.address));
	if (view[4096]!=213 || view[4097]!=0) return 11; // rounded-off bytes stay zero
	c={N150_LAB_VERSION,N150_LAB_WRITE,1,4096,handle,0,0,{42}};
	if (!request(a,c) || view[4096]!=42) return 12;
	c={N150_LAB_VERSION,N150_LAB_FREE,0,0,handle,0,0,{}};
	if (!request(a,c) || request(a,c)) return 8;
	area_info info{};
	if (get_area_info(mapping.area,&info)==B_OK) return 13;
	printf("buffer_lab=PASS native_pinned_cpu_storage=1 cross_open=denied gpu_dma=0 submission=0\n");
	return 0;
}
int main()
{
	const int a=open(RENKU_N150_BUFFER_LAB,O_RDWR), b=open(RENKU_N150_BUFFER_LAB,O_RDWR);
	const int r=a<0 || b<0 ? 9 : run(a,b);
	if (a>=0) close(a);
	if (b>=0) close(b);
	if (r) printf("buffer_lab=FAIL test=%d\n",r);
	return r;
}
