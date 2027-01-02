// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <kernel.h>
#include <lock.h>
#include <stdlib.h>
#include <string.h>
#include <new>
#include <util/kernel_cpp.h>
#include "NativeRenderService.h"
#include "RenderTransaction.h"
#include "CandidateBootProfile.h"

#ifdef N150_JOINED_LIVE
#include "LiveRender.h"
#endif
#ifdef N150_DESKTOP_SESSION
#include <team.h>
#include "NativeEarlyStop.h"
#ifdef __HAIKU__
#include "CandidateBootExercise.h"
#endif
#if defined(__HAIKU__) && defined(N150_DESKTOP_LIVE_PORTS)
#include <boot_item.h>
#endif
#include "NativePeerSession.h"
#if defined(N150_DESKTOP_IRIS_PORT) || defined(N150_DESKTOP_MEDIA_FILE)
#include "NativeAuthorityPath.h"
#ifdef N150_DESKTOP_LIVE_PORTS
#include "NativeBoardAuthorities.h"
#include "NativeLiveQualification.h"
#ifdef __HAIKU__
#include <image.h>
#include <sys/stat.h>
#include <vfs.h>
#endif
#endif
#endif
#ifdef N150_DESKTOP_MEDIA_FILE
#include "NativeMediaAuthority.h"
#include "NativeMediaDesktop.h"
#endif
#ifdef N150_DESKTOP_IRIS
#include "NativeRcsProvider.h"
#include "NativeRcsIrisPeer.h"
#ifdef N150_DESKTOP_IRIS_PORT
#include <dpc.h>
#include "NativeIrisControl.h"
#endif
#endif
#include <Drivers.h>
#ifdef N150_JOINED_LIVE
#error "desktop and diagnostic boot owners cannot coexist"
#endif
#endif
using namespace n150_copy;
#ifdef N150_DESKTOP_LIVE_PORTS
// Internal arena budget only. These flags never grant an fd or an engine.
unsigned gN150MeasuredPools=0;
#endif
namespace {
mutex sLock;
TransitionClock sClock;
RenderOutput sOutput;
CandidateEngineOwner* sOwner=nullptr;
bool sAttempted=false,sQuarantined=false;
// Failure records are supplemental observations, never grants or completion.
// A missing boot ID is explicit; publisher/epoch fields are the existing IDs,
// with zero meaning that a corresponding handle has not been published.
#if defined(N150_DESKTOP_SESSION)
void traceStart(const char* origin,const char* step,status_t rc,
	uint64_t publisher=0,uint64_t epoch=0,int job=-1,int pixels=-1)
{
#ifdef __HAIKU__
	n150_session_tag prefix;
	const char* sid=n150_session_prefix(prefix) ? prefix+sizeof("n150_sid=")-1:"unavailable";
	dprintf("N150_BCS_FAILED origin=%s step=%s rc=%ld sid=%.32s publisher=%llu epoch=%llu job=%d pixels_ok=%d\n",
		origin,step,long(rc),sid,(unsigned long long)publisher,(unsigned long long)epoch,job,pixels);
#else
	(void)origin; (void)step; (void)rc; (void)publisher; (void)epoch; (void)job; (void)pixels;
#endif
}
#endif
#ifndef N150_JOINED_LIVE
n150_candidate_boot_profile* sProvider=nullptr;
bool sProfileMissing=false;
void dropProfile()
{
	// A failed put consumes this reference. Preserve the first failure
	// separately and do not permit another acquisition on this epoch.
	const auto put=put_module(RENKU_N150_BOOT_PROFILE);
	if (put!=B_OK) {
#ifdef N150_DESKTOP_SESSION
		traceStart("owner_cleanup","profile_put",put);
#endif
		sQuarantined=true;
	}
}
#endif
status_t sLastStatus=B_NOT_ALLOWED;
unsigned sReferences=0;
bool sFinished=false;

#ifndef N150_JOINED_LIVE
status_t ensureOwner()
{
	if (sQuarantined) return B_BUSY;
	if (sFinished) return sLastStatus==B_OK ? B_NOT_ALLOWED:sLastStatus;
	if (sOwner) return B_OK;
	if (sAttempted) return sLastStatus;
	sAttempted=true;
	n150_candidate_boot_profile* provider=nullptr;
	status_t result=get_module(RENKU_N150_BOOT_PROFILE,
		reinterpret_cast<module_info**>(&provider));
	if (result!=B_OK) {
		// No provider reference was obtained or profile evaluated. Only a
		// completely new set of clients can retry this discovery failure.
		sProfileMissing=result==B_ENTRY_NOT_FOUND;
#ifdef N150_DESKTOP_SESSION
		traceStart("owner","profile_get",result);
#endif
		sLastStatus=result;
		return result;
	}
	CandidateBootProfile profile{};
	result=provider && provider->qualified ? provider->qualified(profile) : B_NOT_SUPPORTED;
	if (result!=B_OK) {
#ifdef N150_DESKTOP_SESSION
		traceStart("owner","profile_qualify",result);
#endif
		dropProfile();
		sLastStatus=result;
		return result;
	}
	auto* owner=new(std::nothrow) CandidateEngineOwner(profile.vtd,profile.power,
		profile.hardware,profile.context,profile.authority,profile.translated);
	if (!owner) {
#ifdef N150_DESKTOP_SESSION
		traceStart("owner","allocate",B_NO_MEMORY);
#endif
		dropProfile();
		sLastStatus=B_NO_MEMORY;
		return sLastStatus;
	}
	const auto ownerStart=owner->start(profile.registers,profile.allowed,profile.wake);
	result=ownerStart;
	if (result==B_OK && !owner->beginRenewableSeries()) result=B_NOT_ALLOWED;
	if (result!=B_OK) {
#ifdef N150_DESKTOP_SESSION
		traceStart("owner",ownerStart==B_OK ? "series":"start",result);
#endif
		const status_t cleanup=owner->close();
#ifdef N150_DESKTOP_SESSION
		traceStart("owner_cleanup","close",cleanup);
#endif
		if (cleanup==B_OK) {
			delete owner;
			dropProfile();
		} else {
			sOwner=owner;
			sProvider=provider;
			sQuarantined=true;
		}
		sLastStatus=result;
		return result;
	}
	sOwner=owner;
	sProvider=provider; // provider reference protects the exact native contract
	sLastStatus=B_OK;
	return B_OK;
}

#endif

#ifdef N150_DESKTOP_SESSION
#ifdef N150_DESKTOP_LIVE_PORTS
LiveQualification sMeasure;
BoardRegistration* sMeasurementBoard=nullptr;
LiveRecipient sRecipient;
uint32_t sIrisRecipient=0;
LiveRecipient identifyRecipient(team_id team,const LiveRecipient* prior=nullptr)
{
#ifdef __HAIKU__
	// Bounded scratch storage under sLock. The kernel launch record is
	// independent of the runtime loader's registered primary image.
	static image_info app;
	team_info info{};
	int32 cookie=0;
	if (team<=0 || team!=team_get_current_team_id() || get_team_info(team,&info)!=B_OK
		|| info.team!=team || info.start_time<=0 || info.image_count<1 || info.image_count>512
		|| !memchr(info.args,0,sizeof(info.args))) return {};
	for (int32 i=0;i<info.image_count;++i) {
		if (get_next_image_info(team,&cookie,&app)!=B_OK) return {};
		if (app.type!=B_APP_IMAGE) continue;
		if (app.id<=0 || !app.text || app.text_size<=0 || !memchr(app.name,0,sizeof(app.name)))
			return {};
		const unsigned role=LiveRecipient::roleOf(info.args,app.name);
		if (!role) return {};
		LiveRecipient r{team,app.id,info.start_time,role};
		if (prior) return prior->same(r) ? r:LiveRecipient{};
		struct stat st{};
		if (vfs_read_stat(-1,app.name,false,&st,true)!=B_OK || !S_ISREG(st.st_mode)
			|| !(st.st_mode&0111) || st.st_dev!=app.device || st.st_ino!=app.node) return {};
		return r;
	}
#else
	(void)team; (void)prior;
#endif
	return {};
}
#endif
struct DesktopClient {
	uint32_t id,last;
	team_id team;
	uint64_t completed=0;
#ifdef __HAIKU__
	uint64_t fills=0,copies=0,regionJobs=0;
	bool reportNext=false;
#endif
	bool frames=false,delegated=false;
	uint8_t permits=0,role=0;
#ifdef N150_DESKTOP_LIVE_PORTS
	LiveRecipient recipient{};
#endif
#ifdef N150_DESKTOP_MEDIA_FILE
	n150_media::NativeMediaGrant video{};
#endif
};
enum class Phase { Cold, Starting, Published, Online, Closing, Closed, Lost };
Phase sPhase=Phase::Cold;
uint64_t sPublisher=0,sEpoch=0;
team_id sTeam=-1;
DesktopClient sClients[8]{};
uint32_t sNext=0;
n150_early_stop* sEarly=nullptr;
bool sDraining=false;
bool claimShutdown()
{
#if defined(__HAIKU__) && defined(N150_DESKTOP_LIVE_PORTS)
	size_t bytes=0;
	auto* gate=static_cast<n150_early_stop*>(get_boot_item(RENKU_EARLY_STOP_ITEM,&bytes));
	if (!gate || bytes!=sizeof(*gate)) return false;
#else
	static n150_early_stop model{1,sizeof(n150_early_stop),0};
	auto* gate=&model;
#endif
	if (!gate->claim()) return false;
	sEarly=gate;
	return true;
}
bool closing()
{
	return sDraining || (sEarly && sEarly->closing());
}
status_t stopLocked(uint64_t publisher);
struct SessionGuard {
	SessionGuard() { mutex_lock(&sLock); }
	~SessionGuard() { mutex_unlock(&sLock); }
};
#if defined(N150_DESKTOP_IRIS) && defined(N150_DESKTOP_IRIS_PORT)
// Acquire a qualified table from an external module only. There is no
// public permission ioctl and no substitution of the fixed scene for Iris.
using IrisPort=NativeRcsIrisPort<SessionGuard>;
struct DesktopIris {
	IrisPort port;
	NativeRcsIrisPeer peer;
	RcsIrisAuthority* authority=nullptr;
#ifdef N150_DESKTOP_LIVE_PORTS
	NativeIrisIssuer* issuer=nullptr;
	team_id team=0;
	bool boardHeld=false;
#endif
	const char* authorityName=nullptr;
	dpc_module_info* dpc=nullptr;
	void* queue=nullptr;
	n150_rcs_grant gate{};
	uint32_t serial=0;
	bool policyHeld=false,dpcHeld=false;
	uint8_t code[65536]{};
};
DesktopIris sIris;

#ifdef N150_DESKTOP_LIVE_PORTS
bool currentRecipient(const NativeIrisIssuer::Client& who)
{
	return sRecipient.role==LiveQualification::Render && sRecipient.team==who.team
		&& sIrisRecipient==who.serial && who.publisher==sPublisher && who.epoch==sEpoch
		&& !gKernelShutdown && !sQuarantined;
}
bool validBoard(const BoardRegistration* b)
{
	return b && b->info.name && !strcmp(b->info.name,RENKU_BOARD_QUALIFICATION)
		&& b->version==1 && b->size==sizeof(*b) && b->start && b->stageIris
		&& b->stageMedia && b->iris && b->media;
}
#endif
// Called under sLock before ensureOwner seals the Arena. A missing module
// leaves the old footprint. A present but invalid authority fails startup.
status_t reserveIris()
{
	auto& r=sIris;
	bool starting=sPhase==Phase::Starting;
#ifdef N150_DESKTOP_LIVE_PORTS
	starting=starting || (sPhase==Phase::Online && (sMeasure.ready()&LiveQualification::Render));
#endif
	if (!sPublisher || !starting || r.policyHeld || gN150RenderService.rcs)
		return B_NOT_ALLOWED;
	auto rc=acquireAuthority(RENKU_IRIS_AUTHORITY,RENKU_BOARD_IRIS,r.authorityName,r.authority);
	if (rc==B_ENTRY_NOT_FOUND) {
#ifdef __HAIKU__
		if (sPhase==Phase::Starting) dprintf("N150_IRIS authority=absent delegated=0\n");
#endif
		return B_OK;
	}
	if (rc!=B_OK) return rc;
	r.policyHeld=true;
	RcsIrisProgram program{};
	if (!r.authority || !r.authority->info.name || strcmp(r.authority->info.name,r.authorityName)
		|| r.authority->version!=1 || r.authority->size!=sizeof(*r.authority)
		|| !r.authority->reference || !r.authority->authorize
		|| !r.authority->reference(sPublisher,program)
		|| !program.bytes || program.size!=sizeof(r.code)) return B_NOT_ALLOWED;
	// Never retain an external shader pointer. The authority must already
	// have qualified all bytes. A nonzero prefix alone proves no provenance.
	const auto begin=uintptr_t(program.bytes),dest=uintptr_t(r.code);
	if (begin>UINTPTR_MAX-(program.size-1)
		|| (begin<dest ? dest-begin:begin-dest)<sizeof(r.code)) return B_BAD_DATA;
#ifdef __HAIKU__
	if (!IS_KERNEL_ADDRESS(begin) || !IS_KERNEL_ADDRESS(begin+(program.size-1))) return B_NOT_ALLOWED;
#endif
	memcpy(r.code,program.bytes,sizeof(r.code));
	if (!iris_control::matches(r.code)) return B_BAD_DATA;
#ifdef N150_DESKTOP_LIVE_PORTS
	// Only the platform image owns this kernel-only return path. Keep a
	// reference to its registration until the last callback. A legacy v1
	// provider keeps its own lifecycle, even if a board was also staged.
	if (!strcmp(r.authorityName,RENKU_BOARD_IRIS)) {
		module_info* info=nullptr;
		rc=get_module(RENKU_BOARD_QUALIFICATION,&info);
		if (rc!=B_OK) return rc;
		r.boardHeld=true;
		auto* board=reinterpret_cast<BoardRegistration*>(info);
		if (!validBoard(board) || !(r.issuer=board->iris(sPublisher))
			|| !r.issuer->owns(sPublisher,program)) return B_BAD_DATA;
	}
#endif
	size_t bytes=0;
	const auto* item=get_boot_item(RENKU_RCS_GRANT_ITEM,&bytes);
	if (!item || bytes!=sizeof(r.gate)) return B_NOT_SUPPORTED;
	memcpy(&r.gate,item,bytes);
	const auto& g=r.gate;
	if (g.version!=1 || g.size!=sizeof(g) || !g.claim || !g.holds || !g.load || !g.store
		|| !g.sync || !g.release) return B_BAD_DATA;
	rc=get_module(B_DPC_MODULE_NAME,reinterpret_cast<module_info**>(&r.dpc));
	if (rc!=B_OK) return rc;
	r.dpcHeld=true;
	if (!r.dpc || !r.dpc->new_dpc_queue || !r.dpc->delete_dpc_queue || !r.dpc->queue_dpc)
		return B_BAD_DATA;
	rc=r.dpc->new_dpc_queue(&r.queue,"n150 iris completion",B_NORMAL_PRIORITY);
	if (rc!=B_OK) return rc;
	if (!r.queue || gKernelShutdown) return B_NOT_ALLOWED;
	gN150RenderService.rcs=r.port.reserve([](unsigned us){ snooze(us); });
	if (!hasIrisPoolOwner(gN150RenderService.rcs)) return B_BAD_DATA;
#ifdef __HAIKU__
	if (sPhase==Phase::Starting) dprintf("N150_IRIS authority=ready delegated=0\n");
#endif
	return B_OK;
}

// Under sLock, only for the next available delegated file. Asking for an
// identity is not authorization. The independently pinned authority must
// recognize this publisher, team, epoch and serial and keep them live.
#ifdef N150_DESKTOP_LIVE_PORTS
void idleIris();
void abandonIris()
{
	if (!sIrisRecipient) return;
	if (sNext==UINT32_MAX || sIrisRecipient!=sNext+1 || !sIris.issuer
		|| !sIris.issuer->abandonUnpublished(*sOwner,sIris.peer,
			{sPublisher,sEpoch,sRecipient.team,sIrisRecipient})) {
		sQuarantined=true;
		return;
	}
	++sNext;
	sIrisRecipient=0;
	sRecipient={};
}
#endif
void attachIris(team_id team
#ifdef N150_DESKTOP_LIVE_PORTS
	,const LiveRecipient& app
#endif
	)
{
	auto& r=sIris;
	if (!r.policyHeld || r.serial || !r.port.reserved(gN150RenderService.rcs)
		|| !sOwner || !sEpoch || sPhase!=Phase::Online || sQuarantined || sFinished
		|| gKernelShutdown || sNext==UINT32_MAX || team<=0 || sTeam<=0 || team==sTeam) return;
	RcsIrisPeerPolicy p{};
	bool authorized=r.authority->authorize(sPublisher,team,sEpoch,sNext+1,p);
#ifdef N150_DESKTOP_LIVE_PORTS
	if (!authorized && r.issuer && (sMeasure.ready()&LiveQualification::Render)
		&& app.team==team && app.role==LiveQualification::Render && !sIrisRecipient) {
		sRecipient=app;
		sIrisRecipient=sNext+1;
		const auto rc=r.issuer->measureAndDelegate(*sOwner,r.peer,
			{sPublisher,sEpoch,team,sIrisRecipient},currentRecipient);
		if (rc==B_BUSY || sOwner->paused()) sQuarantined=true;
		authorized=rc==B_OK && !sQuarantined && identifyRecipient(team,&app).same(app)
			&& r.authority->authorize(sPublisher,team,sEpoch,sNext+1,p);
		if (!authorized) {
			if (rc==B_OK) abandonIris();
			else if (!sQuarantined) {
				sIrisRecipient=0;
				sRecipient={};
			}
		}
#ifdef __HAIKU__
		if (!authorized)
			dprintf("N150_IRIS_DECLINE gen=%llu team=%ld measure=%ld retained=%u\n",
				(unsigned long long)sEpoch,long(team),long(rc),unsigned(sQuarantined));
#endif
	}
#endif
	if (!authorized || p.team!=team || p.epoch!=sEpoch || p.serial!=sNext+1
		|| p.reference.bytes || p.reference.size) {
#ifdef N150_DESKTOP_LIVE_PORTS
		if (!sQuarantined) abandonIris();
#endif
		return;
	}
	p.reference={r.code,sizeof(r.code)};
	if (!r.peer.connect(*sOwner,p,r.gate)) {
#ifdef N150_DESKTOP_LIVE_PORTS
		abandonIris();
#endif
		return;
	}
	RcsIrisPollQueue queue{r.queue,r.dpc->queue_dpc};
#ifdef N150_DESKTOP_LIVE_PORTS
	queue.idle=idleIris;
#endif
	if (r.port.bindOwner(r.peer,queue)) {
		r.serial=p.serial;
#ifdef N150_DESKTOP_LIVE_PORTS
		r.team=team;
#endif
	} else if (!r.peer.disconnect(sEpoch,p.serial)) sQuarantined=true;
#ifdef N150_DESKTOP_LIVE_PORTS
	else abandonIris();
#endif
}

DesktopClient* lookup(uint32_t);
// sLock held. Only a published file that disappeared from the VFS
// binding table can retire. A late DPC retries once its last poll ends.
// A failed scrub or lost peer remains pinned and never calls returned().
void detachIris()
{
	auto& r=sIris;
	if (!r.serial || r.serial>sNext || lookup(r.serial)) return;
#ifdef N150_DESKTOP_LIVE_PORTS
	if (r.issuer && sOwner->paused()) return;
#endif
	r.port.unbindOwner(r.peer,sEpoch,r.serial,[&](const RcsIrisReturn& proof) {
		r.serial=0;
#ifdef N150_DESKTOP_LIVE_PORTS
		if (r.issuer) {
			const bool clean=r.issuer->returned(sPublisher,r.team,proof);
			if (sIrisRecipient) {
#ifdef __HAIKU__
				dprintf("N150_IRIS_RETURN gen=%llu team=%ld file=%lu returned=%u\n",
					(unsigned long long)proof.epoch,long(r.team),(unsigned long)proof.serial,unsigned(clean));
#endif
				if (!clean) sQuarantined=true;
				sRecipient={};
				sIrisRecipient=0;
			}
		}
		r.team=0;
#else
		(void)proof;
#endif
	});
}

// Admission is closed before dropping sLock. A callback can be waiting on
// it even if queue_dpc returned an error. Join before releasing either
// module, the trusted program or the desktop owner. Never retry a failed put.
bool releaseIris()
{
	auto& r=sIris;
	if (!r.policyHeld) return true;
	if (r.peer.retained() || !r.port.withdraw()) return false;
	if (r.queue) {
		mutex_unlock(&sLock);
		const auto rc=r.dpc->delete_dpc_queue(r.queue);
		mutex_lock(&sLock);
		if (rc!=B_OK || (r.serial && !r.port.drained(r.queue))) return false;
		r.queue=nullptr;
	}
	if (r.dpcHeld) {
		r.dpcHeld=false;
		if (put_module(B_DPC_MODULE_NAME)!=B_OK) return false;
	}
#ifdef N150_DESKTOP_LIVE_PORTS
	r.issuer=nullptr;
	if (r.boardHeld) {
		r.boardHeld=false;
		if (put_module(RENKU_BOARD_QUALIFICATION)!=B_OK) return false;
	}
#endif
	r.policyHeld=false;
	r.authority=nullptr;
	memset(r.code,0,sizeof(r.code));
	const auto* held=r.authorityName;
	r.authorityName=nullptr;
	return held && put_module(held)==B_OK;
}
#endif
bool live()
{
	if (sQuarantined || sFinished || gKernelShutdown || sLastStatus!=B_OK
		|| !sOwner || !sEpoch || !sOwner->active(sEpoch)) {
		if (sPhase==Phase::Online || sPhase==Phase::Published) {
			sPhase=Phase::Lost;
			sFinished=true;
			if (sLastStatus==B_OK) sLastStatus=B_NOT_ALLOWED;
		}
		return false;
	}
	return true;
}
bool online()
{
	return !closing() && sPhase==Phase::Online && sTeam>0 && sTeam==team_get_current_team_id() && live();
}
DesktopClient* lookup(uint32_t id)
{
	for (auto& c:sClients) if (id && c.id==id) return &c;
	return nullptr;
}
#ifdef N150_DESKTOP_LIVE_PORTS
// A refused submission also posts a DPC. If VFS close won the race,
// waiting for another open to retire the file would leave no return
// witness for the next independent test. The worker still holds sLock.
void idleIris()
{
	if (sIris.issuer && sIris.serial && !lookup(sIris.serial)
		&& sPhase==Phase::Online && live()) detachIris();
}
#endif
constexpr uint8_t kIrisRole=1,kVideoRole=2;
#ifdef N150_DESKTOP_MEDIA_FILE
#include "NativeMediaPort.inc"
#endif
bool allowedRole(team_id team,uint32_t serial,uint8_t role)
{
	if (team<=0 || team==sTeam || sTeam<=0 || sPhase!=Phase::Online || !live()) return false;
#ifdef N150_DESKTOP_IRIS
	if (role==kIrisRole) {
		const auto* p=gN150RenderService.rcs;
		return hasIrisPoolOwner(p) && p->allowClient
			&& p->allowClient(p->cookie,team,sEpoch,serial);
	}
#endif
#ifdef N150_DESKTOP_VCS
	if (role==kVideoRole && gN150RenderService.allowVideoClient)
		return gN150RenderService.allowVideoClient(team,sEpoch,serial);
#endif
	(void)serial;
	(void)role;
	return false;
}
uint64_t clientAccess(uint32_t serial,bool video)
{
	SessionGuard guard;
	auto* c=lookup(serial);
	if (closing() || !c || c->team!=team_get_current_team_id()) return 0;
	if (!c->delegated) return online() ? sEpoch:0;
	const auto role=video ? kVideoRole:kIrisRole;
	if (!(c->permits&role) || (c->role && c->role!=role)) return 0;
	if (
#ifdef N150_DESKTOP_LIVE_PORTS
		(c->recipient.role && !identifyRecipient(c->team,&c->recipient).same(c->recipient)) ||
#endif
		!allowedRole(c->team,serial,role)) {
		// Revocation is terminal for this permission on this file.
		c->permits&=~role;
		return 0;
	}
	c->role=role;
	return sEpoch;
}
status_t clientBinding(bool opening,uint32_t* serial,bool* delegated)
{
	if (!serial || !delegated) return B_BAD_VALUE;
	SessionGuard guard;
	if (!opening) {
		auto* c=lookup(*serial);
		if (!c || c->delegated!=*delegated) return B_BAD_VALUE;
		*c={};
#ifdef N150_DESKTOP_LIVE_PORTS
		detachMedia(*serial);
		if (sIris.issuer && sIris.serial==*serial && sPhase==Phase::Online && live()) detachIris();
#endif
		return B_OK;
	}
	if (closing() || *serial || *delegated || sNext==UINT32_MAX) return B_NOT_ALLOWED;
	const auto team=team_get_current_team_id();
	const bool external=team!=sTeam;
	uint8_t permits=0;
#ifdef N150_DESKTOP_LIVE_PORTS
	LiveRecipient recipient{};
	if (external && sMeasure.ready()) {
		unsigned used=0,freeSlots=0;
		for (const auto& entry:sClients) {
			if (!entry.id) ++freeSlots;
			else if (entry.delegated) ++used;
		}
		if (!freeSlots || used>=6 || sPhase!=Phase::Online || !live()) return B_BUSY;
		recipient=identifyRecipient(team);
		if (!recipient.role || !(sMeasure.ready()&recipient.role)) return B_NOT_ALLOWED;
	}
#endif
#ifdef N150_DESKTOP_MEDIA_FILE
	n150_media::NativeMediaGrant video{};
#endif
	if (!external) {
		if (!online()) return B_NOT_ALLOWED;
	} else {
#if defined(N150_DESKTOP_IRIS) && defined(N150_DESKTOP_IRIS_PORT)
		if (sIris.policyHeld && team>0 && sPhase==Phase::Online && live()) {
			detachIris();
			unsigned occupied=0,externalFiles=0;
			for (const auto& c:sClients) if (c.id) {
				++occupied;
				if (c.delegated) ++externalFiles;
			}
			if (occupied<sizeof(sClients)/sizeof(sClients[0]) && externalFiles<6) {
#ifdef N150_DESKTOP_LIVE_PORTS
				attachIris(team,recipient);
				if (sQuarantined) return B_BUSY;
#else
				attachIris(team);
#endif
			}
		}
#endif
		if (allowedRole(team,sNext+1,kIrisRole)) permits|=kIrisRole;
#if defined(N150_DESKTOP_IRIS) && defined(N150_DESKTOP_IRIS_PORT)
		else if (sIris.serial==sNext+1) {
			// A grant withdrawn at the last check has no registered fd.
			// Drop this *unpublished* binding under the same lock. Burn
			// its attempted serial so it cannot authorize another team.
			if (!sIris.port.unbindOwner(sIris.peer,sEpoch,sIris.serial)) {
				sQuarantined=true;
				return B_BUSY;
			}
			sIris.serial=0;
#ifdef N150_DESKTOP_LIVE_PORTS
			sIris.team=0;
			if (sIrisRecipient) {
				abandonIris();
				return sQuarantined ? B_BUSY:B_NOT_ALLOWED;
			}
#endif
			++sNext;
			return B_NOT_ALLOWED;
		}
#endif
#ifdef N150_DESKTOP_MEDIA_FILE
		if (gN150RenderService.allowVideoClient==allowMedia) {
#ifdef N150_DESKTOP_LIVE_PORTS
			if (recipient.role==LiveQualification::Video && !permits) delegateMedia(team,sNext+1);
#endif
			if (mediaOwner(team,sEpoch,sNext+1)
				&& video.issue(*sMedia.authority,sMedia.reference,sPublisher,team,sEpoch,sNext+1))
				permits|=kVideoRole;
		} else
#endif
		if (allowedRole(team,sNext+1,kVideoRole)) permits|=kVideoRole;
		if (!permits) {
#ifdef N150_DESKTOP_LIVE_PORTS
			if (sMedia.delegated==sNext+1) {
				++sNext;
				detachMedia(sNext);
			}
#endif
			return B_NOT_ALLOWED;
		}
		// Leave at least two bindings for app_server and its replacement.
		unsigned used=0;
		for (const auto& c:sClients) if (c.id && c.delegated) ++used;
		if (used>=6) return B_BUSY;
	}
	for (auto& c:sClients) if (!c.id) {
		*serial=++sNext;
		*delegated=external;
		c={*serial,0,team};
		c.delegated=external;
		c.permits=permits;
#ifdef N150_DESKTOP_LIVE_PORTS
		c.recipient=recipient;
#ifdef __HAIKU__
		if (sIrisRecipient && sIrisRecipient==*serial && (permits&kIrisRole))
			dprintf("N150_IRIS_FILE gen=%llu team=%ld file=%lu measure=0 issued=1\n",
				(unsigned long long)sEpoch,long(team),(unsigned long)*serial);
#endif
#endif
#ifdef N150_DESKTOP_MEDIA_FILE
		c.video=video;
#endif
		return B_OK;
	}
	return B_BUSY;
}
bool take(uint64_t request)
{
	auto* c=lookup(uint32_t(request>>32));
	if (!c || c->delegated || !online() || c->team!=sTeam || c->last==UINT32_MAX
		|| uint32_t(request)!=c->last+1) return false;
	++c->last;
	return true;
}
// sLock serializes use of the existing CPU-only input snapshot through
// the last output copy. A retained job keeps its arena, including shadow.
[[maybe_unused]] NativePeerSession sPeerSession;
#ifdef N150_DESKTOP_LIVE_PORTS
bool dropMeasurement()
{
	if (!sMeasurementBoard) return true;
	sMeasurementBoard=nullptr;
	return put_module(RENKU_BOARD_QUALIFICATION)==B_OK;
}
bool stageCurrent(unsigned engine)
{
	uint32_t pci=0,subsystem=0,revision=0;
	if (!validBoard(sMeasurementBoard) || !online() || sOwner->paused()
		|| !sOwner->renderIdentity(sEpoch,pci,subsystem,revision)) return false;
	if (engine==LiveQualification::Video)
		return stageAvcProbe(*sMeasurementBoard,sPeerSession,pci,subsystem,revision)==B_OK;
	static uint32_t pixels[1024];
	RcsParkReturn proof{};
	if (!sPeerSession.renderEvidence(*sOwner,sEpoch,proof,pixels)
		|| !sIris.peer.inherit(proof,sEpoch)) return false;
	const RenderQualification capture{pci,subsystem,revision,sEpoch,proof,proof.valid(sEpoch),
		!sOwner->paused() && sOwner->active(sEpoch),pixels};
	// Kernel-owned copy, never the application's shader or a log record.
	memset(sIris.code,0,sizeof(sIris.code));
	memcpy(sIris.code,iris_control::bytes,sizeof(iris_control::bytes));
	const bool accepted=sMeasurementBoard->stageIris(capture,sIris.code);
	memset(sIris.code,0,sizeof(sIris.code));
	memset(pixels,0,sizeof(pixels));
	return accepted;
}
bool publishMeasured(uint32_t serial,uint64_t done)
{
	if (!sMeasure.resume(sPublisher,sEpoch,serial,done)) return true;
	const unsigned mask=sMeasure.ready();
	const auto rc=validBoard(sMeasurementBoard) && online() && !sOwner->paused()
		? sMeasurementBoard->start(sPublisher):B_BAD_DATA;
	if (!dropMeasurement() || rc!=B_OK) return false;
	if ((mask&LiveQualification::Render) && (reserveIris()!=B_OK || !sIris.issuer)) return false;
	if ((mask&LiveQualification::Video) && (reserveMedia()!=B_OK || !sMedia.issuer)) return false;
#ifdef __HAIKU__
	dprintf("N150_BOARD_BIND gen=%llu client=%lu seq=%llu iris=%u profiles=%lu\n",
		(unsigned long long)sEpoch,(unsigned long)serial,(unsigned long long)done,
		unsigned(sIris.issuer!=nullptr),(unsigned long)sMedia.reference.profiles);
#endif
	return online();
}
#endif
FrameList sFrameList{};
FramePackets sValidated{};
// Called only after frameControl has proved both complete user ranges
// disjoint and packFrame has checked every coordinate. Never copy from
// user memory into the retained reference or the mapped hardware pages.
status_t transferRegions(const n150_frame_command& q,void* shadow,bool upload)
{
	constexpr size_t pitch=N150_FRAME_PITCH;
	auto* const cpu=static_cast<uint8_t*>(shadow);
	auto* const user=reinterpret_cast<uint8_t*>(upload ? q.input:q.output);
	// A single dense COPY overwrites most of the spare. The validated
	// rows advance monotonically, so zero just their complement. A failed
	// upload never stages this image. Overlapping or unordered sources
	// retain the full clear.
	const auto& first=q.rect[0];
	// An ordered opaque band is already validated as disjoint. Both
	// copies can walk in address order without reading a neighboring
	// layer. On upload zero every gap, including the first and last,
	// instead of overwriting the whole spare before copying the spans.
	bool band=q.count>1;
	for (unsigned i=0;band && i<q.count;++i) {
		const auto& r=q.rect[i];
		band=r.op==N150_FRAME_COPY && r.fromX==r.x && r.fromY==r.y
			&& r.y==first.y && r.h==first.h
			&& (!i || q.rect[i-1].x+q.rect[i-1].w<=r.x);
	}
	if (band) {
		size_t next=0;
		for (unsigned y=0;y<first.h;++y) {
			const auto row=(first.y+y)*pitch;
			for (unsigned i=0;i<q.count;++i) {
				const auto& r=q.rect[i];
				const size_t offset=row+4*r.x,bytes=4*r.w;
				if (upload && next<offset) memset(cpu+next,0,offset-next);
				const auto rc=upload ? user_memcpy(cpu+offset,user+offset,bytes)
					: user_memcpy(user+offset,cpu+offset,bytes);
				if (rc!=B_OK) return rc;
				next=offset+bytes;
			}
		}
		if (upload && next<kFrameBytes) memset(cpu+next,0,kFrameBytes-next);
		return B_OK;
	}
	const bool dense=upload && q.count==1 && first.op==N150_FRAME_COPY
		&& first.w*first.h>=kFrameBytes/8;
	size_t next=0;
	if (upload && !dense) memset(cpu,0,kFrameBytes);
	for (unsigned i=0;i<q.count;++i) {
		const auto& r=q.rect[i];
		if (upload && r.op==N150_FRAME_FILL) continue;
		size_t offset=upload ? r.fromY*pitch+4*r.fromX:r.y*pitch+4*r.x;
		// Adjacent complete rows can be transferred in one call.
		const bool contiguous=r.w==N150_FRAME_WIDTH;
		const size_t bytes=contiguous ? r.h*pitch:4*r.w;
		for (unsigned row=0;row<(contiguous ? 1:r.h);++row,offset+=pitch) {
			if (dense && next<offset) memset(cpu+next,0,offset-next);
			auto rc=upload ? user_memcpy(cpu+offset,user+offset,bytes)
				: user_memcpy(user+offset,cpu+offset,bytes);
			if (rc!=B_OK) return rc;
			next=offset+bytes;
		}
	}
	if (dense && next<kFrameBytes) memset(cpu+next,0,kFrameBytes-next);
	return B_OK;
}
status_t runFrame(uint32_t serial,n150_frame_command& q)
{
	static_assert(kFrameBytes==N150_FRAME_BYTES && kMaxBltBatch==N150_FRAME_MAX);
	SessionGuard guard;
	auto* c=lookup(serial);
	if (!c || c->delegated || !online() || c->team!=sTeam || q.version!=N150_FRAME_VERSION)
		return B_NOT_ALLOWED;
	const uint64_t client=uint64_t(serial)<<32;
	const auto source=client|UINT32_C(0xfffffffe),destination=client|UINT32_MAX;
	if (q.operation==N150_FRAME_ACQUIRE) {
		const n150_frame_command empty{};
		if (c->frames || memcmp(&q.count,&empty.count,sizeof(q)-8)) return B_BAD_VALUE;
		if (!sOwner->frameSnapshot(sEpoch) || !online()) return B_NOT_ALLOWED;
		q.client=serial;
		q.generation=sEpoch;
		q.source=source;
		q.destination=destination;
		c->frames=true;
		return B_OK;
	}
	if (q.operation==N150_FRAME_VCS_IDR || q.operation==N150_FRAME_VCS_IP
		|| q.operation==N150_FRAME_RCS_DRAW || q.operation==N150_FRAME_FINISH
		|| q.operation==N150_FRAME_HEVC_MAIN || q.operation==N150_FRAME_HEVC_MAIN10
		|| q.operation==N150_FRAME_VP9_0 || q.operation==N150_FRAME_VP9_2) {
		if (!c->frames || q.client!=serial || q.generation!=sEpoch || q.source!=source
			|| q.destination!=destination || q.completed!=c->completed || q.verified
			|| q.count || q.submitted || q.input || q.output) return B_BAD_VALUE;
		static const n150_frame_rect empty[N150_FRAME_MAX]{};
		if (memcmp(q.rect,empty,sizeof(empty))) return B_BAD_VALUE;
		if (q.operation==N150_FRAME_FINISH) {
			if (!q.completed) return B_BUSY;
			sDraining=true;
			if (sOwner->paused()) return B_BUSY;
			const auto rc=stopLocked(sPublisher);
			if (rc==B_OK) q.verified=1;
#ifdef __HAIKU__
			dprintf("N150_DESKTOP_END gen=%llu client=%lu seq=%llu status=%ld restored=%u\n",
				(unsigned long long)sEpoch,(unsigned long)serial,(unsigned long long)q.completed,
				long(rc),unsigned(rc==B_OK));
#endif
			return rc;
		}
		if (sOwner->paused()) return B_BUSY;
		if (q.operation==N150_FRAME_HEVC_MAIN || q.operation==N150_FRAME_HEVC_MAIN10
			|| q.operation==N150_FRAME_VP9_0 || q.operation==N150_FRAME_VP9_2) {
#if defined(N150_DESKTOP_LIVE_PORTS) && defined(N150_DESKTOP_VCS)
			if (!q.completed || sMeasure.file()!=serial || !(sMeasure.ready()&LiveQualification::Video))
				return B_NOT_ALLOWED;
			const uint32_t profile=q.operation==N150_FRAME_HEVC_MAIN ? RENKU_HEVC_MAIN
				:q.operation==N150_FRAME_HEVC_MAIN10 ? RENKU_HEVC_MAIN10
				:q.operation==N150_FRAME_VP9_0 ? RENKU_VP9_0:RENKU_VP9_2;
			const auto rc=measureHcp(serial,q.completed,profile);
			if (sOwner->paused() || sQuarantined || !online()) {
				sQuarantined=true;
				sLastStatus=B_BUSY;
				sPhase=Phase::Lost;
				return B_BUSY;
			}
#ifdef __HAIKU__
			c->reportNext=true;
#endif
			if (rc==B_OK) q.verified=1;
			else if (rc==B_NOT_SUPPORTED) {
				q.operation=N150_FRAME_NOT_STARTED;
#ifdef __HAIKU__
				dprintf("N150_HCP_SKIP gen=%llu client=%lu profile=%lu loaded=0 completed_before=%llu\n",
					(unsigned long long)sEpoch,(unsigned long)serial,(unsigned long)profile,
					(unsigned long long)q.completed);
#endif
			} else return rc;
			return B_OK;
#else
			return B_NOT_SUPPORTED;
#endif
		}
		// Respect exclusive reservations even before an external file
		// opens. No peer was touched, so return the exact negative echo
		// instead of invalidating the app_server BCS stream. Never issue
		// a draw that would consume Iris's initial park state.
		bool reserved=false;
#if defined(N150_DESKTOP_IRIS) && defined(N150_DESKTOP_IRIS_PORT)
		if (q.operation==N150_FRAME_RCS_DRAW) reserved=sIris.policyHeld;
#endif
#ifdef N150_DESKTOP_MEDIA_FILE
		if (q.operation==N150_FRAME_VCS_IDR || q.operation==N150_FRAME_VCS_IP)
			reserved=sMedia.module;
#endif
		if (reserved) {
			if (!online()) return B_NOT_ALLOWED;
			q.operation=N150_FRAME_NOT_STARTED;
			return B_OK;
		}
		status_t rc=B_NOT_SUPPORTED;
		bool untouched=false;
#ifdef N150_DESKTOP_LIVE_PORTS
		const unsigned engine=q.operation==N150_FRAME_RCS_DRAW ? LiveQualification::Render
			:q.operation==N150_FRAME_VCS_IP ? LiveQualification::Video:0u;
		const bool measure=sMeasure.planned(engine);
		if (measure && !sMeasure.begin(sPublisher,sEpoch,serial,c->completed,engine)) {
			q.operation=N150_FRAME_NOT_STARTED;
			return B_OK;
		}
#endif
#ifdef N150_DESKTOP_VCS
		if (q.operation==N150_FRAME_VCS_IDR || q.operation==N150_FRAME_VCS_IP) {
			rc=sPeerSession.video(*sOwner,sEpoch,serial,c->completed,q.operation==N150_FRAME_VCS_IP,untouched
#ifdef N150_DESKTOP_LIVE_PORTS
				,measure ? &sMedia.continuation:nullptr
#endif
				);
			untouched=untouched || !sPeerSession.videoTried();
		}
#endif
#ifdef N150_DESKTOP_RCS
		if (q.operation==N150_FRAME_RCS_DRAW) {
			rc=sPeerSession.draw(*sOwner,sEpoch,serial,c->completed,untouched);
			untouched=untouched || !sPeerSession.renderTried();
		}
#endif
#ifdef N150_DESKTOP_LIVE_PORTS
		if (measure) {
			const bool safe=!sOwner->paused() && (rc==B_OK || (untouched && rc==B_NOT_SUPPORTED))
				&& online();
			const bool accepted=safe && rc==B_OK && stageCurrent(engine);
			sMeasure.finish(safe,accepted);
		}
#endif
#ifdef __HAIKU__
		c->reportNext=true;
		dprintf("N150_PEER op=%lu rc=%ld paused=%u gen=%llu client=%llu completed_before=%llu\n",
			(unsigned long)q.operation,long(rc),unsigned(sOwner->paused()),(unsigned long long)sEpoch,
			(unsigned long long)serial,(unsigned long long)c->completed);
#endif
		if (sOwner->paused()) {
			sQuarantined=true;
			sLastStatus=B_BUSY;
			sPhase=Phase::Lost;
			return B_BUSY;
		}
		// This response is not a GPU success. Keep the existing BCS file
		// only before any LOAD, with no outstanding pause and a live owner.
		if (untouched && rc==B_NOT_SUPPORTED && online()) {
			q.operation=N150_FRAME_NOT_STARTED;
			return B_OK;
		}
		if (rc!=B_OK) return rc;
		if (!online()) return B_NOT_ALLOWED;
		q.verified=1;
		return B_OK;
	}
	const bool regions=q.operation==N150_FRAME_REGIONS;
	if ((!regions && q.operation!=N150_FRAME_EXEC) || !c->frames || q.client!=serial || q.generation!=sEpoch
		|| q.source!=source || q.destination!=destination || q.verified || !q.count
		|| q.count>N150_FRAME_MAX || q.completed!=c->completed || c->completed==UINT64_MAX
		|| q.submitted!=c->completed+1 || c->last==UINT32_MAX) return B_BAD_VALUE;
	auto& list=sFrameList;
	list={1,N150_FRAME_WIDTH,N150_FRAME_HEIGHT,q.count,{},regions};
	for (unsigned i=0;i<N150_FRAME_MAX;++i) {
		const auto& r=q.rect[i];
		if (i>=q.count) {
			const n150_frame_rect zero{};
			if (memcmp(&r,&zero,sizeof(r))) return B_BAD_VALUE;
		} else list.rect[i]={r.x,r.y,r.w,r.h,r.fromX,r.fromY,r.color,BltOperation(r.op)};
	}
	if (!packFrame(list,sValidated)) return B_BAD_VALUE;
	// Never queue behind a lent engine or issue a BCS operation while
	// the peer owns the Work pin. The exact negative receipt precedes
	// any transfer or accounting. A lost pin cannot be reported busy.
	if (sOwner->paused()) {
		if (!regions || !(sOwner->peerHeld(sEpoch,1) || sOwner->peerHeld(sEpoch,2)))
			return B_BUSY;
		q.operation=N150_FRAME_DEFERRED;
		q.submitted=0;
		return B_OK;
	}
	// The retained source is never used for user copy-in. CopyJob will
	// return data there only after the next job's post-STOP validation.
	void* snapshot=sOwner->frameSnapshot(sEpoch);
	void* output=sOwner->frameSnapshot(sEpoch,true);
	if (!snapshot || !output || snapshot==output) return B_NOT_ALLOWED;
	auto rc=regions ? transferRegions(q,snapshot,true)
		: user_memcpy(snapshot,reinterpret_cast<void*>(q.input),kFrameBytes);
	if (rc!=B_OK) return rc;
	if (!online()) return B_NOT_ALLOWED;
	const uint64_t ticket=client|++c->last;
	const auto result=renderTransaction(*sOwner,sClock,ticket,list,snapshot,output,
		[] { return system_time(); },[] { return gKernelShutdown; },[] { snooze(100); });
	if (result!=JobStatus::Verified) {
#ifdef __HAIKU__
		dprintf("N150_BCS_FAILED result=%u\n",unsigned(result));
#endif
		sOwner->reportRenderFailure(result);
		sQuarantined=result==JobStatus::Quarantine || result==JobStatus::PublicationUncertain
			|| result==JobStatus::CleanupPending;
		sFinished=true;
		sLastStatus=sQuarantined ? B_BUSY:B_BAD_DATA;
		return sLastStatus;
	}
	// A terminal job may have dropped the entire arena before returning.
	// Recheck ownership and the same allocation before reading any byte.
	if (!online() || sOwner->frameSnapshot(sEpoch)!=output) return B_NOT_ALLOWED;
	rc=regions ? transferRegions(q,output,false)
		: user_memcpy(reinterpret_cast<void*>(q.output),output,kFrameBytes);
	if (rc!=B_OK) return rc;
	if (!online()) return B_NOT_ALLOWED;
	q.completed=c->completed=q.submitted;
	q.verified=1;
#ifdef __HAIKU__
	// Count only post-STOP, pixel-checked jobs after successful copyout.
	// Keep the first receipt after each peer, even off the sampling boundary.
	for (unsigned i=0;i<q.count;++i) {
		if (q.rect[i].op==uint32_t(BltOperation::Fill)) ++c->fills;
		if (q.rect[i].op==uint32_t(BltOperation::Copy)) ++c->copies;
	}
	if (regions) ++c->regionJobs;
	if (c->reportNext || c->completed==1 || !(c->completed%16)) {
		dprintf("N150_BCS_WORK gen=%llu client=%llu seq=%llu fills=%llu copies=%llu regions=%llu verified=1\n",
			(unsigned long long)sEpoch,(unsigned long long)serial,(unsigned long long)c->completed,
			(unsigned long long)c->fills,(unsigned long long)c->copies,(unsigned long long)c->regionJobs);
		c->reportNext=false;
	}
#endif
#ifdef N150_DESKTOP_LIVE_PORTS
	if (!publishMeasured(serial,c->completed)
#ifdef N150_DESKTOP_VCS
		|| !resumeHcp(serial,c->completed)
#endif
	) {
		sQuarantined=true;
		sPhase=Phase::Lost;
		return B_BUSY;
	}
#endif
	return B_OK;
}
#endif

template<class Request,class Wire>
status_t run(uint64_t client,const Wire* request,
	const void* source,void* destination)
{
	if (!client || !request || !destination) return B_BAD_VALUE;
	Request blt{};
	static_assert(sizeof(blt)==sizeof(*request));
	memcpy(&blt,request,sizeof(blt));
	if (!validBltRequest(blt) || needsSource(blt)!=(source!=nullptr))
		return B_BAD_VALUE;

#ifdef N150_JOINED_LIVE
	// A user request cannot enter the publisher's exclusive boot series,
	// including the interval between a LOAD and independent readback.
	return B_NOT_ALLOWED;
#else
	mutex_lock(&sLock);
#ifdef N150_DESKTOP_SESSION
	if ((sOwner && sOwner->paused()) || !take(client)) {
		mutex_unlock(&sLock);
		return B_NOT_ALLOWED;
	}
#endif
	const auto finish=[&](status_t value) {
		if (!sFinished) sLastStatus=value;
		if (value!=B_OK) sFinished=true;
		mutex_unlock(&sLock);
		return value;
	};
	if (gKernelShutdown) return finish(B_NOT_ALLOWED);
	status_t result=ensureOwner();
	if (result!=B_OK) return finish(result);
	const auto state=sOutput.execute(blt,source,destination,[&](void* resultBits) {
		return renderTransaction(*sOwner,sClock,client,blt,source,resultBits,
			[] { return system_time(); },[] { return gKernelShutdown; },[] { snooze(100); });
	});
	if (state!=JobStatus::Verified) sOwner->reportRenderFailure(state);
	switch (state) {
		case JobStatus::Verified:
#ifdef N150_DESKTOP_SESSION
			if (!live()) return finish(B_NOT_ALLOWED);
#endif
			return finish(B_OK);
		case JobStatus::Mismatch: return finish(B_BAD_DATA);
		case JobStatus::Busy: return finish(B_BUSY);
		case JobStatus::CleanupPending:
		case JobStatus::PublicationUncertain:
		case JobStatus::Quarantine:
			sQuarantined=true;
			return finish(B_BUSY);
		default: return finish(B_NOT_ALLOWED);
	}
#endif
}

status_t execute(uint64_t client,const n150_render_blt* request,
	const void* source,void* destination)
{
	return run<BltRequest>(client,request,source,destination);
}

status_t executeBatch(uint64_t client,const n150_render_batch* request,
	const void* source,void* destination)
{
	return run<BltBatch>(client,request,source,destination);
}

status_t query(uint32_t* state,int32_t* nativeStatus)
{
	if (!state || !nativeStatus) return B_BAD_VALUE;
	mutex_lock(&sLock);
	*state=sQuarantined ? N150_RENDER_BACKEND_QUARANTINED
#ifdef N150_DESKTOP_SESSION
		: online() ? N150_RENDER_BACKEND_READY
#elif !defined(N150_JOINED_LIVE)
		: sOwner && !sFinished && !gKernelShutdown && sLastStatus==B_OK ? N150_RENDER_BACKEND_READY
#endif
		: sAttempted ? N150_RENDER_BACKEND_BLOCKED : N150_RENDER_BACKEND_NOT_STARTED;
	*nativeStatus=*state==N150_RENDER_BACKEND_READY ? B_OK
		: sLastStatus!=B_OK ? sLastStatus : sQuarantined ? B_BUSY:B_NOT_ALLOWED;
	mutex_unlock(&sLock);
	return B_OK;
}

// This provider cannot issue a second boot epoch. Do not retain a
// translated root merely because the service module is B_KEEP_LOADED.
status_t releaseOwner()
{
#ifdef N150_JOINED_LIVE
	// A client reference never owns the panel publisher's lease.
	return sQuarantined ? B_BUSY:B_OK;
#else
#ifdef N150_DESKTOP_MEDIA_FILE
#ifdef N150_DESKTOP_LIVE_PORTS
	if (!dropMeasurement()) { sQuarantined=true; return B_BUSY; }
#endif
	if (!releaseMedia()) {
		sQuarantined=sFinished=true;
		return B_BUSY;
	}
#endif
#if defined(N150_DESKTOP_SESSION) && defined(N150_DESKTOP_VCS)
	if (sOwner && sPeerSession.closeVideo(*sOwner)!=B_OK) {
		sQuarantined=sFinished=true;
		return B_BUSY;
	}
#endif
	if (sOwner && sOwner->close()!=B_OK) {
		sQuarantined=sFinished=true;
		return B_BUSY;
	}
	delete sOwner; sOwner=nullptr;
	sOutput.clearAfterRetirement();
	auto* held=sProvider;
	sProvider=nullptr;
	if (sProfileMissing && !held && !sQuarantined && !gKernelShutdown) {
		sProfileMissing=sFinished=sAttempted=false;
		sLastStatus=B_NOT_ALLOWED;
	} else if (sAttempted) sFinished=true;
	if (held && put_module(RENKU_N150_BOOT_PROFILE)!=B_OK) {
		sQuarantined=sFinished=true;
		return B_BUSY;
	}
	return B_OK;
#endif
}

#ifdef N150_DESKTOP_SESSION
// Only the locked display driver starts the owner. A successful offscreen
// canary proves activation and retirement before the first panel clone.
// Client counters start at zero and never include this private ticket.
#ifdef N150_DESKTOP_LIVE_PORTS
// sLock held. No device callbacks under Haiku's module lock. The board
// accepts either independent, already staged evidence or this session's
// two manual turns. A dormant bank grants nothing. The registration stays
// pinned from the memory plan through the last post-probe BCS receipt.
status_t bindBoard(uint64_t publisher)
{
	module_info* info=nullptr;
	auto rc=get_module(RENKU_BOARD_QUALIFICATION,&info);
	if (rc==B_ENTRY_NOT_FOUND && !info) return B_OK;
	if (rc!=B_OK) return rc;
	auto* r=reinterpret_cast<BoardRegistration*>(info);
	if (!validBoard(r)) rc=B_BAD_DATA;
	else {
		size_t bytes=0;
		const auto* render=get_boot_item(RENKU_RCS_GRANT_ITEM,&bytes);
		n150_vcs_grant gate{};
		if (render && bytes==sizeof(n150_rcs_grant) && mediaGate(gate)) {
			sMeasurementBoard=r;
			return B_OK;
		}
		rc=r->start(publisher);
	}
	return put_module(RENKU_BOARD_QUALIFICATION)==B_OK ? rc:B_BUSY;
}
#endif
status_t startDesktop(uint64_t publisher)
{
	SessionGuard guard;
	if (!publisher || sPhase!=Phase::Cold || sAttempted || gKernelShutdown) {
		traceStart("desktop","guard",B_NOT_ALLOWED,publisher);
		return B_NOT_ALLOWED;
	}
	// A desktop epoch without a kernel pre-shutdown barrier is forbidden.
	if (!claimShutdown()) {
		traceStart("desktop","shutdown_claim",B_NOT_ALLOWED,publisher);
		return B_NOT_ALLOWED;
	}
	sPhase=Phase::Starting;
	sPublisher=publisher;
	status_t rc=B_OK;
	const char* step="reserve";
	int job=-1, pixelsOK=-1;
#ifdef N150_DESKTOP_LIVE_PORTS
	step="board";
	rc=bindBoard(publisher);
#endif
#if defined(N150_DESKTOP_IRIS) && defined(N150_DESKTOP_IRIS_PORT)
	if (rc==B_OK) { step="iris_reserve"; rc=reserveIris(); }
#endif
#ifdef N150_DESKTOP_MEDIA_FILE
	if (rc==B_OK) { step="media_reserve"; rc=reserveMedia(); }
#endif
#ifdef N150_DESKTOP_LIVE_PORTS
	if (rc==B_OK && sMeasurementBoard) {
		// Respect an existing independent v1 provider. Do not mix it
		// with a new pair of measurements on this boot.
		step="measurement";
		if (sIris.policyHeld || sMedia.module) {
			if (!dropMeasurement()) rc=B_BUSY;
		} else if (sMeasure.plan(publisher,LiveQualification::Render|LiveQualification::Video))
			gN150MeasuredPools=LiveQualification::Render|LiveQualification::Video;
		else rc=B_BAD_DATA;
	}
#endif
	// Capture the original refusal separately from the public START result.
	if (rc==B_OK && closing()) { step="closing_before"; rc=B_NOT_ALLOWED; }
	if (rc==B_OK) { step="ensure_owner"; rc=ensureOwner(); }
	if (rc==B_OK && closing()) { step="closing_after"; rc=B_NOT_ALLOWED; }
	status_t detail=rc;
	if (rc==B_OK) {
		const BltRequest test{1,uint32_t(BltOperation::Fill),1,64,32,0,256,0,0,0,kBacking,0xff854cb7,0};
		static uint32_t pixels[kBacking/4];
		const auto result=sOutput.execute(test,nullptr,pixels,[&](void* target) {
			return renderTransaction(*sOwner,sClock,UINT64_MAX,test,nullptr,target,
				[] { return system_time(); },[] { return gKernelShutdown; },[] { snooze(100); });
		});
		if (result!=JobStatus::Verified) {
			sOwner->reportRenderFailure(result);
			rc=B_NOT_ALLOWED;
		}
		pixelsOK=1;
		for (auto p:pixels) if (p!=test.color) { pixelsOK=0; rc=B_BAD_DATA; }
		// Record exactly the checks already performed. Never sample live() twice.
		job=int(result);
		step=result!=JobStatus::Verified ? "fill" : !pixelsOK ? "pixels" : "closing_present";
		detail=result!=JobStatus::Verified ? B_NOT_ALLOWED:rc;
		if (rc==B_OK && !closing() && !gKernelShutdown) {
			step="present";
			sEpoch=sOwner->present(publisher);
		}
		if (!sEpoch || !live()) {
			if (sEpoch) step="live";
			rc=B_NOT_ALLOWED;
		}
	}
	if (rc!=B_OK) {
		traceStart("desktop",step,detail==B_OK ? rc:detail,publisher,sEpoch,job,pixelsOK);
		sFinished=true;
		sLastStatus=rc;
#if defined(N150_DESKTOP_IRIS) && defined(N150_DESKTOP_IRIS_PORT)
		sPhase=Phase::Closing;
		if (!releaseIris()) {
			traceStart("desktop_cleanup","iris_release",B_BUSY,publisher,sEpoch);
			sQuarantined=true;
			sPhase=Phase::Lost;
			return B_BUSY;
		}
#endif
		sPhase=Phase::Lost;
		if (sQuarantined) {
			traceStart("desktop_cleanup","already_quarantined",B_BUSY,publisher,sEpoch);
			return B_BUSY;
		}
		const auto released=releaseOwner();
		traceStart("desktop_cleanup","owner_release",released,publisher,sEpoch);
		if (released!=B_OK) return B_BUSY;
		const bool completed=sEarly->complete();
		traceStart("desktop_cleanup","early_complete",completed ? B_OK:B_BUSY,publisher,sEpoch);
		if (!completed) return B_BUSY;
		return rc;
	}
	sPhase=Phase::Published;
	return B_OK;
}
status_t cloned(uint64_t publisher)
{
	SessionGuard guard;
	const auto team=team_get_current_team_id();
	if (closing() || !publisher || publisher!=sPublisher || team<=0
		|| (sPhase!=Phase::Published && sPhase!=Phase::Online)
		|| (sTeam>0 && sTeam!=team) || !live()) return B_NOT_ALLOWED;
	sTeam=team;
	sPhase=Phase::Online;
	return B_OK;
}
// sLock serializes admission and every synchronous BCS operation. Display
// files are revocable handles, not owners. VFS may free them after stop.
// External peers must have returned their files before any DMA teardown.
status_t stopLocked(uint64_t publisher)
{
	if (!publisher || publisher!=sPublisher || !sEarly) return B_NOT_ALLOWED;
	if (sPhase==Phase::Closed && !sOwner && !sQuarantined) return B_OK;
	if (gKernelShutdown || !sOwner || sPhase==Phase::Closing || sQuarantined) return B_BUSY;
	for (const auto& c:sClients) if (c.id && c.delegated) return B_BUSY;
#ifdef N150_DESKTOP_LIVE_PORTS
	if (sIris.issuer && sIris.serial) detachIris();
	if (sIrisRecipient || sQuarantined) return B_BUSY;
#endif
#ifdef N150_DESKTOP_MEDIA_FILE
	if (sMedia.claimed || sMedia.uncertain || sQuarantined) return B_BUSY;
#endif
#if defined(N150_DESKTOP_IRIS) && defined(N150_DESKTOP_IRIS_PORT)
	// Keep the owner online for the worker and any final VFS scrub.
	// The panel publisher must drain them before its one-shot detach.
	if (sQuarantined || (sIris.policyHeld && (lookup(sIris.serial) || sIris.peer.retained()
		|| !sIris.port.withdraw()))) return B_BUSY;
#endif
	// A refused panel detach leaves the current worker able to unbind.
	// An explicit FINISH or early shutdown has already sealed admissions.
	sDraining=true;
	sPhase=Phase::Closing;
	sFinished=true;
	sTeam=-1;
#if defined(N150_DESKTOP_IRIS) && defined(N150_DESKTOP_IRIS_PORT)
	if (!releaseIris()) {
		sQuarantined=true;
		sPhase=Phase::Lost;
		return B_BUSY;
	}
#endif
	const auto rc=releaseOwner();
	if (rc!=B_OK || sOwner || sQuarantined || !sEarly->complete()) {
		sQuarantined=true;
		sPhase=Phase::Lost;
		return B_BUSY;
	}
	sPhase=Phase::Closed;
	return B_OK;
}
status_t stopDesktop(uint64_t publisher)
{
	SessionGuard guard;
	return stopLocked(publisher);
}
status_t shutdownDesktop(int32 op)
{
	SessionGuard guard;
	if (!sEarly || gKernelShutdown) return B_NOT_ALLOWED;
	sEarly->seal();
	sDraining=true;
#ifdef __HAIKU__
	if (!sQuarantined) {
		if (sPhase==Phase::Closing) return B_WOULD_BLOCK;
#ifdef N150_DESKTOP_LIVE_PORTS
		if (sIris.issuer && sIris.serial && sIris.port.scheduled()) return B_WOULD_BLOCK;
#endif
		for (const auto& c:sClients) if (c.id && c.delegated) return B_WOULD_BLOCK;
	}
#endif
	const auto rc=stopLocked(sPublisher);
#ifdef __HAIKU__
	dprintf("N150_DESKTOP_DRAIN gen=%llu reboot=%u status=%ld restored=%u\n",
		(unsigned long long)sEpoch,unsigned(op==N150_REBOOT),long(rc),
		unsigned(rc==B_OK && sEarly->safe()));
#else
	(void)op;
#endif
	return rc==B_OK && sEarly->safe() ? B_OK:B_BUSY;
}
#endif

status_t reference(bool opening)
{
	mutex_lock(&sLock);
	status_t result=B_OK;
	if (opening && sReferences==UINT32_MAX) result=B_BUSY;
	else if (opening) ++sReferences;
	else if (!sReferences) result=B_BAD_VALUE;
#ifdef N150_DESKTOP_SESSION
	else --sReferences;
#else
	else if (!--sReferences) result=releaseOwner();
#endif
	mutex_unlock(&sLock);
	return result;
}

status_t serviceOps(int32 op,...)
{
#ifdef N150_DESKTOP_SESSION
	if (op==N150_POWEROFF || op==N150_REBOOT) return shutdownDesktop(op);
#endif
	if (op==B_MODULE_INIT) {
		mutex_init(&sLock,"n150 native render owner");
		return B_OK;
	}
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	mutex_lock(&sLock);
	if (sReferences || sQuarantined
#ifdef N150_DESKTOP_MEDIA_FILE
		|| sMedia.module
#endif
#if defined(N150_DESKTOP_SESSION) && defined(N150_DESKTOP_IRIS) && defined(N150_DESKTOP_IRIS_PORT)
		|| sIris.policyHeld
#endif
#if defined(N150_JOINED_LIVE) || defined(N150_DESKTOP_SESSION)
		|| sOwner
#endif
		|| releaseOwner()!=B_OK) {
		mutex_unlock(&sLock);
		return B_BUSY;
	}
#ifndef N150_JOINED_LIVE
	sProfileMissing=sFinished=false;
	sAttempted=false; sQuarantined=false; sLastStatus=B_NOT_ALLOWED; sClock={};
#endif
	mutex_unlock(&sLock);
	mutex_destroy(&sLock);
	return B_OK;
}
}
n150_render_service_info gN150RenderService={
	{RENKU_N150_RENDER_SERVICE,B_KEEP_LOADED,serviceOps},execute,query,reference,executeBatch
#ifdef N150_DESKTOP_SESSION
	,startDesktop,cloned,stopDesktop,clientBinding,clientAccess,runFrame
#endif
};
#ifdef N150_DESKTOP_LIVE_PORTS
// This sibling owns neither a device nor a lock. Only the session's current
// authorization can issue work. The descriptor itself never changes.
static status_t mediaPortOps(int32 op,...)
{
	return (op==B_MODULE_INIT || op==B_MODULE_UNINIT) ? B_OK:B_BAD_VALUE;
}
n150_live_media_info gN150LiveMedia={
	{RENKU_N150_MEDIA_PORT,0,mediaPortOps},1,sizeof(n150_live_media_info),
	&gN150RenderService,&sMediaProvider
};
#endif
#ifdef N150_JOINED_LIVE
#include "LiveRender.inc"
#endif
