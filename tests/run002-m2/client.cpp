// SPDX-License-Identifier: MIT
#include <Drivers.h>
#include <team.h>
#include <cassert>
#include <cstdarg>
#include "NativeRenderService.h"
#include "probe.h"
#define main stockRenderClient
#include "n150-render-client.cpp"
#undef main
extern "C" device_hooks* find_device(const char*);
static uint8_t* areas[32]{};
static void* sessions[8]{};
static constexpr int kFd=51;
static status_t lastStatus;
static device_hooks* hooks;
area_id create_surface_area(const char*,void** p,unsigned,size_t n,unsigned,unsigned)
{
	assert(n==N150_RENDER_SURFACE_BYTES);
	for (int i=0;i<32;++i) {
		if (areas[i]) continue;
		*p=areas[i]=new uint8_t[n]; return i;
	}
	return B_BUSY;
}
status_t delete_surface_area(area_id id)
{
	assert(id>=0 && id<32 && areas[id]);
	delete[] areas[id]; areas[id]=nullptr; return B_OK;
}
team_id team_get_current_team_id() { return 53; }
extern "C" int __wrap_open(const char* name,int flags,...)
{
	assert(!strcmp(name,RENKU_N150_RENDER_DEVICE) && flags==O_RDWR);
	hooks=find_device(name+5);
	for (int i=0;i<8;++i) if (!sessions[i]) {
		lastStatus=hooks->open(name+5,flags,&sessions[i]);
		return lastStatus==B_OK?kFd+i:-1;
	}
	return -1;
}
extern "C" int __wrap_close(int fd)
{
	assert(fd>=kFd && fd<kFd+8);
	auto& p=sessions[fd-kFd];
	assert(p && hooks->close(p)==B_OK && hooks->free(p)==B_OK);
	p=nullptr; return 0;
}
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd>=kFd && fd<kFd+8 && sessions[fd-kFd] && op==N150_RENDER_CONTROL);
	va_list args;
	va_start(args,op);
	auto* c=va_arg(args,n150_render_command*);
	const size_t size=va_arg(args,size_t);
	va_end(args);
	lastStatus=hooks->control(sessions[fd-kFd],op,c,size);
	return lastStatus==B_OK ? 0:-1;
}
int m2Client()
{
	using C=Case16;
	if (scenario16==C::Client) return stockRenderClient();
	const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	assert(fd>=0);
	n150_render_command query{};
	query.version=N150_RENDER_VERSION;
	query.operation=N150_RENDER_QUERY;
	assert(control(fd,query) && query.backendState==N150_RENDER_BACKEND_NOT_STARTED);
	uint64_t a=0,b=0;
	assert(surface(fd,64,32,a) && surface(fd,64,32,b) && a!=b);
	constexpr unsigned n=N150_RENDER_SURFACE_BYTES;
	uint8_t pa[n],pb[n],actual[n];
	for (unsigned i=0;i<n;++i) { pa[i]=uint8_t(i*7+1); pb[i]=uint8_t(i*19+3); }
	assert(transfer(fd,N150_RENDER_WRITE,a,pa) && transfer(fd,N150_RENDER_WRITE,b,pb));
	int result=0;
	for (unsigned i=0;i<3;++i) {
		const bool copy=i==1;
		const unsigned pitch=256,offset=288,target=608,w=32,h=22;
		const uint32_t color=i==0?0xff932414u:0xff03a8e1u;
		const n150_render_blt req{1,copy?2u:1u,1,w,h,copy?pitch:0,pitch,copy?offset:0,
			copy?target:offset,copy?n:0,n,copy?0:color,0};
		const bool ok=draw(fd,copy?N150_RENDER_COPY:N150_RENDER_FILL,copy?a:0,copy?b:a,req);
		uint32_t state;
		int32_t status;
		assert(gN150RenderService.query(&state,&status)==B_OK);
		printf("M2 op=%u ok=%d ioctl=%d backend=%u service=%d\n",i+1,ok,lastStatus,state,status);
		if (!ok) {
			if (scenario16==C::Before && i==1) {
				assert(lastStatus==B_NOT_ALLOWED && status==lastStatus && state==N150_RENDER_BACKEND_BLOCKED);
				break;
			}
			result=1+i; break;
		}
		assert(state==N150_RENDER_BACKEND_READY && !status);
		for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x) {
			const unsigned j=y*pitch+x*4;
			if (copy) memcpy(pb+target+j,pa+offset+j,4);
			else memcpy(pa+offset+j,&color,4);
		}
		assert(transfer(fd,N150_RENDER_READ,a,actual) && same(actual,pa,n));
		assert(transfer(fd,N150_RENDER_READ,b,actual) && same(actual,pb,n));
	}
	#ifdef M2_SERVICE_DESKTOP
	if (!result && scenario16==C::Desktop) {
		extern void m2_run_desktop();
		m2_run_desktop();
	}
#endif
	assert(release(fd,a) && release(fd,b) && close(fd)==0);
	return result;
}
int runReport(int) { abort(); }
