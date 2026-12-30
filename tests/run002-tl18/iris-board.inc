// SPDX-License-Identifier: MIT
// RAM-only boot. No production authorization, command execution or RCS writes.
namespace board_test {
#include "../run002-iris/measurement-device.inc"
NativeIrisIssuer issuer;
n150_media::NativeMediaIssuer video;
using Bank=NativeBoardAuthorities<issuer,video>;
Bank bank;
auto registration=Bank::registration<bank>();
auto authority=Bank::iris();
bool active=false;
unsigned registryRefs=0,issuerRefs=0,dpcRefs=0;
void (*worker)(void*)=nullptr;
void* queued=nullptr;
dpc_module_info dpc{{B_DPC_MODULE_NAME,0,nullptr},
	[](void** out,const char*,int32 n) -> status_t {
		assert(n==B_NORMAL_PRIORITY && !*out && registryRefs && issuerRefs && dpcRefs);
		*out=&bank;
		return B_OK;
	},[](void* q) -> status_t {
		assert(q==&bank && !worker && registryRefs && issuerRefs && dpcRefs);
		return B_OK;
	},[](void* q,void (*call)(void*),void* data) -> status_t {
		assert(q==&bank && !worker && call && data);
		worker=call;
		queued=data;
		return B_OK;
	}};

using Checks=NativeRcsIrisMeasurements;
using Client=Checks::Recipient;
NativeRcsPlatform platform;
alignas(4096) uint32_t regs[1024]{};
rcs_file::ResetCounts observed{5,1,1};
bool alive=true,isolated=true;
int pins=0;
bool attest(void* c,const Client& who)
{
	const auto& expected=*static_cast<Client*>(c);
	return isolated && who.publisher==expected.publisher && who.epoch==expected.epoch
		&& who.team==expected.team && who.serial==expected.serial;
}
RcsIrisPeerPolicy issue(Client& who,const Checks::Inventory& inventory)
{
	RcsIrisPeerPolicy p{};
	p.cookie=&who;
	p.team=who.team;
	p.epoch=who.epoch;
	p.serial=who.serial;
	p.timestampHz=19200000;
	p.contextIsolation=true;
	p.census=inventory.first;
	assert(Checks::device(pci,inventory,p.device));
	p.live=[](void* c,uint64_t epoch,uint32_t serial) {
		auto& w=*static_cast<Client*>(c);
		return alive && epoch==w.epoch && serial==w.serial;
	};
	p.timestamp=[](void* c,uint64_t serial,uint64_t& ticks) {
		assert(serial==static_cast<Client*>(c)->serial);
		return platform.timestamp(sEpoch,ticks);
	};
	p.resetStats=[](void* c,uint64_t serial,uint32_t ctx,rcs_file::ResetCounts& stats) {
		assert(serial==static_cast<Client*>(c)->serial && ctx);
		stats=observed;
		return true;
	};
	return p;
}
void sample(bool expected=true)
{
	// The simulated clock advances one microsecond per system_time().
	const auto start=system_time();
	int64_t t;
	do { t=system_time(); } while (t-start<20000);
	const auto ticks=uint64_t(t)*192/10;
	regs[0x358/4]=uint32_t(ticks);
	regs[0x35c/4]=uint32_t(ticks>>32);
	assert(issuer.sample(platform,sEpoch)==expected && !pins);
}
}
bool boardIrisModule(const char* name,module_info** out,status_t& status)
{
	using namespace board_test;
	if (!active) return false;
	const bool board=!strcmp(name,RENKU_BOARD_QUALIFICATION);
	const bool iris=!strcmp(name,RENKU_BOARD_IRIS);
	if (!board && !iris && strcmp(name,B_DPC_MODULE_NAME)) return false;
	auto& refs=board ? registryRefs:iris ? issuerRefs:dpcRefs;
	auto& info=board ? registration.info:iris ? authority.info:dpc.info;
	status=B_OK;
	if (out) {
		assert(!refs++);
		if (info.ops) status=info.ops(B_MODULE_INIT);
		if (iris && status==B_ENTRY_NOT_FOUND) {
			--refs;
			return true;
		}
		assert(status==B_OK);
		*out=&info;
	} else {
		assert(refs--==1);
		if (info.ops) status=info.ops(B_MODULE_UNINIT);
		assert(status==B_OK);
	}
	return true;
}
void prepareBoardIris()
{
	using namespace board_test;
	active=true;
	irisOnlyBoot=true;
	initDevice();
	static uint8_t bytes[65536]{};
	static uint32_t pixels[1024]{};
	memcpy(bytes,iris_control::bytes,sizeof(iris_control::bytes));
	for (unsigned y=0;y<32;y++)
		for (unsigned x=0;x<32;x++)
			pixels[y*32+x]=(y>=4 && y<28 && x>=y && x<28) ? kRcsColor:kRcsPoison;
	RenderQualification q{0x46d48086,0x80391e50,0,9,{9,1,8,0x300,0,0,1,1},true,true,pixels};
	assert(registration.stageIris(q,bytes));
}
extern int privateIrisOpen(bool);
void checkBoardIris()
{
	using namespace board_test;
	assert(sIris.issuer==&issuer && sIris.policyHeld && registryRefs && issuerRefs && dpcRefs);
	assert(!strcmp(sIris.authorityName,RENKU_BOARD_IRIS) && sIris.authority==&authority);
	Topology46d4 topo{};
	assert(sOwner->topology(topo) && topo.epoch==sEpoch && topo.geometryDss==1);
	regs[0x29c/4]=8;
	regs[0x9c/4]=0x300;
	regs[0x234/4]=1;
	const RcsRetainedOwner retained{regs,regs,
		[](void*,uint64_t e){ return e==sEpoch; },
		[](void*,uint64_t e,bool){ assert(e==sEpoch && !pins++); return true; },
		[](void*,uint64_t e,bool){ assert(e==sEpoch && pins--==1); return true; },
		[](void*){ return system_time(); },[](void*,unsigned){ assert(false); }};
	assert(platform.open(retained,topo) && !pins);
	const RenderPower census{0,1,1};
	const Checks::Inventory inventory{profile,dmar,scan,topo,census,census,137};
	static Client first{sPublisher,sEpoch,54,sNext+1},second{sPublisher,sEpoch,54,sNext+3};
	const auto p=issue(first,inventory),q=issue(second,inventory);
	auto delegate=[&](Client w,const RcsIrisPeerPolicy& arg) {
		return issuer.delegate(w,pci,inventory,attest,arg);
	};
	auto permit=[](const Client& w,RcsIrisPeerPolicy& out) {
		return authority.authorize(w.publisher,w.team,w.epoch,w.serial,out);
	};
	RcsIrisPeerPolicy old{},fresh{};
	RcsIrisProgram image{};
	assert(!issuer.owns(sPublisher,{sIris.code,sizeof(sIris.code)}));
	assert(!authority.reference(sPublisher,image) && privateIrisOpen(true)<0);
	for (int n=0;n<3;++n) { assert(!delegate(first,p)); sample(); }
	assert(delegate(first,p) && permit(first,old));
	const int fd=privateIrisOpen(true);
	assert(fd>=0 && lookup(first.serial) && sIris.serial==first.serial);
	{
		SessionGuard guard;
		detachIris();
		assert(sIris.serial==first.serial && sIris.peer.provider());
	}
	assert(!issuer.sample(platform,sEpoch) && !delegate(second,q) && !permit(second,fresh));
	const auto* api=gN150RenderService.rcs;
	uint64_t ticks=0;
	rcs_file::ResetCounts stats{};
	regs[0x358/4]+=192;
	assert(api->timestamp(api->cookie,first.serial,ticks) && ticks);
	assert(api->resetStats(api->cookie,first.serial,1,stats) && stats.total==5 && stats.active==1);
	for (unsigned mode=0;mode<5;++mode) {
		const auto pid=fork();
		assert(pid>=0);
		if (!pid) {
			if (!mode) alive=false;
			if (mode==1) isolated=false;
			if (mode==2 || mode==4) {
				rcs_file::Ticket t{};
				assert(api->submit(api->cookie,{},t)==rcs_file::Event::Refused && worker);
				if (mode==4) {
					worker(queued);
					worker=nullptr;
					assert(!sIris.port.scheduled() && sIris.serial==first.serial
						&& lookup(first.serial) && sIris.peer.provider());
				}
			}
			// Mode 3 leaves the counter at the final file timestamp.
			assert(!close(fd) && !lookup(first.serial) && !issuer.sample(platform,sEpoch));
			assert(!delegate(second,q) && !permit(second,fresh));
			alive=isolated=true;
			if (mode==2) {
				assert(sIris.serial==first.serial && sIris.port.scheduled());
				worker(queued);
				worker=nullptr;
				// The receipt is needed before opening anything else.
				assert(!sIris.port.scheduled() && !sIris.serial && !sIris.peer.provider());
				assert(!permit(first,fresh) && privateIrisOpen(true)<0);
				sample();
			} else {
				sample(false);
				assert(!permit(first,fresh));
			}
			_exit(0);
		}
		int status=0;
		assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
	}
	assert(!close(fd) && !lookup(first.serial) && !sIris.serial && !sIris.peer.provider());
	assert(!permit(first,fresh) && !old.live(old.cookie,sEpoch,first.serial));
	// Interleave an unrelated desktop binding. Never require consecutive
	// serials, never accept a stale or equal one.
	uint32_t gap=0;
	bool delegated=false;
	assert(clientBinding(true,&gap,&delegated)==B_OK && !delegated && gap==first.serial+1);
	assert(clientBinding(false,&gap,&delegated)==B_OK && second.serial==sNext+1);
	assert(!issuer.sample(platform,sEpoch+1) && !authority.reference(sPublisher,image));
	for (int n=0;n<3;++n) {
		assert(!delegate(second,q) && !permit(second,fresh) && privateIrisOpen(true)<0);
		sample();
	}
	auto invalid=second;
	++invalid.publisher;
	assert(!delegate(invalid,q));
	auto changed=inventory;
	++changed.minor;
	assert(!issuer.delegate(second,pci,changed,attest,issue(second,changed)));
	assert(!delegate(first,p) && !issuer.sample(platform,sEpoch) && !permit(second,fresh));
	assert(delegate(second,q) && permit(second,fresh) && fresh.cookie!=old.cookie);
	assert(!old.live(old.cookie,sEpoch,second.serial));
	assert(!old.timestamp(old.cookie,second.serial,ticks) && !old.resetStats(old.cookie,second.serial,1,stats));
	assert(!permit(first,old) && privateIrisOpen(false)<0);
	const int fd2=privateIrisOpen(true);
	assert(fd2>=0 && lookup(second.serial) && sIris.serial==second.serial);
	// Reset totals are global. Context numbers, active and pending
	// batches are local to the newly opened file.
	const auto child=fork();
	assert(child>=0);
	if (!child) {
		observed={4,0,0};
		assert(!api->resetStats(api->cookie,second.serial,1,stats) && !permit(second,fresh));
		_exit(0);
	}
	int status=0;
	assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
	observed={5,0,0};
	assert(api->resetStats(api->cookie,second.serial,1,stats)
		&& stats.total==5 && !stats.active && !stats.pending);
	assert(!close(fd2) && !lookup(second.serial) && !sIris.serial);
	assert(!permit(second,fresh) && !issuer.sample(platform,sEpoch) && privateIrisOpen(true)<0);
	assert(!renderCalls && !worker && !sOwner->paused() && sOwner->active(sEpoch));
	assert(platform.finish() && !platform.retained() && !pins);
}
void checkBoardReleased()
{
	using namespace board_test;
	assert(!issuerRefs && !registryRefs && !dpcRefs && !sIris.issuer && !sIris.boardHeld);
}

void prepareDormantBoard()
{
	board_test::active=true;
}
void exerciseDormantBoard()
{
	using namespace board_test;
	assert(registryRefs==1 && !issuerRefs && !dpcRefs && sMeasure.pending());
	assert(gN150MeasuredPools==3 && !sMedia.module && !sIris.policyHeld);
	for (unsigned i:{1u,2u}) {
		auto* page=sOwner->pausePeer(sEpoch,i);
		assert(page);
		page[0x29c/4]=0;
		page[0x234/4]=i==1 ? 0:1;
		assert(sOwner->resumePeer(sEpoch,i));
	}
	extern void dormantFile();
	dormantFile();
	assert(!sMeasure.pending() && !sMeasure.ready() && !sMeasurementBoard);
	assert(!registryRefs && !issuerRefs && !dpcRefs && !sQuarantined && !sOwner->paused());
	assert(!registration.iris(sPublisher) && !registration.media(sPublisher));
	assert(!gN150RenderService.rcs && !gN150RenderService.allowVideoClient);
	assert(!renderCalls && !videoCalls && !privateRefs);
}
