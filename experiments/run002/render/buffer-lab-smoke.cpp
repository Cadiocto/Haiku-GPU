// SPDX-License-Identifier: MIT
#include <fcntl.h>
#include <OS.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <stdio.h>
#include "BufferLabAbi.h"

static int run(int& a,int b)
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
	const int alias=dup(a);
	if (alias<0) return 14;
	const int original=a;
	a=alias;
	if (close(original)!=0) return 15;
	const auto lease=[](int fd,n150_buffer_cpu_lease& output,bool finish) {
		const auto op=finish ? N150_LAB_CPU_RELEASE : N150_LAB_CPU_PUBLISH;
		return ioctl(fd,op,&output,sizeof(output))==0;
	};
	c={N150_LAB_VERSION,N150_LAB_WRITE,4,4092,handle,0,0,{1,2,3,4}};
	if (!request(a,c)) return 26;
	n150_buffer_cpu_lease published{mapping,0};
	if (!lease(a,published,false) || !published.serial || lease(b,published,true)) return 16;
	n150_buffer_cpu_vertex snapshot{N150_LAB_VERTEX_VERSION,4096-44,handle,published.serial,{}};
	if (ioctl(a,N150_LAB_CPU_VERTEX,&snapshot,sizeof(snapshot))==0) return 22;
	snapshot.offset=4096-48;
	if (ioctl(b,N150_LAB_CPU_VERTEX,&snapshot,sizeof(snapshot))==0
		|| ioctl(a,N150_LAB_CPU_VERTEX,&snapshot,sizeof(snapshot))!=0) return 23;
	for (unsigned i=0;i<12;++i)
		if (snapshot.words[i]!=(i==11 ? UINT32_C(0x04030201) : 0)) return 24;
	c.bytes[0]=99;
	if (request(a,c) || view[4096]!=42
		|| ioctl(a,N150_LAB_CPU_UNMAP,&mapping,sizeof(mapping))==0) return 17;
	c={N150_LAB_VERSION,N150_LAB_FREE,0,0,handle,0,0,{}};
	area_info info{};
	if (request(a,c) || !lease(a,published,true) || lease(a,published,true)
		|| get_area_info(mapping.area,&info)==B_OK) return 18;
	if (ioctl(a,N150_LAB_CPU_VERTEX,&snapshot,sizeof(snapshot))==0) return 25;
	auto old=mapping;
	mapping={N150_LAB_MAP_VERSION,0,handle,0,0,0,0,0};
	if (ioctl(a,N150_LAB_CPU_MAP,&mapping,sizeof(mapping))!=0 || !mapping.address
		|| mapping.length!=4097 || ioctl(a,N150_LAB_CPU_UNMAP,&old,sizeof(old))==0
		|| reinterpret_cast<const volatile uint8_t*>(uintptr_t(mapping.address))[4096]!=42)
		return 19;
	if (ioctl(a,N150_LAB_CPU_UNMAP,&mapping,sizeof(mapping))!=0
		|| get_area_info(mapping.area,&info)==B_OK) return 20;
	mapping={N150_LAB_MAP_VERSION,0,handle,0,0,0,0,0};
	if (ioctl(a,N150_LAB_CPU_MAP,&mapping,sizeof(mapping))!=0 || !mapping.address)
		return 21;
	if (!request(a,c) || request(a,c)) return 8;
	if (get_area_info(mapping.area,&info)==B_OK) return 13;
	printf("buffer_lab=PASS native_pinned_cpu_storage=1 vertex_snapshot=1 cross_open=denied gpu_dma=0 submission=0\n");
	return 0;
}
int main()
{
	int a=open(RENKU_N150_BUFFER_LAB,O_RDWR), b=open(RENKU_N150_BUFFER_LAB,O_RDWR);
	const int r=a<0 || b<0 ? 9 : run(a,b);
	if (a>=0) close(a);
	if (b>=0) close(b);
	if (r) printf("buffer_lab=FAIL test=%d\n",r);
	return r;
}
