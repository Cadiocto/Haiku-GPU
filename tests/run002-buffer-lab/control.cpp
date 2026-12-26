// SPDX-License-Identifier: MIT
// Exercise the compiled driver's public hooks. Only the OS services are simulated.
#include "BufferLabAbi.h"
#include <Drivers.h>
#include <vm/vm.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <OS.h>

static team_id team=17;
static uid_t uid=0;
static unsigned copyFault=0;
static bool revokeFault=false;
static area_id nextView=100;
static unsigned active=0,views=0;
struct Area {
	bool allocated;
	area_id view;
	area_info info;
	uint8_t bytes[N150_LAB_MAX_BYTES];
};
static Area pool[8];
uid_t geteuid() noexcept { return uid; }
team_id team_get_current_team_id() { return team; }
status_t user_memcpy(void* dst,const void* src,size_t size)
{
	if (copyFault && !--copyFault) return B_BAD_DATA;
	memcpy(dst,src,size);
	return B_OK;
}
area_id create_area(const char*,void** out,unsigned where,size_t size,unsigned lock,unsigned flags)
{
	assert(where==B_ANY_KERNEL_ADDRESS && size && size<=N150_LAB_MAX_BYTES && !(size%4096)
		&& lock==B_FULL_LOCK && flags==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
	for (auto& a:pool) {
		if (a.allocated) continue;
		a.allocated=true;
		a.view=-1;
		memset(a.bytes,0xcd,sizeof(a.bytes));
		*out=a.bytes;
		++active;
		return area_id(&a-pool);
	}
	return B_NO_MEMORY;
}
status_t delete_area(area_id id)
{
	auto& a=pool[id];
	assert(a.allocated && a.view<0 && active);
	a.allocated=false;
	--active;
	return B_OK;
}
area_id vm_clone_area(team_id owner,const char*,void** out,unsigned where,unsigned prot,
	unsigned mode,area_id id,bool kernel)
{
	auto& a=pool[id];
	assert(owner==team && kernel && where==B_RANDOMIZED_ANY_ADDRESS
		&& prot==(B_READ_AREA|B_KERNEL_AREA) && mode==REGION_NO_PRIVATE_MAP
		&& a.allocated && a.view<0);
	*out=a.bytes;
	a.info={owner,*out,prot};
	++views;
	return a.view=nextView++;
}
status_t get_area_info(area_id id,area_info* out)
{
	for (auto& a:pool) {
		if (!a.allocated || a.view!=id) continue;
		*out=a.info;
		return B_OK;
	}
	return B_ENTRY_NOT_FOUND;
}
status_t vm_change_clones_to_null_areas(area_id id)
{
	assert(pool[id].allocated);
	if (revokeFault) return B_BUSY;
	pool[id].info.protection=0;
	return B_OK;
}
status_t vm_delete_area(team_id owner,area_id id,bool kernel)
{
	for (auto& a:pool) {
		if (!a.allocated || a.view!=id) continue;
		assert(kernel && a.info.team==owner && !a.info.protection && views);
		a.view=-1;
		--views;
		return B_OK;
	}
	return B_ENTRY_NOT_FOUND;
}

// Execute the same native user client with a tiny descriptor table. Only
// aliases of one open share a driver cookie. The last close retires it.
namespace client {
static void* handles[3];
static auto* driver=find_device("misc/n150_buffer_lab");

static int open(const char* path,int flags)
{
	assert(!strcmp(path,RENKU_N150_BUFFER_LAB));
	for (int i=0;i<3;++i) {
		if (!handles[i] && driver->open(path+5,flags,&handles[i])==B_OK) return i;
	}
	return -1;
}

static int dup(int fd)
{
	assert(fd>=0 && fd<3 && handles[fd]);
	for (int i=0;i<3;++i) {
		if (handles[i]) continue;
		handles[i]=handles[fd];
		return i;
	}
	return -1;
}

static int close(int fd)
{
	assert(fd>=0 && fd<3 && handles[fd]);
	auto* cookie=handles[fd];
	handles[fd]=nullptr;
	for (auto* remaining:handles)
		if (cookie==remaining) return 0;
	return driver->close(cookie)==B_OK && driver->free(cookie)==B_OK ? 0 : -1;
}

static int ioctl(int fd,uint32 op,void* arg,size_t size)
{
	assert(fd>=0 && fd<3 && handles[fd]);
	return driver->control(handles[fd],op,arg,size)==B_OK ? 0 : -1;
}

#include "../../experiments/run002/render/buffer-lab-smoke.cpp"
}

int main()
{
	const char* name="misc/n150_buffer_lab";
	auto* h=find_device(name);
	assert(h && !find_device("misc/n150_render"));
	void *a=nullptr,*b=nullptr;
	uid=1;
	assert(h->open(name,O_RDWR,&a)==B_NOT_ALLOWED);
	uid=0;
	assert(h->open(name,O_RDONLY,&a)==B_NOT_ALLOWED);
	assert(h->open(name,O_RDWR,&a)==B_OK && h->open(name,O_RDWR,&b)==B_OK);
	auto request=[&](void* session,n150_buffer_lab& cmd) {
		return h->control(session,N150_LAB_CONTROL,&cmd,sizeof(cmd));
	};
	auto view=[&](void* session,n150_buffer_cpu_map& m,bool unmap=false) {
		return h->control(session,unmap ? N150_LAB_CPU_UNMAP : N150_LAB_CPU_MAP,&m,sizeof(m));
	};
	n150_buffer_lab cmd{N150_LAB_VERSION,N150_LAB_QUERY,0,0,0,0,0,{}};
	assert(request(a,cmd)==B_OK && cmd.capabilities==1);
	cmd={N150_LAB_VERSION,N150_LAB_ALLOC,4097,0,0,0,0,{}};
	copyFault=2;
	assert(request(a,cmd)==B_BAD_DATA && !active && !cmd.handle);
	assert(request(a,cmd)==B_OK && cmd.handle && active==1);
	const auto handle=cmd.handle;
	cmd={N150_LAB_VERSION,N150_LAB_WRITE,2,4096,handle,0,0,{42,7}};
	assert(request(a,cmd)==B_BAD_VALUE);
	cmd.size=1;
	assert(request(b,cmd)==B_ENTRY_NOT_FOUND && request(a,cmd)==B_OK);
	n150_buffer_cpu_map empty{N150_LAB_MAP_VERSION,0,handle,0,0,0,0,0};
	auto m=empty;
	copyFault=2;
	assert(view(a,m)==B_BAD_DATA && !views && active==1);
	assert(view(b,m)==B_ENTRY_NOT_FOUND && view(a,m)==B_OK && views==1);
	const auto* data=reinterpret_cast<const uint8_t*>(uintptr_t(m.address));
	assert(m.length==4097 && data[4096]==42 && !data[4097] && !data[8191]);
	auto again=empty;
	assert(view(a,again)==B_OK && !memcmp(&again,&m,sizeof(m)) && views==1);
	++team; // inherited descriptor must not authorize any BO operation
	cmd.bytes[0]=99;
	assert(request(a,cmd)==B_NOT_ALLOWED && data[4096]==42);
	cmd.op=N150_LAB_READ;
	assert(request(a,cmd)==B_NOT_ALLOWED);
	cmd={N150_LAB_VERSION,N150_LAB_FREE,0,0,handle,0,0,{}};
	assert(request(a,cmd)==B_NOT_ALLOWED);
	cmd={N150_LAB_VERSION,N150_LAB_ALLOC,4097,0,0,0,0,{}};
	assert(request(a,cmd)==B_NOT_ALLOWED);
	cmd={N150_LAB_VERSION,N150_LAB_QUERY,0,0,0,0,0,{}};
	assert(request(a,cmd)==B_NOT_ALLOWED);
	assert(view(a,empty)==B_NOT_ALLOWED && view(a,m,true)==B_NOT_ALLOWED);
	--team;
	assert(active==1 && views==1 && data[4096]==42);
	auto wrong=m;
	++wrong.length;
	assert(view(a,wrong,true)==B_BAD_VALUE && views==1);
	revokeFault=true;
	assert(view(a,m,true)==B_BUSY && views==1 && active==1);
	revokeFault=false;
	assert(view(a,m,true)==B_OK && !views && active==1);
	assert(view(a,m,true)==B_BAD_VALUE);
	again=empty;
	assert(view(a,again)==B_OK && again.area!=m.area && views==1);
	assert(view(a,m,true)==B_BAD_VALUE && views==1); // late unmap after remap
	auto handoff=[&](void* session,n150_buffer_cpu_lease& output,bool finish=false) {
		return h->control(session,finish ? N150_LAB_CPU_RELEASE : N150_LAB_CPU_PUBLISH,
			&output,sizeof(output));
	};
	n150_buffer_cpu_lease token{again,0};
	assert(handoff(b,token)==B_ENTRY_NOT_FOUND);
	assert(h->control(a,N150_LAB_CPU_PUBLISH,&token,sizeof(token)-1)==B_BAD_VALUE);
	++token.view.length;
	assert(handoff(a,token)==B_BAD_VALUE);
	--token.view.length;
	copyFault=2;
	assert(handoff(a,token)==B_BAD_DATA && !token.serial && views==1);
	cmd={N150_LAB_VERSION,N150_LAB_WRITE,1,4096,handle,0,0,{42}};
	assert(request(a,cmd)==B_OK && handoff(a,token)==B_OK && token.serial==2);
	auto busy=token;
	busy.serial=0;
	assert(handoff(a,busy)==B_BUSY);
	assert(view(a,again,true)==B_BUSY && view(a,empty)==B_BUSY);
	cmd.bytes[0]=99;
	assert(request(a,cmd)==B_BUSY && data[4096]==42);
	cmd={N150_LAB_VERSION,N150_LAB_FREE,0,0,handle,0,0,{}};
	assert(request(a,cmd)==B_BUSY && views==1);
	++team;
	assert(handoff(a,token,true)==B_NOT_ALLOWED);
	--team;
	revokeFault=true;
	assert(handoff(a,token,true)==B_BUSY && request(a,cmd)==B_BUSY);
	revokeFault=false;
	assert(handoff(a,token,true)==B_OK && !views && active==1);
	assert(handoff(a,token,true)==B_BAD_VALUE);
	// Force reuse of both area ID and virtual address. Only the producer
	// serial distinguishes these two leases of the same handle.
	nextView=again.area;
	again=empty;
	assert(view(a,again)==B_OK && !memcmp(&again,&token.view,sizeof(again)));
	n150_buffer_cpu_lease fresh{again,0};
	assert(handoff(a,fresh)==B_OK && fresh.serial>token.serial);
	assert(handoff(a,token,true)==B_BAD_VALUE && views==1 && request(a,cmd)==B_BUSY);
	assert(handoff(a,fresh,true)==B_OK && !views);
	again=empty;
	assert(view(a,again)==B_OK);
	cmd={N150_LAB_VERSION,N150_LAB_READ,1,4096,handle,0,0,{}};
	assert(request(a,cmd)==B_OK && cmd.bytes[0]==42 && !cmd.bytes[1]);
	cmd={N150_LAB_VERSION,N150_LAB_FREE,0,0,handle,0,0,{}};
	assert(request(a,cmd)==B_OK && !active && !views);
	assert(request(a,cmd)==B_ENTRY_NOT_FOUND && view(a,again,true)==B_ENTRY_NOT_FOUND);
	cmd={N150_LAB_VERSION,N150_LAB_ALLOC,4097,0,0,0,0,{}};
	assert(request(a,cmd)==B_OK && cmd.handle!=handle);
	m=empty;
	m.handle=cmd.handle;
	assert(view(a,m)==B_OK && !reinterpret_cast<const uint8_t*>(uintptr_t(m.address))[4096]);
	token={m,0};
	assert(handoff(a,token)==B_OK);
	assert(h->close(a)==B_OK && view(a,m,true)==B_FILE_ERROR
		&& handoff(a,token,true)==B_FILE_ERROR);
	assert(h->free(a)==B_OK && !active && !views);
	assert(h->close(b)==B_OK && h->free(b)==B_OK);
	puts("BufferLab client below uses host OS mocks, no GPU");
	assert(client::main()==0 && !active && !views);
	for (auto* fd:client::handles) assert(!fd);
	puts("PASS: BufferLab driver hooks, team and BO isolation, CPU leases, stale serials, copyout faults, dup and close (host OS mocks, no GPU)");
}
