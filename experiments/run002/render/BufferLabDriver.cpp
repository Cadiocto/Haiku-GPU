// SPDX-License-Identifier: MIT
#include <Drivers.h>
#include <KernelExport.h>
#include <lock.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "BufferLabAbi.h"

namespace {
constexpr char kName[]="misc/n150_buffer_lab";
constexpr unsigned kSlots=4,kMaxOpens=8;
int32 sOpens=0;
struct Slot {
	area_id area;
	void* cpu;
	uint32_t bytes;
	uint64_t handle;
};
struct Session {
	mutex lock;
	bool closed;
	uint32_t next;
	uint32_t ownerSerial;
	Slot slots[kSlots];
};
uint32_t sSerial=0;

status_t release(Slot& s)
{
	if (s.area<0) return B_OK;
	const auto result=delete_area(s.area);
	if (result==B_OK) s={-1,nullptr,0,0};
	return result;
}

status_t openLab(const char*,uint32 flags,void** out)
{
	// Experimental CPU storage, deliberately not a DRM/render device.
	if ((flags&O_ACCMODE)!=O_RDWR || geteuid()!=0) return B_NOT_ALLOWED;
	if (atomic_add(&sOpens,1)>=int32(kMaxOpens)) {
		atomic_add(&sOpens,-1);
		return B_BUSY;
	}
	auto* context=static_cast<Session*>(calloc(1,sizeof(Session)));
	if (!context) { atomic_add(&sOpens,-1); return B_NO_MEMORY; }
	// Per-open handle high halves never wrap. No cross-open aliases.
	uint32_t old=__atomic_load_n(&sSerial,__ATOMIC_RELAXED);
	while (old!=UINT32_MAX && !__atomic_compare_exchange_n(&sSerial,&old,old+1,false,
		__ATOMIC_RELAXED,__ATOMIC_RELAXED)) {}
	if (old==UINT32_MAX) { free(context); atomic_add(&sOpens,-1); return B_BUSY; }
	context->ownerSerial=old+1;
	for (auto& s:context->slots) s.area=-1;
	mutex_init(&context->lock,"n150 buffer lab");
	*out=context;
	return B_OK;
}

status_t execute(Session& c,n150_buffer_lab& cmd)
{
	if (c.closed) return B_FILE_ERROR;
	if (cmd.version!=N150_LAB_VERSION || cmd.reserved || cmd.capabilities)
		return B_BAD_VALUE;
	if (cmd.op==N150_LAB_QUERY) {
		if (cmd.handle || cmd.size || cmd.offset) return B_BAD_VALUE;
		cmd.capabilities=1; // CPU-owned staging only; no mapping or submission
		memset(cmd.bytes,0,sizeof(cmd.bytes));
		return B_OK;
	}
	if (cmd.op==N150_LAB_ALLOC) {
		if (cmd.handle || cmd.offset || !cmd.size || cmd.size>N150_LAB_MAX_BYTES)
			return B_BAD_VALUE;
		if (c.next==UINT32_MAX) return B_BUSY;
		for (auto& s:c.slots) {
			if (s.area>=0) continue;
			const size_t bytes=(cmd.size+B_PAGE_SIZE-1)&~size_t(B_PAGE_SIZE-1);
			void* cpu=nullptr;
			const area_id a=create_area("n150 lab private buffer",&cpu,B_ANY_KERNEL_ADDRESS,
				bytes,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
			if (a<0) return a;
			if (!cpu) { delete_area(a); return B_BAD_DATA; }
			memset(cpu,0,bytes);
			s={a,cpu,cmd.size,(uint64_t(c.ownerSerial)<<32)|++c.next};
			cmd.handle=s.handle;
			memset(cmd.bytes,0,sizeof(cmd.bytes));
			return B_OK;
		}
		return B_BUSY;
	}
	for (auto& s:c.slots) {
		if (s.area<0 || !cmd.handle || s.handle!=cmd.handle) continue;
		if (cmd.op==N150_LAB_FREE)
			return (!cmd.size && !cmd.offset) ? release(s) : B_BAD_VALUE;
		if (!cmd.size || cmd.size>N150_LAB_CHUNK || cmd.offset>s.bytes
			|| cmd.size>s.bytes-cmd.offset) return B_BAD_VALUE;
		auto* data=static_cast<uint8_t*>(s.cpu)+cmd.offset;
		if (cmd.op==N150_LAB_WRITE) {
			memcpy(data,cmd.bytes,cmd.size);
			return B_OK;
		}
		if (cmd.op==N150_LAB_READ) {
			memset(cmd.bytes,0,sizeof(cmd.bytes));
			memcpy(cmd.bytes,data,cmd.size);
			return B_OK;
		}
		return B_NOT_SUPPORTED;
	}
	return B_ENTRY_NOT_FOUND;
}

status_t labControl(void* cookie,uint32 op,void* user,size_t size)
{
	if (op!=N150_LAB_CONTROL) return B_NOT_SUPPORTED;
	if (size!=sizeof(n150_buffer_lab)) return B_BAD_VALUE;
	auto* cmd=static_cast<n150_buffer_lab*>(malloc(sizeof(n150_buffer_lab)));
	if (!cmd) return B_NO_MEMORY;
	auto result=user_memcpy(cmd,user,sizeof(*cmd));
	if (result==B_OK) {
		auto& c=*static_cast<Session*>(cookie);
		mutex_lock(&c.lock);
		result=execute(c,*cmd);
		if (result==B_OK && (cmd->op==N150_LAB_QUERY || cmd->op==N150_LAB_ALLOC
			|| cmd->op==N150_LAB_READ)) {
			result=user_memcpy(user,cmd,sizeof(*cmd));
			if (result!=B_OK && cmd->op==N150_LAB_ALLOC) {
				for (auto& s:c.slots)
					if (s.area>=0 && s.handle==cmd->handle) release(s);
			}
		}
		mutex_unlock(&c.lock);
	}
	free(cmd);
	return result;
}

status_t labClose(void* cookie)
{
	auto& c=*static_cast<Session*>(cookie);
	mutex_lock(&c.lock);
	c.closed=true;
	mutex_unlock(&c.lock);
	return B_OK;
}
status_t labFree(void* cookie)
{
	auto* c=static_cast<Session*>(cookie);
	bool released=true;
	for (auto& s:c->slots) released=(release(s)==B_OK) && released;
	// Failed native teardown holds this bounded slot until reboot.
	if (released) atomic_add(&sOpens,-1);
	mutex_destroy(&c->lock);
	free(c);
	return released ? B_OK : B_BUSY;
}

status_t unsupportedRead(void*,off_t,void*,size_t* size) { *size=0; return B_NOT_SUPPORTED; }
status_t unsupportedWrite(void*,off_t,const void*,size_t* size) { *size=0; return B_NOT_SUPPORTED; }
device_hooks sHooks={openLab,labClose,labFree,labControl,unsupportedRead,unsupportedWrite,
	nullptr,nullptr,nullptr,nullptr};
}

extern "C" {
int32 api_version=B_CUR_DRIVER_API_VERSION;
status_t init_hardware() { return B_OK; }
status_t init_driver() { return B_OK; }
void uninit_driver() {}
const char** publish_devices()
{
	static const char* names[]={kName,nullptr};
	return names;
}
device_hooks* find_device(const char* name)
{
	return name && !strcmp(name,kName) ? &sHooks : nullptr;
}
}
