// SPDX-License-Identifier: MIT
// RAM-only retained platform, no RCS writes or device accesses.
#include "NativeBoardAuthorities.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace n150_copy;
using Measurements=NativeRcsIrisMeasurements;
using Client=Measurements::Recipient;
using rcs_file::ResetCounts;

#ifdef N150_PCI_RECORD
using uchar=unsigned char;
using uint32=uint32_t;
#include "PciInfo.inc"
#else
struct MeasuredPci {
	uint16_t vendor_id,device_id;
	uint8_t bus,device,function,revision,class_api,class_sub,class_base,header_type;
	struct { struct {
		uint16_t subsystem_id,subsystem_vendor_id;
		uint32_t base_registers[6],base_register_sizes[6];
		uint8_t base_register_flags[6];
	} h0; } u;
};
#endif

namespace {
constexpr Client client{7,71,54,12345};
constexpr Topology46d4 topology{client.epoch,0x21,1,1};
constexpr RenderPower census{0x19,1,0x21};
constexpr Qualified46d4 profile{0x46d4,0x1e50,0x8039,0,0,EngineLayout::AdlNGen12Lp,
	{UINT64_C(0x160000000),16u<<20},{UINT64_C(0x270000000),256u<<20},{0x50010000,4096},
	{254u<<20,2u<<20},{0xfed90000,0xfed91000}};
DmarLayout dmar{};
NativeScanoutInfo scan{};
MeasuredPci pci{};
alignas(4096) uint32_t regs[1024]{};
uint32_t snapshot[1024]{};
NativeRcsPlatform platform;
int64_t now=1000,latency=1;
int pins=0;
uint64_t rawTicks=0;
ResetCounts counters{};
bool authorized=true,isolated=true,dropRead=false;
unsigned rejected=0;

void init()
{
	dmar.addressBits=39;
	dmar.unitCount=2;
	for (unsigned i=0;i<2;++i) dmar.units[i].mmio=profile.remapper[i];
	scan.pciIdentity=0x46d48086;
	scan.pciSubsystem=0x80391e50;
	scan.bar0=profile.bar0;
	scan.bar2=profile.bar2;
	scan.ecam=profile.ecam;
	scan.backing.pages=kScanoutPages;
	scan.active={4096,kScanoutPages*4096};
	pci.vendor_id=0x8086;
	pci.device_id=profile.device;
	pci.device=2;
	pci.class_base=3;
	for (unsigned n:{0u,2u}) {
		auto bar=n?profile.bar2:profile.bar0;
		pci.u.h0.base_register_flags[n]=4;
		pci.u.h0.base_registers[n]=uint32_t(bar.start);
		pci.u.h0.base_registers[n+1]=uint32_t(bar.start>>32);
		pci.u.h0.base_register_sizes[n]=uint32_t(bar.bytes);
	}
	pci.u.h0.subsystem_vendor_id=profile.subsystemVendor;
	pci.u.h0.subsystem_id=profile.subsystemDevice;
	regs[0x29c/4]=8;
	regs[0x9c/4]=0x300;
	regs[0x234/4]=1;
	memcpy(snapshot,regs,sizeof(regs));
	const RcsRetainedOwner retained{regs,regs,
		[](void*,uint64_t e){ return e==client.epoch; },
		[](void*,uint64_t e,bool){ assert(e==client.epoch && !pins++); return true; },
		[](void*,uint64_t e,bool){ assert(e==client.epoch && pins--==1); return true; },
		[](void*){ return now; },[](void*,unsigned){ assert(false); }};
	assert(platform.open(retained,topology) && pins==0);
}
Measurements::Inventory inventory()
{
	return {profile,dmar,scan,topology,census,census,137};
}
bool attest(void* c,const Client& who)
{
	return c==&platform && isolated && who.publisher==client.publisher && who.epoch==client.epoch
		&& who.team==client.team && who.serial==client.serial;
}
RcsIrisPeerPolicy issued(uint32_t hz=19200000)
{
	RcsIrisPeerPolicy p{};
	p.cookie=&platform;
	p.team=client.team;
	p.epoch=client.epoch;
	p.serial=client.serial;
	p.timestampHz=hz;
	p.contextIsolation=true;
	p.census=census;
	assert(Measurements::device(pci,inventory(),p.device));
	p.live=[](void* c,uint64_t epoch,uint32_t serial) {
		return c==&platform && authorized && epoch==client.epoch && serial==client.serial;
	};
	p.timestamp=[](void* c,uint64_t generation,uint64_t& ticks) {
		assert(c==&platform && generation==client.serial);
		return platform.timestamp(client.epoch,ticks);
	};
	p.resetStats=[](void* c,uint64_t generation,uint32_t context,ResetCounts& out) {
		assert(c==&platform && generation==client.serial && context);
		out=counters;
		if (dropRead) authorized=false;
		return true;
	};
	return p;
}
void raw(uint64_t value)
{
	rawTicks=value;
	regs[0x358/4]=uint32_t(value);
	regs[0x35c/4]=uint32_t(value>>32);
}
template<class Target>
void capture(Target& v,uint32_t hz=19200000,int offset=0)
{
	// Cross the low word boundary. Use raw 64-bit ticks in both directions.
	const auto start=now+1000;
	for (unsigned i=0;i<3;i++) {
		now=start+i*20000;
		raw(UINT64_C(0xffff0000)+uint64_t(hz)*i/50+(i==2?offset:0));
		assert(v.sample(platform,client.epoch) && !pins);
	}
	assert(!v.sample(platform,client.epoch));
}
void prepare(Measurements& v,RcsIrisPeerPolicy& p)
{
	capture(v,p.timestampHz);
	assert(v.verify(client,pci,inventory(),attest,p) && p.cookie==&v);
	assert(!v.verify(client,pci,inventory(),attest,p));
	assert(p.live(p.cookie,client.epoch,client.serial));
	assert(!p.live(p.cookie,client.epoch,client.serial+1));
	assert(!p.live(p.cookie,client.epoch+1,client.serial));
}
NativeIrisIssuer issuer;
void testIssuer()
{
	auto table=NativeIrisIssuer::table<issuer>();
	static uint8_t bytes[65536]{};
	assert(table.info.ops(B_MODULE_INIT)==B_ENTRY_NOT_FOUND);
	assert(!issuer.qualify(client.publisher,bytes));
	memcpy(bytes,iris_control::bytes,sizeof(iris_control::bytes));
	assert(issuer.qualify(client.publisher,bytes) && !issuer.qualify(client.publisher,bytes));
	assert(table.info.ops(B_MODULE_INIT)==B_OK);
	bytes[64]^=1;
	RcsIrisProgram shader{};
	RcsIrisPeerPolicy p{};
	const auto permit=[&](Client c) { return table.authorize(c.publisher,c.team,c.epoch,c.serial,p); };
	assert(!permit(client) && !table.reference(client.publisher+1,shader));
	assert(table.reference(client.publisher,shader) && shader.size==sizeof(bytes)
		&& shader.bytes!=bytes && memcmp(shader.bytes,bytes,sizeof(bytes)));
	assert(!table.reference(client.publisher,shader) && !permit(client));
	capture(issuer);
	auto policy=issued();
	policy.reference=shader;
	assert(!issuer.delegate(client,pci,inventory(),attest,policy));
	policy.reference={};
	assert(!issuer.delegate(client,pci,inventory(),nullptr,policy));
	assert(issuer.delegate(client,pci,inventory(),attest,policy));
	assert(!issuer.delegate(client,pci,inventory(),attest,policy));
	for (unsigned i=0;i<4;i++) {
		auto other=client;
		if (i==0) ++other.publisher;
		if (i==1) ++other.team;
		if (i==2) ++other.epoch;
		if (i==3) ++other.serial;
		assert(!permit(other));
	}
	assert(permit(client) && !p.reference.bytes && !p.reference.size);
	assert(p.live(p.cookie,client.epoch,client.serial));
	isolated=false;
	assert(!permit(client));
	isolated=true;
	assert(!permit(client) && !p.live(p.cookie,client.epoch,client.serial));
	assert(table.info.ops(B_MODULE_UNINIT)==B_OK && table.info.ops(B_MODULE_INIT)==B_BUSY);
	assert(!permit(client));
	puts("PASS Iris issuer, separate program, 4 identity refusals, isolation withdrawal terminal, GPU=NOT_RUN");
}
#include "board.inc"
void invalid(unsigned n)
{
	Measurements v;
	auto p=issued();
	auto who=client;
	auto board=pci;
	auto evidence=inventory();
	auto check=attest;
	if (n!=0) capture(v,p.timestampHz,n==1?4000:0);
	switch (n) {
		case 0: case 1: break;
		case 2: ++who.team; break;
		case 3: ++who.epoch; break;
		case 4: ++who.serial; break;
		case 5: ++who.publisher; break;
		case 6: ++board.device_id; break;
		case 7: ++board.u.h0.subsystem_id; break;
		case 8: ++board.class_api; break;
		case 9: ++board.bus; break;
		case 10: ++board.revision; break;
		case 11: evidence.minor=127; break;
		case 12: evidence.topology.geometryDss=1; break;
		case 13: ++evidence.topology.epoch; break;
		case 14: ++evidence.second.eu; break;
		case 15: ++evidence.second.slices; break;
		case 16: ++evidence.second.dss; break;
		case 17: ++p.device.subvendor; break;
		case 18: ++p.device.file[0]; break;
		case 19: ++p.census.eu; break;
		case 20: p.timestampHz=12500000; break;
		case 21: p.timestampHz=0; break;
		case 22: p.contextIsolation=false; break;
		case 23: check=nullptr; break;
		case 24: isolated=false; break;
		case 25: authorized=false; break;
		case 26: now+=1000001; break;
		case 27: ++scan.ecam.start; break;
		case 28: ++dmar.units[1].segment; break;
		case 29: ++board.u.h0.base_registers[1]; break;
		case 30: ++board.u.h0.base_register_sizes[3]; break;
		case 31: ++board.u.h0.base_register_flags[0]; break;
		default: assert(false);
	}
	const auto copy=p;
	assert(!v.verify(who,board,evidence,check,p));
	assert(p.cookie==copy.cookie && p.live==copy.live && p.timestamp==copy.timestamp
		&& p.resetStats==copy.resetStats && p.contextIsolation==copy.contextIsolation);
	if (n==27) --scan.ecam.start;
	if (n==28) --dmar.units[1].segment;
	authorized=isolated=true;
	++rejected;
}
void statistics(unsigned fault)
{
	Measurements v;
	auto p=issued();
	prepare(v,p);
	ResetCounts out{91,92,93};
	const auto query=[&](uint32_t ctx){ return p.resetStats(p.cookie,client.serial,ctx,out); };
	assert(!p.resetStats(p.cookie,client.serial+1,3,out) && !query(0) && out.total==91);
	counters={5,2,7};
	assert(query(3) && out.total==5 && out.active==2 && out.pending==7);
	counters={6,0,0};
	assert(query(8) && out.total==6 && !out.active && !out.pending);
	counters={7,2,7};
	if (!fault) {
		assert(query(3) && out.total==7 && out.active==2 && out.pending==7);
		for (unsigned i=0;i<30;++i) assert(query(i+100));
		assert(!query(2048) && query(3));
		return;
	}
	if (fault==1) counters.total=5;
	if (fault==2) counters.active=1;
	if (fault==3) counters.pending=6;
	if (fault==4) dropRead=true;
	if (fault==5) isolated=false;
	assert(!query(3) && out.total==6 && !out.active && !out.pending);
	authorized=isolated=true;
	dropRead=false;
	assert(!p.live(p.cookie,client.epoch,client.serial));
	++rejected;
}
}

