// SPDX-License-Identifier: MIT
// Forked RAM display fixture. The claim callback is the last operation
// permitted here. No GGTT writes, context selection or LOAD are expected.
static unsigned irisClaims=0,irisSerial=0,irisRefs=0,irisJoins=0;
static unsigned liveChecks=0,withdrawAt=0;
static bool irisAuthorized=false,irisWithdraw=false;
static void (*pendingDpc)(void*)=nullptr;
static void* dpcCookie=nullptr;
static uint8_t irisSample[65536]{};
enum class Fault { None,Clean,Absent,Blank,Changed,Padding,Last,Alias,Overflow,Short,BadGate,Queue,WrongTeam,WrongSerial,
	WrongEpoch,Program,Census,Clock,Post,Join,Put };
static Fault fault=Fault::None;
static RcsIrisAuthority authority{{RENKU_IRIS_AUTHORITY,0,nullptr},1,sizeof(authority),
	[](uint64_t publisher,RcsIrisProgram& out) {
		assert(publisher && publisher==sPublisher && sPhase==Phase::Starting && !sOwner);
		if (fault!=Fault::Blank) memcpy(irisSample,iris_control::bytes,sizeof(iris_control::bytes));
		if (fault==Fault::Changed) irisSample[495]^=1;
		if (fault==Fault::Padding) irisSample[496]=1;
		if (fault==Fault::Last) irisSample[65535]=1;
		out={irisSample,sizeof(irisSample)};
		if (fault==Fault::Alias) out.bytes=sIris.code;
		if (fault==Fault::Overflow) out.bytes=reinterpret_cast<const uint8_t*>(UINTPTR_MAX-1);
		return true;
	},[](uint64_t publisher,int32_t team,uint64_t epoch,uint32_t serial,RcsIrisPeerPolicy& p) {
		assert(publisher==sPublisher && team!=sTeam && epoch==sEpoch && serial==sNext+1);
		if (!irisAuthorized || team!=54) return false;
		irisSerial=serial;
		p={&irisClaims,team,serial,epoch,
			{128,2,0,0,2,0,0,0x8086,0x46d4,0x1e50,0x8039,0x30000,{},{}},
			19200000,true,{0,1,1},{},
			[](void*,uint64_t e,uint32_t s) {
				if (++liveChecks==withdrawAt) irisAuthorized=false;
				return irisAuthorized && e==sEpoch && s==irisSerial;
			},
			nullptr,nullptr};
		if (fault==Fault::WrongTeam) ++p.team;
		if (fault==Fault::WrongSerial) ++p.serial;
		if (fault==Fault::WrongEpoch) ++p.epoch;
		if (fault==Fault::Census) p.census.dss=2;
		if (fault==Fault::Clock) p.timestampHz=0;
		if (fault==Fault::Program) p.reference={irisSample,sizeof(irisSample)};
		return true;
	}};
static dpc_module_info worker{{B_DPC_MODULE_NAME,0,nullptr},
	[](void** out,const char*,int32 priority)->status_t {
		assert(priority==B_NORMAL_PRIORITY && irisRefs==2 && !pendingDpc && !*out);
		if (fault==Fault::Queue) return B_NO_MEMORY;
		*out=&irisClaims;
		return B_OK;
	},[](void* q)->status_t {
		assert(q==&irisClaims && irisRefs==2 && !irisJoins++);
		// delete_dpc_queue joins the late callback without the display mutex.
		assert(sLock.try_lock());
		sLock.unlock();
		if (pendingDpc) {
			pendingDpc(dpcCookie);
			pendingDpc=nullptr;
		}
		return fault==Fault::Join ? B_BUSY:B_OK;
	},[](void* q,void (*call)(void*),void* data)->status_t {
		assert(q==&irisClaims && irisRefs==2 && !pendingDpc);
		pendingDpc=call;
		dpcCookie=data;
		return fault==Fault::Post ? B_ERROR:B_OK;
	}};
