// SPDX-License-Identifier: MIT
#include <Drivers.h>
#include <KernelExport.h>
#include <lock.h>
#include <team.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "RenderAbi.h"
#include "NativeRenderService.h"
#include "CopyPacket.h"

namespace {
constexpr char kName[]="misc/n150_render";
constexpr unsigned kSlots=4,kMaxOpens=8;
int32 sOpens=0;
uint32_t sSerial=0;

struct Slot {
	area_id area;
	void* cpu;
	uint32_t bytes,width,height,pitch,format;
	uint64_t handle;
};
struct Session {
	mutex lock;
	bool closed;
	uint32_t ownerSerial,nextHandle,nextRequest;
	team_id team;
	n150_render_service_info* service;
	Slot slots[kSlots];
};

bool emptyBlt(const n150_render_blt& request)
{
	const n150_render_blt zero{};
	return memcmp(&request,&zero,sizeof(request))==0;
}
status_t release(Slot& slot)
{
	if(slot.area<0) return B_OK;
	const status_t result=delete_area(slot.area);
	if(result==B_OK) slot={-1,nullptr,0,0,0,0,0,0};
	return result;
}
Slot* find(Session& session,uint64_t handle)
{
	if(!handle) return nullptr;
	for(auto& slot:session.slots)
		if(slot.area>=0 && slot.handle==handle) return &slot;
	return nullptr;
}
uint64_t nextClient(Session& session)
{
	if(session.nextRequest==UINT32_MAX) return 0;
	return (uint64_t(session.ownerSerial)<<32)|++session.nextRequest;
}

status_t allocate(Session& session,n150_render_command& command)
{
	const auto& desc=command.blt;
	if(command.source || command.destination || command.size!=N150_RENDER_SURFACE_BYTES
		|| command.offset || command.capabilities || command.backendState || command.reserved
		|| !n150_render_valid_surface_desc(desc) || session.nextHandle==UINT32_MAX)
		return B_BAD_VALUE;
	for(auto& slot:session.slots) {
		if(slot.area>=0) continue;
		void* cpu=nullptr;
		const area_id area=create_area("n150 render surface",&cpu,B_ANY_KERNEL_ADDRESS,
			N150_RENDER_SURFACE_BYTES,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
		if(area<0) return area;
		if(!cpu) { delete_area(area); return B_BAD_DATA; }
		memset(cpu,0,N150_RENDER_SURFACE_BYTES);
		const uint64_t handle=(uint64_t(session.ownerSerial)<<32)|++session.nextHandle;
		slot={area,cpu,N150_RENDER_SURFACE_BYTES,desc.width,desc.height,
			desc.destinationPitch,desc.format,handle};
		command.destination=handle;
		return B_OK;
	}
	return B_BUSY;
}

status_t execute(Session& session,n150_render_command& command)
{
	if(session.closed) return B_FILE_ERROR;
	if(command.version!=N150_RENDER_VERSION || command.reserved) return B_BAD_VALUE;
	if(command.operation==N150_RENDER_QUERY) {
		if(command.size || command.offset || command.source || command.destination
			|| command.capabilities || command.backendState || !emptyBlt(command.blt))
			return B_BAD_VALUE;
		command.capabilities=N150_RENDER_CAP_SURFACES|N150_RENDER_CAP_FILL
			|N150_RENDER_CAP_COPY|N150_RENDER_CAP_XRGB8888;
		int32_t status=0;
		const auto result=session.service->query(&command.backendState,&status);
		if (result==B_OK && command.backendState!=N150_RENDER_BACKEND_READY
			&& command.backendState!=N150_RENDER_BACKEND_NOT_STARTED)
			command.capabilities=N150_RENDER_CAP_SURFACES;
		return result;
	}
	if(command.operation==N150_RENDER_ALLOC) return allocate(session,command);
	if(command.operation==N150_RENDER_FREE) {
		if(command.source || command.size || command.offset || command.capabilities
			|| command.backendState || !emptyBlt(command.blt))
			return B_BAD_VALUE;
		Slot* slot=find(session,command.destination);
		return slot ? release(*slot) : B_ENTRY_NOT_FOUND;
	}
	if(command.operation==N150_RENDER_WRITE || command.operation==N150_RENDER_READ) {
		if(command.source || !command.destination || !command.size
			|| command.size>N150_RENDER_CHUNK || command.capabilities
			|| command.backendState || !emptyBlt(command.blt))
			return B_BAD_VALUE;
		Slot* slot=find(session,command.destination);
		if(!slot) return B_ENTRY_NOT_FOUND;
		if(command.offset>slot->bytes || command.size>slot->bytes-command.offset)
			return B_BAD_VALUE;
		auto* data=static_cast<uint8_t*>(slot->cpu)+command.offset;
		if(command.operation==N150_RENDER_WRITE) memcpy(data,command.data,command.size);
		else { memset(command.data,0,sizeof(command.data)); memcpy(command.data,data,command.size); }
		return B_OK;
	}
	if(command.operation!=N150_RENDER_FILL && command.operation!=N150_RENDER_COPY)
		return B_NOT_SUPPORTED;
	n150_copy::BltRequest request{};
	memcpy(&request,&command.blt,sizeof(request));
	if(command.size || command.offset || command.capabilities || command.backendState
		|| !n150_copy::validBltRequest(request))
		return B_BAD_VALUE;
	Slot* destination=find(session,command.destination);
	if(!destination) return B_ENTRY_NOT_FOUND;
	if(request.format!=uint32_t(n150_copy::BltFormat::XRGB8888)
		|| request.destinationPitch!=destination->pitch
		|| !n150_render_rect_fits(request.destinationOffset,request.destinationPitch,
			request.width,request.height,destination->width,destination->height))
		return B_BAD_VALUE;
	Slot* source=nullptr;
	if(command.operation==N150_RENDER_FILL) {
		if(command.source || request.operation!=uint32_t(n150_copy::BltOperation::Fill))
			return B_BAD_VALUE;
	} else {
		if(!command.source || command.source==command.destination
			|| request.operation!=uint32_t(n150_copy::BltOperation::Copy))
			return B_BAD_VALUE;
		source=find(session,command.source);
		if(!source || source==destination || source->cpu==destination->cpu)
			return B_ENTRY_NOT_FOUND;
		if(request.sourcePitch!=source->pitch
			|| !n150_render_rect_fits(request.sourceOffset,request.sourcePitch,
				request.width,request.height,source->width,source->height))
			return B_BAD_VALUE;
	}
	const uint64_t client=nextClient(session);
	if(!client) return B_BUSY;
	return session.service->execute(client,&command.blt,
		source ? source->cpu : nullptr,destination->cpu);
}

status_t openRender(const char*,uint32 flags,void** out)
{
	if(!out || (flags&O_ACCMODE)!=O_RDWR) return B_NOT_ALLOWED;
	if(atomic_add(&sOpens,1)>=int32(kMaxOpens)) {
		atomic_add(&sOpens,-1); return B_BUSY;
	}
	auto* session=static_cast<Session*>(calloc(1,sizeof(Session)));
	if(!session) { atomic_add(&sOpens,-1); return B_NO_MEMORY; }
	uint32_t old=__atomic_load_n(&sSerial,__ATOMIC_RELAXED);
	while(old!=UINT32_MAX && !__atomic_compare_exchange_n(&sSerial,&old,old+1,false,
		__ATOMIC_RELAXED,__ATOMIC_RELAXED)) {}
	if(old==UINT32_MAX) { free(session); atomic_add(&sOpens,-1); return B_BUSY; }
	n150_render_service_info* service=nullptr;
	const status_t loaded=get_module(RENKU_N150_RENDER_SERVICE,
		reinterpret_cast<module_info**>(&service));
	if(loaded!=B_OK || !service || !service->execute || !service->query) {
		if(loaded==B_OK) put_module(RENKU_N150_RENDER_SERVICE);
		free(session); atomic_add(&sOpens,-1);
		return loaded==B_OK ? B_NOT_SUPPORTED : loaded;
	}
	if (service->reference && service->reference(true)!=B_OK) {
		put_module(RENKU_N150_RENDER_SERVICE);
		free(session); atomic_add(&sOpens,-1);
		return B_BUSY;
	}
	session->ownerSerial=old+1;
	session->team=team_get_current_team_id();
	session->service=service;
	for(auto& slot:session->slots) slot.area=-1;
	mutex_init(&session->lock,"n150 render session");
	*out=session;
	return B_OK;
}

status_t renderControl(void* cookie,uint32 operation,void* user,size_t size)
{
	auto& session=*static_cast<Session*>(cookie);
	if(operation!=N150_RENDER_CONTROL) return B_NOT_SUPPORTED;
	if(size!=sizeof(n150_render_command)) return B_BAD_VALUE;
	if(session.team!=team_get_current_team_id()) return B_NOT_ALLOWED;
	auto* command=static_cast<n150_render_command*>(malloc(sizeof(n150_render_command)));
	if(!command) return B_NO_MEMORY;
	status_t result=user_memcpy(command,user,sizeof(*command));
	if(result==B_OK) {
		mutex_lock(&session.lock);
		result=execute(session,*command);
		if(result==B_OK && (command->operation==N150_RENDER_QUERY
			|| command->operation==N150_RENDER_ALLOC || command->operation==N150_RENDER_READ)) {
			result=user_memcpy(user,command,sizeof(*command));
			if(result!=B_OK && command->operation==N150_RENDER_ALLOC) {
				Slot* slot=find(session,command->destination);
				if(slot) release(*slot);
			}
		}
		mutex_unlock(&session.lock);
	}
	free(command);
	return result;
}

status_t closeRender(void* cookie)
{
	auto& session=*static_cast<Session*>(cookie);
	if(session.team!=team_get_current_team_id()) return B_NOT_ALLOWED;
	mutex_lock(&session.lock);
	session.closed=true;
	mutex_unlock(&session.lock);
	return B_OK;
}
status_t freeRender(void* cookie)
{
	auto* session=static_cast<Session*>(cookie);
	if(session->team!=team_get_current_team_id()) return B_NOT_ALLOWED;
	mutex_lock(&session->lock);
	bool released=true;
	for(auto& slot:session->slots) released=(release(slot)==B_OK) && released;
	mutex_unlock(&session->lock);
	if(!released) return B_BUSY;
	const auto result=session->service->reference ? session->service->reference(false):B_OK;
	put_module(RENKU_N150_RENDER_SERVICE);
	mutex_destroy(&session->lock);
	free(session);
	atomic_add(&sOpens,-1);
	return result;
}

status_t unsupportedRead(void*,off_t,void*,size_t* size) { *size=0; return B_NOT_SUPPORTED; }
status_t unsupportedWrite(void*,off_t,const void*,size_t* size) { *size=0; return B_NOT_SUPPORTED; }
device_hooks sHooks={openRender,closeRender,freeRender,renderControl,unsupportedRead,unsupportedWrite,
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
