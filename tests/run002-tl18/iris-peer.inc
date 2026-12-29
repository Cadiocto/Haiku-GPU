// SPDX-License-Identifier: MIT
// Forked RAM display fixture. The claim callback is the last operation
// permitted here. No GGTT writes, context selection or LOAD are expected.
static unsigned irisClaims=0,irisSerial=0;
static bool irisAuthorized=true,irisWithdraw=false;
static void (*pendingDpc)(void*)=nullptr;
static void* dpcCookie=nullptr;
static RcsIrisPollQueue fixtureQueue{&irisClaims,
	[](void* q,void (*call)(void*),void* data)->int32_t {
		assert(q==&irisClaims && !pendingDpc);
		pendingDpc=call;
		dpcCookie=data;
		return 0;
	}};
static void checkIrisPeer()
{
	using namespace n150_copy::rcs_file;
	static NativeRcsIrisPeer peer;
	static const uint8_t reference[65536]={};
	irisSerial=sNext+1;
	RcsIrisPeerPolicy p{&peer,54,irisSerial,sEpoch,
		{128,2,0,0,2,0,0,0x8086,0x46d4,0x1e50,0x8039,0x30000,{},{}},
		19200000,true,{0,1,1},{reference,sizeof(reference)},
		[](void*,uint64_t e,uint32_t s){return irisAuthorized && e==sEpoch && s==irisSerial;},
		nullptr,nullptr};
	n150_rcs_grant gate{1,sizeof(gate),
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
	assert(!peer.provider() && !peer.retained());
	auto bad=p;
	bad.census.dss=2;
	assert(!peer.connect(*sOwner,bad,gate));
	bad=p;
	bad.timestampHz=0;
	assert(!peer.connect(*sOwner,bad,gate));
	assert(!peer.connect(*sOwner,p,{}));
	irisAuthorized=false;
	assert(!peer.connect(*sOwner,p,gate));
	irisAuthorized=true;
	bad=p;
	++bad.serial;
	assert(!attachIris(registered,peer,bad,gate,fixtureQueue));
	bad=p;
	bad.team=sTeam;
	assert(!attachIris(registered,peer,bad,gate,fixtureQueue));
	assert(!attachIris(registered,peer,p,gate,{}));
	assert(attachIris(registered,peer,p,gate,fixtureQueue) && !attachIris(registered,peer,p,gate,fixtureQueue));
	auto* api=gN150RenderService.rcs;
	assert(hasIrisPoolOwner(api) && !api->timestamp && !api->resetStats);
	assert(!api->ready(api->cookie,irisSerial+1) && api->ready(api->cookie,irisSerial));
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
		pendingDpc(dpcCookie);
		pendingDpc=nullptr;
		assert(!registered.scheduled());
		assert(irisClaims==i && !peer.retained() && !sOwner->paused() && sOwner->active(sEpoch));
	}
	assert(peer.service()==Event::Refused);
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
	auto pid=fork();
	assert(pid>=0);
	if (!pid) {
		auto* page=sOwner->pausePeer(sEpoch,1);
		assert(page);
		page[0x29c/4]=8;
		page[0x234/4]=1;
		assert(sOwner->resumePeer(sEpoch,1));
		checkIrisPeer();
		_exit(0);
	}
	int status=0;
	assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && WEXITSTATUS(status)==0);
	puts("PASS Iris owner 2 clean GGTT refusals, lost admission pinned, RCS=NOT_RUN");
}
