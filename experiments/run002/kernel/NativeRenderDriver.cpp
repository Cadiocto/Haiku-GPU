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
#include "RenderMediaAbi.h"
#include "RenderMediaSession.h"
#include "RcsRenderVertex.h"
#include "NativeRenderService.h"
#include "CopyPacket.h"
#ifdef N150_DESKTOP_RCS
#include "NativeRcsFile.h"
#endif

namespace {
constexpr char kName[]="misc/n150_render";
constexpr unsigned kSlots=4,kMaxOpens=8;
int32 sOpens=0;
#ifndef N150_DESKTOP_SESSION
uint32_t sSerial=0;
#endif

struct Slot {
	area_id area;
	void* cpu;
	uint32_t bytes,width,height,pitch,format;
	uint64_t handle;
	uint64_t writeSerial;
};
struct Session {
	mutex lock;
	bool closed;
#ifdef N150_DESKTOP_SESSION
	bool frameFailed,delegated;
	Session* retiredNext;
#ifdef N150_DESKTOP_RCS
	n150_copy::NativeRcsFile* rcs;
#endif
#endif
	uint32_t ownerSerial,nextHandle,nextRequest;
	team_id team;
	n150_render_service_info* service;
	n150_media::MediaSession* media;
#ifdef N150_DESKTOP_LIVE_PORTS
	n150_live_media_info* port;
	const n150_media::MediaFileProvider* file() const
	{
		return port && port->info.name && !strcmp(port->info.name,RENKU_N150_MEDIA_PORT)
			&& port->version==1 && port->size==sizeof(*port) && port->parent==service
			? port->file:nullptr;
	}
#endif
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
	if(result==B_OK) slot={-1,nullptr,0,0,0,0,0,0,0};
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
			desc.destinationPitch,desc.format,handle,0};
		command.destination=handle;
		return B_OK;
	}
	return B_BUSY;
}

status_t executeBatch(Session& session,const n150_render_command& command)
{
	if (!session.service->executeBatch) return B_NOT_SUPPORTED;
	if (command.version!=N150_RENDER_BATCH_VERSION || command.offset || command.reserved
		|| command.size!=sizeof(n150_render_batch) || command.capabilities
		|| command.backendState || !emptyBlt(command.blt)
		|| command.source==command.destination) return B_BAD_VALUE;
	Slot* dest=find(session,command.destination);
	Slot* src=find(session,command.source);
	if (!dest || (command.source && !src)) return B_ENTRY_NOT_FOUND;
	if (src && dest->cpu==src->cpu) return B_BAD_VALUE;
	// Scratch on the heap. This function runs inside the session lock.
	auto* batch=static_cast<n150_render_batch*>(malloc(sizeof(n150_render_batch)));
	if (!batch) return B_NO_MEMORY;
	const auto finish=[&](status_t rc) { free(batch); return rc; };
	memcpy(batch,command.data,sizeof(*batch));
	if (batch->count<2 || batch->count>N150_RENDER_MAX_BATCH) return finish(B_BAD_VALUE);
	bool copy=false;
	for (unsigned i=0;i<N150_RENDER_MAX_BATCH;++i) {
		const auto& b=batch->jobs[i];
		if (i>=batch->count) {
			if (!emptyBlt(b)) return finish(B_BAD_VALUE);
			continue;
		}
		if (b.destinationPitch!=dest->pitch || !n150_render_rect_fits(b.destinationOffset,
			b.destinationPitch,b.width,b.height,dest->width,dest->height))
			return finish(B_BAD_VALUE);
		if (b.operation==N150_RENDER_BLT_COPY) {
			copy=true;
			if (!src || b.sourcePitch!=src->pitch || !n150_render_rect_fits(b.sourceOffset,
				b.sourcePitch,b.width,b.height,src->width,src->height))
				return finish(B_BAD_VALUE);
		}
	}
	if (copy!=(src!=nullptr)) return finish(B_BAD_VALUE);
	// The service validates every packet including disjointness before ownership.
	const uint64_t client=nextClient(session);
	if (!client) return finish(B_BUSY);
	if(dest->writeSerial<UINT64_MAX) ++dest->writeSerial;
	return finish(session.service->executeBatch(client,batch,src ? src->cpu : nullptr,dest->cpu));
}

