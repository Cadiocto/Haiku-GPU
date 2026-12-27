// SPDX-License-Identifier: MIT
#include <Drivers.h>
#include <KernelExport.h>
#include <lock.h>
#include <team.h>
#include <vm/vm.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "BufferLabAbi.h"
#include "BufferLabVertex.h"

namespace {
constexpr char kName[]="misc/n150_buffer_lab";
constexpr unsigned kSlots=4,kMaxOpens=8;
int32 sOpens=0;
struct Slot {
	area_id area;
	void* cpu;
	uint32_t bytes;
	uint64_t handle;
	area_id view;
	void* viewAddress;
	uint64_t serial;
	bool published;
};
struct Session {
	mutex lock;
	bool closed;
	uint32_t next;
	uint32_t ownerSerial;
	team_id team;
	Slot slots[kSlots];
};
uint32_t sSerial=0;

status_t revokeView(Slot& s,team_id team)
{
	if (s.view<0) return B_OK;
	// Invalidate descendant aliases even if the primary team's area has
	// already disappeared after exec/exit.
	const auto revoke=vm_change_clones_to_null_areas(s.area);
	if (revoke!=B_OK) return revoke;
	area_info info{};
	if (get_area_info(s.view,&info)==B_OK && info.team==team && info.address==s.viewAddress) {
		// The mapping belongs to the client address space. delete_area()
		// only targets the kernel team from a driver.
		const auto deleted=vm_delete_area(team,s.view,true);
		if (deleted!=B_OK && get_area_info(s.view,&info)==B_OK
			&& info.team==team && info.address==s.viewAddress) return deleted;
	}
	s.view=-1; s.viewAddress=nullptr;
	return B_OK;
}
status_t release(Slot& s,team_id team)
{
	if (s.area<0) return B_OK;
	const auto revoke=revokeView(s,team);
	if (revoke!=B_OK) return revoke;
	const auto result=delete_area(s.area);
	if (result==B_OK) s={-1,nullptr,0,0,-1,nullptr,0,false};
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
	context->team=team_get_current_team_id();
	for (auto& s:context->slots) { s.area=-1; s.view=-1; }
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
		cmd.capabilities=1; // CPU-owned staging only, including read-only views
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
			s={a,cpu,cmd.size,(uint64_t(c.ownerSerial)<<32)|++c.next,-1,nullptr,0,false};
			cmd.handle=s.handle;
			memset(cmd.bytes,0,sizeof(cmd.bytes));
			return B_OK;
		}
		return B_BUSY;
	}
	for (auto& s:c.slots) {
		if (s.area<0 || !cmd.handle || s.handle!=cmd.handle) continue;
		if (s.published && (cmd.op==N150_LAB_WRITE || cmd.op==N150_LAB_FREE)) return B_BUSY;
		if (cmd.op==N150_LAB_FREE)
			return (!cmd.size && !cmd.offset) ? release(s,c.team) : B_BAD_VALUE;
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

bool exactView(const Slot& s,const n150_buffer_cpu_map& req)
{
	return s.view>=0 && s.view==req.area && s.bytes==req.length
		&& req.address==reinterpret_cast<uintptr_t>(s.viewAddress);
}

bool readableView(const Slot& s,team_id team)
{
	area_info info{};
	return get_area_info(s.view,&info)==B_OK && info.team==team && info.address==s.viewAddress
		&& (info.protection&B_READ_AREA) && !(info.protection&B_WRITE_AREA);
}

status_t handoff(Session& c,void* user,size_t size,bool finish)
{
	if (size!=sizeof(n150_buffer_cpu_lease)) return B_BAD_VALUE;
	n150_buffer_cpu_lease req{};
	const auto st=user_memcpy(&req,user,sizeof(req));
	if (st!=B_OK) return st;
	const auto& view=req.view;
	if (view.version!=N150_LAB_MAP_VERSION || view.flags || !view.handle
		|| view.reserved || view.padding || bool(req.serial)!=finish) return B_BAD_VALUE;

	mutex_lock(&c.lock);
	const auto result=[&]() -> status_t {
		if (c.closed) return B_FILE_ERROR;
		for (auto& s:c.slots) {
			if (s.area<0 || s.handle!=view.handle) continue;
			if (!exactView(s,view)) return B_BAD_VALUE;
			if (finish) {
				if (!s.published || req.serial!=s.serial) return B_BAD_VALUE;
				const auto revoked=revokeView(s,c.team);
				if (revoked==B_OK) s.published=false;
				return revoked;
			}
			if (s.published || s.serial==UINT64_MAX) return B_BUSY;
			if (!readableView(s,c.team)) return B_BAD_DATA;
			// A partial copyout may expose a serial. Never reuse that
			// serial, even if the mapping and BO remain unchanged.
			req.serial=++s.serial;
			const auto copied=user_memcpy(user,&req,sizeof(req));
			s.published=copied==B_OK;
			return copied;
		}
		return B_ENTRY_NOT_FOUND;
	}();
	mutex_unlock(&c.lock);
	return result;
}

status_t mapCpu(Session& c,void* user,size_t size,bool unmap)
{
	if (size!=sizeof(n150_buffer_cpu_map)) return B_BAD_VALUE;
	n150_buffer_cpu_map req{};
	const auto st=user_memcpy(&req,user,sizeof(req));
	if (st!=B_OK) return st;
	if (req.version!=N150_LAB_MAP_VERSION || req.flags || !req.handle || req.reserved
		|| req.padding || (!unmap && (req.address || req.area || req.length))) return B_BAD_VALUE;

	mutex_lock(&c.lock);
	const auto result=[&]() -> status_t {
		if (c.closed) return B_FILE_ERROR;
		for (auto& s:c.slots) {
			if (s.area<0 || s.handle!=req.handle) continue;
			if (s.published) return B_BUSY;
			if (unmap) return exactView(s,req) ? revokeView(s,c.team) : B_BAD_VALUE;
			if (s.view>=0 && !readableView(s,c.team)) {
				// Exec/another address-space transition: revoke old
				// aliases before creating a replacement.
				const auto revoke=revokeView(s,c.team);
				if (revoke!=B_OK) return revoke;
			}
			bool created=false;
			if (s.view<0) {
				s.view=vm_clone_area(c.team,"n150 CPU-only staging",&s.viewAddress,
					B_RANDOMIZED_ANY_ADDRESS,B_READ_AREA|B_KERNEL_AREA,
					REGION_NO_PRIVATE_MAP,s.area,true);
				if (s.view<0) return s.view;
				created=true;
			}
			req.area=s.view; req.length=s.bytes;
			req.address=reinterpret_cast<uintptr_t>(s.viewAddress);
			const auto copy=user_memcpy(user,&req,sizeof(req));
			if (copy!=B_OK && created) revokeView(s,c.team);
			return copy;
		}
		return B_ENTRY_NOT_FOUND;
	}();
	mutex_unlock(&c.lock);
	return result;
}

// One authoritative read for both the CPU ioctl and a private owner
// holding a reference to this open. The GPU never sees the BO or its view.
status_t captureVertex(Session& c,uint64_t handle,uint64_t serial,uint32_t offset,
	uint32_t (&words)[12])
{
	if (c.team!=team_get_current_team_id()) return B_NOT_ALLOWED;
	if (!handle || !serial || (offset&3)) return B_BAD_VALUE;
	mutex_lock(&c.lock);
	const auto result=[&]() -> status_t {
		if (c.closed) return B_FILE_ERROR;
		for (const auto& s:c.slots) {
			if (s.area<0 || s.handle!=handle) continue;
			if (!s.published || s.serial!=serial || offset>s.bytes || sizeof(words)>s.bytes-offset)
				return B_BAD_VALUE;
			if (!readableView(s,c.team)) return B_BAD_DATA;
			memcpy(words,static_cast<const uint8_t*>(s.cpu)+offset,sizeof(words));
			return B_OK;
		}
		return B_ENTRY_NOT_FOUND;
	}();
	mutex_unlock(&c.lock);
	return result;
}

status_t labControl(void* cookie,uint32 op,void* user,size_t size)
{
	auto& c=*static_cast<Session*>(cookie);
	// A descriptor inherited by another team does not transfer ownership
	// of BOs or the right to remove the original team's mappings.
	if (c.team!=team_get_current_team_id()) return B_NOT_ALLOWED;
	if (op==N150_LAB_CPU_VERTEX) {
		if (size!=sizeof(n150_buffer_cpu_vertex)) return B_BAD_VALUE;
		n150_buffer_cpu_vertex snapshot{};
		auto result=user_memcpy(&snapshot,user,sizeof(snapshot));
		if (result!=B_OK) return result;
		if (snapshot.version!=N150_LAB_VERTEX_VERSION) return B_BAD_VALUE;
		result=captureVertex(c,snapshot.handle,snapshot.serial,snapshot.offset,snapshot.words);
		return result==B_OK ? user_memcpy(user,&snapshot,sizeof(snapshot)) : result;
	}
	if (op==N150_LAB_CPU_PUBLISH || op==N150_LAB_CPU_RELEASE)
		return handoff(c,user,size,op==N150_LAB_CPU_RELEASE);
	if (op==N150_LAB_CPU_MAP || op==N150_LAB_CPU_UNMAP)
		return mapCpu(c,user,size,op==N150_LAB_CPU_UNMAP);
	if (op!=N150_LAB_CONTROL) return B_NOT_SUPPORTED;
	if (size!=sizeof(n150_buffer_lab)) return B_BAD_VALUE;
	auto* cmd=static_cast<n150_buffer_lab*>(malloc(sizeof(n150_buffer_lab)));
	if (!cmd) return B_NO_MEMORY;
	auto result=user_memcpy(cmd,user,sizeof(*cmd));
	if (result==B_OK) {
		mutex_lock(&c.lock);
		result=execute(c,*cmd);
		if (result==B_OK && (cmd->op==N150_LAB_QUERY || cmd->op==N150_LAB_ALLOC
			|| cmd->op==N150_LAB_READ)) {
			result=user_memcpy(user,cmd,sizeof(*cmd));
			if (result!=B_OK && cmd->op==N150_LAB_ALLOC) {
				for (auto& s:c.slots)
					if (s.area>=0 && s.handle==cmd->handle) release(s,c.team);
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
	for (auto& s:c->slots) released=(release(s,c->team)==B_OK) && released;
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

// Private synchronous adapter only. The caller retains the session until
// return. No module registration, resource export or render ioctl.
bool n150_lab_copy_vertex(void* cookie,uint64_t handle,uint64_t serial,uint32_t offset,
	uint32_t (&words)[12])
{
	return cookie && captureVertex(*static_cast<Session*>(cookie),handle,serial,offset,words)==B_OK;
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