int64_t system_time() { const auto t=now; now+=latency; return t; }
int main()
{
	for (unsigned disabled=0;disabled<256;++disabled) {
		const RenderPower observed{0x8abc0000u|disabled,1,0x21};
		const auto mask=observed.enabledEuMask();
		assert(observed.valid()==(disabled!=255));
		for (unsigned eu=0;eu<16;++eu)
			assert(((mask>>eu)&1u)==1u-((disabled>>(eu/2))&1u));
	}
	puts("PASS Gen12.0 EU disable masks=256 sparse DSS, GPU=NOT_RUN");
	init();
	testIssuer();
	boardTest();
	for (unsigned i=0;i<32;++i) invalid(i);
	for (int failure:{-1,51}) {
		Measurements v;
		latency=failure;
		assert(!v.sample(platform,client.epoch));
		latency=1;
		assert(!v.sample(platform,client.epoch));
		++rejected;
	}
	for (unsigned hz:{12500000u,19200000u,38400000u,uint32_t(INT32_MAX)}) {
		Measurements v;
		auto p=issued(hz);
		prepare(v,p);
		uint64_t t=71;
		assert(!p.timestamp(p.cookie,client.serial+1,t) && t==71);
		raw(rawTicks+1);
		assert(p.timestamp(p.cookie,client.serial,t) && t==rawTicks);
		raw(rawTicks-1);
		assert(!p.timestamp(p.cookie,client.serial,t) && t==rawTicks+1);
		assert(!p.live(p.cookie,client.epoch,client.serial));
		++rejected;
	}
	for (unsigned i=0;i<=5;++i) statistics(i);
	Measurements v;
	auto p=issued();
	p.timestamp=nullptr;
	p.resetStats=nullptr;
	prepare(v,p);
	assert(!p.timestamp && !p.resetStats);
	raw(0);
	assert(platform.finish() && !pins && !memcmp(regs,snapshot,sizeof(regs)));
	assert(rejected==43);
	printf("PASS Iris measurements refusals=%u rates=4 contexts=32 reset=external timestamp=RAM GPU=NOT_RUN\n",rejected);
}

status_t get_module(const char* name,module_info** out)
{
	++policyCalls;
	if (!strcmp(name,RENKU_IRIS_AUTHORITY) || !strcmp(name,RENKU_MEDIA_AUTHORITY)) {
		if (corrupt) *out=&registration.info;
		return policyStatus;
	}
	module_info* info=!strcmp(name,RENKU_BOARD_IRIS) ? &render.info:&media.info;
	assert(!strcmp(info->name,name));
	status_t rc=info->ops(B_MODULE_INIT);
	if (rc==B_OK) *out=info;
	return rc;
}
status_t put_module(const char* name)
{
	++policyPuts;
	module_info* info=!strcmp(name,RENKU_BOARD_IRIS) ? &render.info:&media.info;
	assert(!strcmp(info->name,name));
	return info->ops(B_MODULE_UNINIT);
}