bool irisModule(const char* name,module_info** out,status_t& status)
{
	bool policy=!strcmp(name,RENKU_IRIS_AUTHORITY);
	if (!policy && strcmp(name,B_DPC_MODULE_NAME)) return false;
	status=B_OK;
	if (out) {
		if (policy && fault==Fault::Absent) { status=B_ENTRY_NOT_FOUND; return true; }
		assert(irisRefs++==(policy?0u:1u));
		*out=policy?&authority.info:&worker.info;
	} else {
		assert(--irisRefs==(policy?0u:1u));
		if (!policy && fault==Fault::Put) status=B_BUSY;
	}
	return true;
}
const void* irisGrant(size_t* size)
{
	static n150_rcs_grant gate{1,sizeof(gate),
		[](uint64_t e,uint64_t limit,n150_rcs_ticket*) {
			assert(limit && sOwner->peerHeld(e,1) && e==sEpoch);
			++irisClaims;
			if (irisWithdraw) irisAuthorized=false;
			return false;
		},
		[](const n150_rcs_ticket*,bool){assert(false);return false;},
		[](const n150_rcs_ticket*,unsigned,uint64_t*,bool){assert(false);return false;},
		[](const n150_rcs_ticket*,unsigned,uint64_t){assert(false);return false;},
		[](const n150_rcs_ticket*,bool){assert(false);return false;},
		[](const n150_rcs_ticket*){assert(false);return false;}};
	if (fault==Fault::BadGate) gate.release=nullptr;
	*size=sizeof(gate)-(fault==Fault::Short);
	return &gate;
}
static void irisChild(pid_t pid) {
	int status=0;
	assert(pid>0 && waitpid(pid,&status,0)==pid && WIFEXITED(status) && WEXITSTATUS(status)==0);
}
void irisPreflight()
{
	for (auto f:{Fault::Absent,Fault::Blank,Fault::Changed,Fault::Padding,Fault::Last,
		Fault::Alias,Fault::Overflow,Fault::Short,Fault::BadGate,Fault::Queue}) {
		auto pid=fork();
		if (!pid) {
			fault=f;
			if (f==Fault::Absent) {
				SessionGuard guard;
				sPublisher=1;
				sPhase=Phase::Starting;
				assert(reserveIris()==B_OK);
			} else assert(startDesktop(1)!=B_OK && sPhase==Phase::Lost && !sAttempted);
			assert(!irisRefs && !irisJoins && !sOwner && !gN150RenderService.rcs);
			_exit(0);
		}
		irisChild(pid);
	}
}
void checkIrisClosed()
{
	assert(!irisRefs && irisJoins==1 && !pendingDpc && !registered.scheduled());
	for (auto c:sIris.code) assert(!c);
}
extern int privateIrisOpen(bool);
static void checkIrisPeer(Fault caseToTest)
{
	using namespace n150_copy::rcs_file;
	auto& peer=sIris.peer;
	auto* api=gN150RenderService.rcs;
	assert(hasIrisPoolOwner(api) && !peer.provider() && !peer.retained());
	assert(irisRefs==2 && !api->ready(api->cookie,sNext+1));
	assert(privateIrisOpen(true)<0);
	irisAuthorized=true;
	assert(privateIrisOpen(false)<0);
	for (auto f:{Fault::WrongTeam,Fault::WrongSerial,Fault::WrongEpoch,Fault::Program,Fault::Census,Fault::Clock}) {
		fault=f;
		assert(privateIrisOpen(true)<0 && !peer.provider() && !sIris.serial);
	}
	fault=Fault::None;
	for (unsigned at:{1u,2u,3u}) {
		liveChecks=0;
		withdrawAt=at;
		assert(privateIrisOpen(true)<0 && !peer.provider() && !sIris.serial);
		assert(!irisAuthorized && !sQuarantined && !peer.retained() && !irisClaims);
		irisAuthorized=true;
	}
	withdrawAt=0;
	fault=caseToTest;
	irisSample[0]=0;
	assert(iris_control::matches(sIris.code) && !iris_control::matches(irisSample));
	const auto fd=privateIrisOpen(true);
	assert(fd>=0 && privateIrisOpen(true)<0 && sIris.serial==irisSerial);
	assert(stopDesktop(sPublisher)==B_BUSY && !irisJoins);
	assert(!api->timestamp && !api->resetStats && api->ready(api->cookie,irisSerial));
	{
		SessionGuard guard;
		assert(!allowedRole(55,irisSerial,kIrisRole) && allowedRole(54,irisSerial,kIrisRole));
	}
	Hardware hw{};
	assert(api->hardware(api->cookie,hw) && hw.dss==1 && hw.euMasks[0]==65535 && !hw.euMasks[1]);
	Job job{irisSerial,1,3,5,0,4,0,nullptr,0};
	Ticket t{};
	for (unsigned i=1;i<=2;++i) {
		assert(api->submit(api->cookie,job,t)==Event::Refused && !t.cookie);
		assert(pendingDpc && registered.scheduled() && stopDesktop(sPublisher)==B_BUSY);
		if (fault==Fault::Post) break;
		pendingDpc(dpcCookie);
		pendingDpc=nullptr;
		assert(!registered.scheduled());
		assert(irisClaims==i && !peer.retained() && !sOwner->paused() && sOwner->active(sEpoch));
	}
	assert(peer.service()==Event::Refused);
	if (fault!=Fault::None) {
		assert(close(fd)==0 && !lookup(irisSerial));
		if (fault==Fault::Post) assert(privateIrisOpen(true)<0);
		if (fault==Fault::Clean) {
			for (unsigned i=0;i<8;++i) {
				const auto old=irisSerial;
				const auto fresh=privateIrisOpen(true);
				assert(fresh>=0 && irisSerial>old && sIris.serial==irisSerial
					&& !api->ready(api->cookie,old) && api->ready(api->cookie,irisSerial)
					&& !api->allowClient(api->cookie,54,sEpoch,old)
					&& !api->timestamp && !api->resetStats && !pendingDpc);
				assert(close(fresh)==0 && !lookup(irisSerial));
			}
		}
		irisAuthorized=false;
		assert(!api->allowClient(api->cookie,54,sEpoch,irisSerial));
		const bool clean=fault==Fault::Post || fault==Fault::Clean;
		assert(stopDesktop(sPublisher)==(clean?B_OK:B_BUSY));
		assert(!api->ready(api->cookie,irisSerial) && !api->allowClient(api->cookie,54,sEpoch,irisSerial));
		if (clean) {
			assert(irisClaims==(fault==Fault::Post?0u:2u) && !sOwner);
			checkIrisClosed();
		} else {
			assert(irisJoins==1 && sOwner && sQuarantined && irisRefs==(fault==Fault::Join?2u:1u));
			assert(stopDesktop(sPublisher)==B_BUSY && irisJoins==1);
		}
		return;
	}
	irisWithdraw=true;
	assert(api->submit(api->cookie,job,t)==Event::Lost && !t.cookie);
	assert(pendingDpc && registered.scheduled());
	pendingDpc(dpcCookie);
	assert(!registered.scheduled() && stopDesktop(sPublisher)==B_BUSY);
	assert(irisClaims==3 && peer.retained() && sOwner->paused() && sOwner->close()==B_BUSY);
	assert(!api->ready(api->cookie,irisSerial) && peer.service()==Event::Lost);
}
static void forkIrisPeer()
{
	for (auto f:{Fault::None,Fault::Clean,Fault::Post,Fault::Join,Fault::Put}) {
		auto pid=fork();
		if (!pid) {
			auto* page=sOwner->pausePeer(sEpoch,1);
			assert(page);
			page[0x29c/4]=8;
			page[0x234/4]=1;
			assert(sOwner->resumePeer(sEpoch,1));
			checkIrisPeer(f);
			_exit(0);
		}
		irisChild(pid);
	}
	puts("PASS Iris owner 2 clean GGTT refusals, 3 mid-open withdrawals, 8 clean reopens, lost admission pinned, RCS=NOT_RUN");
	puts("PASS Iris private authority, complete 65536-byte program and padding, preflight, actual open, late DPC, failed join/put pinned, GPU=NOT_RUN");
}
