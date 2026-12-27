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