status_t execute(Session& session,n150_render_command& command)
{
	if(session.closed) return B_FILE_ERROR;
	if(command.operation==N150_RENDER_BATCH) return executeBatch(session,command);
	if(command.version!=N150_RENDER_VERSION || command.reserved) return B_BAD_VALUE;
	if(command.operation==N150_RENDER_QUERY) {
		if(command.size || command.offset || command.source || command.destination
			|| command.capabilities || command.backendState || !emptyBlt(command.blt))
			return B_BAD_VALUE;
		command.capabilities=N150_RENDER_CAP_SURFACES|N150_RENDER_CAP_FILL
			|N150_RENDER_CAP_COPY|N150_RENDER_CAP_XRGB8888;
		if (session.service->executeBatch) command.capabilities|=N150_RENDER_CAP_BATCH;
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
		if(command.operation==N150_RENDER_WRITE) {
			if(slot->writeSerial<UINT64_MAX) ++slot->writeSerial;
			memcpy(data,command.data,command.size);
		} else { memset(command.data,0,sizeof(command.data)); memcpy(command.data,data,command.size); }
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
	// Invalidate snapshots before even a potentially failed BLT.
	if(destination->writeSerial<UINT64_MAX) ++destination->writeSerial;
	return session.service->execute(client,&command.blt,
		source ? source->cpu : nullptr,destination->cpu);
}

#ifdef N150_DESKTOP_SESSION
// devfs_free_cookie consumes the cookie even when Free reports B_BUSY.
// A retained file still counts against kMaxOpens. While the device remains
// published LegacyDevice keeps the driver resident across the last close.
Session* sRetired=nullptr;
void retainFile(Session* session)
{
	auto* first=__atomic_load_n(&sRetired,__ATOMIC_RELAXED);
	do {
		session->retiredNext=first;
	} while (!__atomic_compare_exchange_n(&sRetired,&first,session,false,
		__ATOMIC_RELEASE,__ATOMIC_RELAXED));
}
void drainFiles();
#endif

status_t openRender(const char*,uint32 flags,void** out)
{
	if(!out || (flags&O_ACCMODE)!=O_RDWR) return B_NOT_ALLOWED;
#ifdef N150_DESKTOP_SESSION
	drainFiles();
#endif
	if(atomic_add(&sOpens,1)>=int32(kMaxOpens)) {
		atomic_add(&sOpens,-1); return B_BUSY;
	}
	auto* session=static_cast<Session*>(calloc(1,sizeof(Session)));
	if(!session) { atomic_add(&sOpens,-1); return B_NO_MEMORY; }
#ifndef N150_DESKTOP_SESSION
	uint32_t old=__atomic_load_n(&sSerial,__ATOMIC_RELAXED);
	while(old!=UINT32_MAX && !__atomic_compare_exchange_n(&sSerial,&old,old+1,false,
		__ATOMIC_RELAXED,__ATOMIC_RELAXED)) {}
	if(old==UINT32_MAX) { free(session); atomic_add(&sOpens,-1); return B_BUSY; }
#endif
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
#ifdef N150_DESKTOP_SESSION
	const status_t bound=service->client ? service->client(true,&session->ownerSerial,&session->delegated):B_NOT_ALLOWED;
	if (bound!=B_OK) {
		if (service->reference) service->reference(false);
		put_module(RENKU_N150_RENDER_SERVICE);
		free(session); atomic_add(&sOpens,-1);
		return bound;
	}
#else
	session->ownerSerial=old+1;
#endif
	session->team=team_get_current_team_id();
	session->service=service;
#ifdef N150_DESKTOP_LIVE_PORTS
	// Keep an independent reference for the whole fd lifetime. A missing
	// or unrelated service cannot promote an Iris client to a video client.
	if (session->delegated && __atomic_load_n(&service->allowVideoClient,__ATOMIC_ACQUIRE)) {
		module_info* raw=nullptr;
		if (get_module(RENKU_N150_MEDIA_PORT,&raw)==B_OK) {
			session->port=reinterpret_cast<n150_live_media_info*>(raw);
			if (!raw) put_module(RENKU_N150_MEDIA_PORT);
		}
	}
#endif
	for(auto& slot:session->slots) slot.area=-1;
	mutex_init(&session->lock,"n150 render session");
	*out=session;
	return B_OK;
}

// Discovery must not start an engine, allocate DMA, or consume a client id.
// READY only describes the copy backend. A nonzero reply requires a
// separate qualified video owner, for this exact delegated file and epoch.
status_t mediaQuery(Session& session,void* user,size_t size)
{
	if(session.team!=team_get_current_team_id()) return B_NOT_ALLOWED;
	renku_n150_media_caps request{};
	if(size!=sizeof(request)) return B_BAD_VALUE;
	status_t result=user_memcpy(&request,user,sizeof(request));
	if(result!=B_OK) return result;
	renku_n150_media_caps reply{};
	reply.version=RENKU_N150_MEDIA_VERSION;
	reply.size=sizeof(reply);
	if(memcmp(&request,&reply,sizeof(reply))!=0) return B_BAD_VALUE;
	mutex_lock(&session.lock);
	uint32_t state=0;
	int32_t nativeStatus=0;
#ifdef N150_DESKTOP_SESSION
	if (session.delegated) {
		// Discovery cannot promote BCS readiness into a codec capability.
		const auto epoch=!session.closed && session.service->clientAccess
			? session.service->clientAccess(session.ownerSerial,true):0;
		result=session.closed ? status_t(B_FILE_ERROR):epoch ? B_OK:B_NOT_ALLOWED;
#ifdef N150_DESKTOP_MEDIA_FILE
		if (result==B_OK) result=n150_media::MediaSession::discover(session.media,
			session.service,session.ownerSerial,epoch,reply
#ifdef N150_DESKTOP_LIVE_PORTS
			,session.file()
#endif
			);
#endif
		if (result==B_OK) result=user_memcpy(user,&reply,sizeof(reply));
		mutex_unlock(&session.lock);
		return result;
	}
#endif
	result=session.closed ? B_FILE_ERROR : session.service->query(&state,&nativeStatus);
	if(result==B_OK) {
		if(state==N150_RENDER_BACKEND_NOT_STARTED
			|| (state==N150_RENDER_BACKEND_READY && nativeStatus==B_OK))
			result=user_memcpy(user,&reply,sizeof(reply));
		else
			result=nativeStatus<0 ? nativeStatus : B_NOT_ALLOWED;
	}
	mutex_unlock(&session.lock);
	return result;
}

#ifdef N150_DESKTOP_SESSION
static bool userRange(uint64_t at,uint64_t length)
{
	constexpr uint64_t limit=UINT64_C(1)<<47;
	return at>=4096 && at<limit && length<=limit-at;
}
static bool separate(uint64_t a,size_t n,uint64_t b,size_t m)
{
	return a<b ? n<=b-a : m<=a-b;
}
status_t frameControl(Session& session,void* user,size_t size)
{
	if (session.team!=team_get_current_team_id()) return B_NOT_ALLOWED;
	mutex_lock(&session.lock);
	const auto finish=[&](status_t rc) {
		if (rc!=B_OK) session.frameFailed=true;
		mutex_unlock(&session.lock);
		return rc;
	};
	if (session.closed || session.frameFailed || !session.service->frame) return finish(B_NOT_ALLOWED);
	const auto at=uintptr_t(user);
	if (size!=sizeof(n150_frame_command) || !userRange(at,size)) return finish(B_BAD_VALUE);
	n150_frame_command q{};
	auto rc=user_memcpy(&q,user,size);
	if (rc!=B_OK) return finish(rc);
	if (q.operation==N150_FRAME_EXEC || q.operation==N150_FRAME_REGIONS) {
		constexpr size_t bytes=N150_FRAME_BYTES;
		if (!userRange(q.input,bytes) || !userRange(q.output,bytes)
			|| !separate(q.input,bytes,q.output,bytes)
			|| !separate(q.input,bytes,at,size) || !separate(q.output,bytes,at,size))
			return finish(B_BAD_VALUE);
	}
	rc=session.service->frame(session.ownerSerial,q);
	if (rc==B_OK) rc=user_memcpy(user,&q,size);
	return finish(rc);
}
#endif
status_t renderControl(void* cookie,uint32 operation,void* user,size_t size)
{
	auto& session=*static_cast<Session*>(cookie);
#ifdef N150_DESKTOP_SESSION
#ifdef N150_DESKTOP_RCS
	if (n150_copy::NativeRcsFile::handles(operation)) {
		if (session.team!=team_get_current_team_id()) return B_NOT_ALLOWED;
		mutex_lock(&session.lock);
		const auto rc=session.closed ? B_FILE_ERROR :
			(!session.service->clientAccess || !session.service->clientAccess(session.ownerSerial,false))
				? B_NOT_ALLOWED :
			n150_copy::NativeRcsFile::control(session.rcs,session.service->rcs,
				session.team,session.ownerSerial,operation,user,size);
		mutex_unlock(&session.lock);
		return rc;
	}
#endif
	// An external file cannot operate the desktop or submit BCS work.
	if (session.delegated && operation!=RENKU_N150_MEDIA_QUERY
		&& operation!=RENKU_N150_MEDIA_VLD) return B_NOT_ALLOWED;
	if (session.delegated && operation==RENKU_N150_MEDIA_QUERY) {
		if (session.team!=team_get_current_team_id() || !session.service->clientAccess
			|| !session.service->clientAccess(session.ownerSerial,true)) return B_NOT_ALLOWED;
	}
	if (operation==N150_FRAME_CONTROL) return frameControl(session,user,size);
#endif
	if(operation==RENKU_N150_MEDIA_QUERY) return mediaQuery(session,user,size);
	if(operation==RENKU_N150_MEDIA_VLD) {
		if(session.team!=team_get_current_team_id()) return B_NOT_ALLOWED;
		mutex_lock(&session.lock);
		uint64_t epoch=0;
#ifdef N150_DESKTOP_SESSION
		if (!session.closed && session.delegated) {
			if (!session.service->clientAccess
				|| !(epoch=session.service->clientAccess(session.ownerSerial,true))) {
				mutex_unlock(&session.lock);
				return B_NOT_ALLOWED;
			}
		}
#endif
		const auto rc=session.closed ? B_FILE_ERROR :
			n150_media::MediaSession::control(session.media,session.service,
				session.ownerSerial,user,size,epoch
#ifdef N150_DESKTOP_LIVE_PORTS
				,session.file()
#endif
				);
		mutex_unlock(&session.lock);
		return rc;
	}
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
#ifndef N150_DESKTOP_SESSION
	if(session.team!=team_get_current_team_id()) return B_NOT_ALLOWED;
#endif
	mutex_lock(&session.lock);
	session.closed=true;
	mutex_unlock(&session.lock);
	return B_OK;
}
status_t retireFile(Session*& session)
{
#ifndef N150_DESKTOP_SESSION
	if(session->team!=team_get_current_team_id()) return B_NOT_ALLOWED;
#endif
	// Final VFS reclamation can run in a different team. It cannot
	// issue work, read results or transfer the original client's binding.
	mutex_lock(&session->lock);
	session->closed=true;
#ifdef N150_DESKTOP_RCS
	if (n150_copy::NativeRcsFile::release(session->rcs)!=B_OK) {
		mutex_unlock(&session->lock);
		return B_BUSY;
	}
#endif
	auto mediaResult=n150_media::MediaSession::release(session->media);
	bool released=!session->media;
	for(auto& slot:session->slots) released=(release(slot)==B_OK) && released;
	mutex_unlock(&session->lock);
	if(!released) return B_BUSY;
#ifdef N150_DESKTOP_SESSION
	if (session->service->client(false,&session->ownerSerial,&session->delegated)!=B_OK) return B_BUSY;
#endif
#ifdef N150_DESKTOP_LIVE_PORTS
	if (session->port) {
		session->port=nullptr;
		const auto rc=put_module(RENKU_N150_MEDIA_PORT);
		if (mediaResult==B_OK) mediaResult=rc;
	}
#endif
	const auto result=session->service->reference ? session->service->reference(false):B_OK;
	const auto unloaded=put_module(RENKU_N150_RENDER_SERVICE);
	mutex_destroy(&session->lock);
	free(session);
	session=nullptr; // put_module consumed its reference even on error.
	atomic_add(&sOpens,-1);
	return mediaResult!=B_OK ? mediaResult : result!=B_OK ? result:unloaded;
}
#ifdef N150_DESKTOP_SESSION
void drainFiles()
{
	// Detach a bounded list. Another opener cannot take the same file.
	// Only retry outstanding release steps, once per detached file.
	auto* list=__atomic_exchange_n(&sRetired,static_cast<Session*>(nullptr),__ATOMIC_ACQUIRE);
	while (list) {
		auto* file=list;
		list=file->retiredNext;
		retireFile(file);
		if (file) retainFile(file);
	}
}
#endif
status_t freeRender(void* cookie)
{
	auto* file=static_cast<Session*>(cookie);
	auto rc=retireFile(file);
#ifdef N150_DESKTOP_SESSION
	// Never rely on a second Free from devfs. A single immediate retry
	// handles a transient return. An unproved STOP keeps the pins and
	// the service binding. No descriptor exposes a retained session.
	if (file) rc=retireFile(file);
	if (file) retainFile(file);
#endif
	return rc;
}

status_t unsupportedRead(void*,off_t,void*,size_t* size) { *size=0; return B_NOT_SUPPORTED; }
status_t unsupportedWrite(void*,off_t,const void*,size_t* size) { *size=0; return B_NOT_SUPPORTED; }
device_hooks sHooks={openRender,closeRender,freeRender,renderControl,unsupportedRead,unsupportedWrite,
	nullptr,nullptr,nullptr,nullptr};
}
uint64_t n150_render_vertex_serial(void* cookie,uint64_t handle)
{
	if(!cookie) return 0;
	auto& session=*static_cast<Session*>(cookie);
	if(session.team!=team_get_current_team_id()) return 0;
	mutex_lock(&session.lock);
	const auto* slot=session.closed ? nullptr : find(session,handle);
	const uint64_t serial=slot && slot->writeSerial!=UINT64_MAX ? slot->writeSerial:0;
	mutex_unlock(&session.lock);
	return serial;
}

bool n150_render_copy_vertex(void* cookie,uint64_t handle,uint64_t serial,
	uint32_t offset,uint32_t (&words)[12])
{
	if(!cookie || !serial || serial==UINT64_MAX || (offset&3)) return false;
	auto& session=*static_cast<Session*>(cookie);
	if(session.team!=team_get_current_team_id()) return false;
	mutex_lock(&session.lock);
	const auto* slot=session.closed ? nullptr : find(session,handle);
	const bool valid=slot && slot->writeSerial==serial && offset<=slot->bytes
		&& sizeof(words)<=slot->bytes-offset;
	if(valid) memcpy(words,static_cast<const uint8_t*>(slot->cpu)+offset,sizeof(words));
	mutex_unlock(&session.lock);
	return valid;
}

extern "C" {
int32 api_version=B_CUR_DRIVER_API_VERSION;
status_t init_hardware() { return B_OK; }
status_t init_driver() { return B_OK; }
void uninit_driver()
{
#ifdef N150_DESKTOP_SESSION
	drainFiles();
#ifdef __HAIKU__
	if (__atomic_load_n(&sRetired,__ATOMIC_ACQUIRE))
		dprintf("n150_render: final drain incomplete, device resources retained\n");
#endif
#endif
}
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
