// SPDX-License-Identifier: MIT
// Native MMIO boundary code replayed with emulated kernel mappings.
#include <KernelExport.h>
#include <PCI.h>
#include <vm/vm_page.h>
#include "../experiments/run002/kernel/NativeGpuMmio.h"
#include "../experiments/run002/kernel/NativeForcewake.h"
#include "../experiments/run002/kernel/NativeCachePolicy.h"
#include "../experiments/run002/kernel/NativeMmioPage.h"
#include "../experiments/run002/ScanoutGgtt.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <sys/wait.h>
#include <unistd.h>
using namespace n150_copy;

constexpr uint64_t kBar=0x40000000;
alignas(4096) static uint8_t regs[7][4096], table[8192];
static bool qualified=true, cut=false, suppressAck=false;
static bool foreign=false, emulateModeMasks=false;
bool gKernelShutdown=false;
static unsigned pciRefs,maps,deletes,liveMaps;
static uint64_t mapOffsets[128],deleteOffsets[128];
static unsigned mapPermissions[128];
static int32_t failMapOffset=-1, nullMapOffset=-1;
static uint64_t timeNow;
int64_t system_time() { return ++timeNow; }
status_t snooze(int64_t us) { timeNow+=us; return B_OK; }
const vm_page* vm_lookup_page(uint64_t) { return nullptr; }
static uint32_t cfg(int bus,int slot,int func,unsigned off,unsigned)
{
	assert(bus==0 && slot==2 && !func);
	if (off==0) return foreign ? 0x12340000 : 0x46d48086;
	if (off==0x2c) return 0x80391e50;
	if (off==8) return 0;
	if (off==4) return 6;
	if (off==0x50) return 1u<<6;
	if (off==0x10) return kBar|4;
	if (off==0x14) return 0;
	return UINT32_MAX;
}
static status_t nth(unsigned i,pci_info* p)
{
	if (i) return B_BAD_DATA;
	*p={};
	p->device=2;
	p->u.h0.base_registers[0]=kBar;
	p->u.h0.base_register_sizes[0]=kGen12BarBytes;
	return B_OK;
}
static pci_module_info sPci{{0},cfg,nth};
status_t get_module(const char*,module_info** o) { ++pciRefs; *o=&sPci.info; return B_OK; }
status_t put_module(const char*) { assert(pciRefs); --pciRefs; return B_OK; }
area_id map_physical_memory(const char*,uint64_t start,size_t n,unsigned flags,unsigned perm,void** out)
{
	assert(flags==(B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY) && perm&B_KERNEL_READ_AREA);
	const auto off=start-kBar;
	assert(maps<128 && deletes<128);
	if (failMapOffset==int32_t(off)) return -71;
	mapOffsets[maps]=off;
	mapPermissions[maps]=perm;
	switch (off) {
		case 0x22000: *out=regs[0]; break;
		case 0x101000: *out=regs[1]; break;
		case 0xa000: *out=regs[2]; break;
		case 0x4000: *out=regs[5]; break;
		case 0xb000: *out=regs[6]; break;
		case 0x130000: *out=regs[3]; break;
		case 0: *out=regs[4]; break;
		case kGen12GttOffset: *out=table; break;
		default: assert(false);
	}
	assert(n<=sizeof(table));
	if (nullMapOffset==int32_t(off)) *out=nullptr;
	++liveMaps;
	return ++maps;
}
status_t delete_area(area_id a)
{
	assert(a>0 && liveMaps && unsigned(a)<=maps);
	deleteOffsets[deletes]=mapOffsets[unsigned(a)-1];
	--liveMaps; ++deletes; return B_OK;
}
static bool awake(void*,uint64_t e)
{
	if (emulateModeMasks) {
		auto* r=reinterpret_cast<uint32_t*>(regs[0]);
		if (r[0x09c/4]>>16) r[0x09c/4]=(r[0x09c/4]&0x100)|0x200;
		if (r[0x29c/4]>>16) r[0x29c/4]&=8;
	}
	return e==17 && qualified && !cut;
}
static bool power(void*,uint64_t e,DmaRange span)
{
	if (!awake(nullptr,e) || span.start!=kBar || span.bytes!=kGen12BarBytes) return false;
	auto* requests=reinterpret_cast<const uint32_t*>(regs[2]);
	if (!suppressAck) {
		reinterpret_cast<uint32_t*>(regs[3])[0x44/4]=requests[0x188/4]&1;
		reinterpret_cast<uint32_t*>(regs[4])[0xd84/4]=requests[0x278/4]&1;
	}
	return true;
}

// Count changes at the actual emulated register boundary. Snapshot only
// the seven test PTEs and LOAD. No command-count inference from final state.
struct Gate {
	bool revoked=false,recoverable=true,revokeOnLoad=false;
	unsigned depth=0,enters=0,leaves=0,installed=0,restored=0,loads=0,cutAt=0;
	uint64_t before[7]{};
	uint32_t oldLoad=0;
};
static Gate gate{};
static bool enter(void*,uint64_t e,bool recovery)
{
	assert(e==17);
	if (recovery ? !gate.recoverable : gate.revoked) return false;
	++gate.enters;
	if (++gate.depth==1) {
		memcpy(gate.before,table+0x80,sizeof gate.before);
		gate.oldLoad=reinterpret_cast<uint32_t*>(regs[0])[0x550/4];
	}
	return true;
}
static bool leave(void*,uint64_t e,bool recovery)
{
	assert(e==17 && gate.depth);
	++gate.leaves;
	if (!--gate.depth) {
		const auto* entries=reinterpret_cast<const uint64_t*>(table)+0x10;
		for (unsigned i=0;i<7;++i) {
			if (entries[i]==gate.before[i]) continue;
			if (recovery) { assert(!entries[i] && gate.before[i]); ++gate.restored; }
			else {
				assert(!gate.before[i] && entries[i]);
				if (++gate.installed==gate.cutAt) gate.revoked=true;
			}
		}
		const auto load=reinterpret_cast<uint32_t*>(regs[0])[0x550/4];
		if (gate.oldLoad!=load) {
			assert(!recovery && load==1);
			++gate.loads;
			if (gate.revokeOnLoad) gate.revoked=true;
		}
	}
	return recovery ? gate.recoverable : !gate.revoked;
}

static bool sCacheParked=false;
static bool cacheQuiesce(void*,uint64_t e)
{
	if (!awake(nullptr,e) || sCacheParked) return false;
	sCacheParked=true;
	return true;
}
static bool cacheQuiesced(void*,uint64_t e)
{
	return sCacheParked && awake(nullptr,e);
}
static bool cacheResume(void*,uint64_t e)
{
	if (!cacheQuiesced(nullptr,e)) return false;
	sCacheParked=false;
	return true;
}
int main()
{
	NativeGpuMmio mmio({nullptr,awake,awake,enter,leave});
	const GgttSpan allowed{0x10000,0x10000}, scanout{0x140000,0x8ca000};
	const GgttPlan plan{{0x10000,4096},{0x11000,4096},{0x12000,4096},{0x13000,16384}};
	const uint64_t ptes[]{0x100001,0x102001,0x104001,0x106001,0x108001,0x10a001,0x10c001};
	auto* engine=reinterpret_cast<uint32_t*>(regs[0]);
	engine[0x09c/4]=0x200;
	engine[0x29c/4]=8;
	engine[0x080/4]=0x24000;
	engine[0x3a0/4]=0x303;
	NativeGpuMmio incomplete({nullptr,awake,awake});
	assert(incomplete.open(17,allowed)==B_NOT_ALLOWED && !maps && !pciRefs);
	foreign=true;
	assert(mmio.open(17,allowed)==B_BAD_DATA && !maps && !pciRefs);
	foreign=false;
	qualified=false;
	assert(mmio.open(17,allowed)==B_NOT_ALLOWED && !maps);
	qualified=true;
	assert(mmio.open(17,allowed)==B_OK && maps==3 && pciRefs==1);
	const auto b=mmio.broker();
	assert(!b.write32(b.cookie,0x22518,0));
	bool clear[16]{};
	auto* pte=reinterpret_cast<uint64_t*>(table)+0x10;
	pte[1]=0x1000; // invalid but not an unowned/zero PTE
	assert(mmio.discover(17,allowed,clear,16) && clear[0] && !clear[1]);
	assert(!mmio.discover(18,allowed,clear,16) && !mmio.discover(17,allowed,clear,15));
	assert(mmio.reserve(plan,scanout,nullptr,0,ptes)==GgttInstall::Refused && pte[1]==0x1000);
	pte[1]=0;
	assert(mmio.reserve(plan,scanout,nullptr,0,ptes)==GgttInstall::Installed);
	assert(!mmio.discover(17,allowed,clear,16));
	assert(!b.write32(b.cookie,0x22550,1));
	assert(!b.write32(b.cookie,0x22518,0)); // no private HWSP yet
	assert(mmio.bindEngine() && engine[0x080/4]==plan.hwsp.offset);
	assert(!mmio.bindEngine() && !mmio.restore());
	assert(b.write32(b.cookie,0x22518,0) && b.write32(b.cookie,0x2251c,0));
	assert(!b.write32(b.cookie,0x22510,0x11d));
	assert(b.write32(b.cookie,0x22510,0x1311d));
	assert(b.write32(b.cookie,0x22514,0x60000020) && b.write32(b.cookie,0x22550,1));
	assert(!b.write32(b.cookie,0x22550,1));
	assert(!mmio.detachEngine() && !mmio.restore() && mmio.close()==B_BUSY);
	assert(!mmio.detachEngine() && !mmio.restore()); // no accepted receipt
	engine[0x234/4]=8;
	assert(!mmio.markRetired());
	engine[0x234/4]=0;
	engine[0x0b0/4]=1;
	assert(!mmio.markRetired() && !mmio.detachEngine());
	engine[0x0b0/4]=0;
	assert(mmio.markRetired());
	assert(mmio.detachEngine() && engine[0x080/4]==0x24000 && (engine[0x3a0/4]&65535)==0x303);
	assert(mmio.restore() && mmio.close()==B_OK && deletes==3 && !liveMaps && !pciRefs);
	for (auto b:table) assert(b==0);
	assert(gate.installed==7 && gate.restored==7 && gate.loads==1);
	assert(!gate.depth && gate.enters==gate.leaves);
	for (unsigned i=1;i<=7;++i) {
		gate={}; gate.cutAt=i;
		assert(mmio.open(17,allowed)==B_OK);
		assert(mmio.reserve(plan,scanout,nullptr,0,ptes)==GgttInstall::CleanupRequired);
		assert(gate.revoked && gate.installed==i && !gate.loads && !gate.restored);
		for (unsigned j=0;j<7;++j) assert(pte[j]==(j<i ? ptes[j]:0));
		assert(!mmio.bindEngine());
		assert(mmio.restore() && mmio.close()==B_OK && !liveMaps && !pciRefs);
		assert(gate.restored==i && !gate.depth && gate.enters==gate.leaves);
		for (auto word:table) assert(word==0);
	}
	for (unsigned phase=0;phase<3;++phase) {
		// Isolate each deliberately retained MMIO owner in its own process.
		const auto child=fork(); assert(child>=0);
		if (!child) {
			gate={}; engine[0x550/4]=0;
			assert(mmio.open(17,allowed)==B_OK);
			assert(mmio.reserve(plan,scanout,nullptr,0,ptes)==GgttInstall::Installed);
			if (phase==0) {
				gate.revoked=true; gate.recoverable=false;
				assert(!mmio.restore() && mmio.close()==B_BUSY);
				assert(!gate.restored && !gate.loads && liveMaps==3 && pciRefs==1);
				for (unsigned j=0;j<7;++j) assert(pte[j]==ptes[j]);
				_exit(0);
			}
			assert(mmio.bindEngine());
			assert(b.write32(b.cookie,0x22518,0) && b.write32(b.cookie,0x2251c,0));
			assert(b.write32(b.cookie,0x22510,0x1311d) && b.write32(b.cookie,0x22514,0x60000020));
			gate.revoked=phase==1; gate.revokeOnLoad=phase==2;
			assert(!b.write32(b.cookie,0x22550,1));
			assert(gate.revoked && gate.loads==unsigned(phase==2) && gate.loads==engine[0x550/4]);
			assert(!mmio.markRetired() && !mmio.detachEngine() && !mmio.restore() && mmio.close()==B_BUSY);
			assert(!gate.depth && gate.enters==gate.leaves && !gate.restored && liveMaps==3 && pciRefs==1);
			_exit(0);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0);
	}
	gate={};
	puts("PASS TL-POLICY GGTT revoke 7/7 with exact reverse counts, forced loss retains, LOAD before/after 0/1 without speculative retirement");
	// A nonnegative ID can still come back with no usable virtual view.
	// Inject the fault in each of the three exact offsets seen above.
	for (int i=0;i<3;++i) {
		nullMapOffset=int32_t(mapOffsets[i]);
		const auto before=maps;
		assert(mmio.open(17,allowed)==B_BAD_DATA && !liveMaps && !pciRefs);
		assert(maps==before+unsigned(i)+1 && deletes==maps);
		for (int j=0;j<=i;++j) assert(deleteOffsets[before+j]==mapOffsets[i-j]);
	}
	nullMapOffset=-1;
	puts("PASS null MMIO views, GGTT / BCS0 / flush, IDs retired in reverse order");
	emulateModeMasks=true;
	engine[0x29c/4]=0;      // legacy mode
	engine[0x09c/4]=0x300;  // stopped and idle
	assert(mmio.open(17,allowed,false)==B_NOT_ALLOWED && !liveMaps);
	assert(engine[0x29c/4]==0 && engine[0x09c/4]==0x300);
	assert(mmio.open(17,allowed,true)==B_OK && mmio.discover(17,allowed,clear,16)
		&& engine[0x29c/4]==0 && engine[0x09c/4]==0x300);
	assert(mmio.reserve(plan,scanout,nullptr,0,ptes)==GgttInstall::Refused);
	assert(mmio.prepareEngine() && engine[0x29c/4]==8 && engine[0x09c/4]==0x200);
	// Releasing mode-only state must occur before DMA teardown, not close().
	assert(mmio.restore() && engine[0x29c/4]==0 && engine[0x09c/4]==0x300);
	assert(mmio.close()==B_OK && !liveMaps);
	assert(mmio.open(17,allowed,true)==B_OK && mmio.prepareEngine());
	assert(mmio.reserve(plan,scanout,nullptr,0,ptes)==GgttInstall::Installed);
	cut=true;
	assert(!mmio.restore() && mmio.close()==B_BUSY);
	cut=false;
	assert(mmio.restore() && engine[0x29c/4]==0 && engine[0x09c/4]==0x300);
	assert(mmio.close()==B_OK && !liveMaps);
	emulateModeMasks=false;
	auto* cacheRegs=reinterpret_cast<uint32_t*>(regs[5]);
	// A provider without an all-engine quiesce callback may map for
	// diagnosis, but it cannot write shared GT tables or claim readiness.
	NativeCachePolicy noQuiesce({nullptr,awake});
	assert(noQuiesce.open(17,{kBar,kGen12BarBytes})==B_BUSY && liveMaps==2);
	assert(noQuiesce.close()==B_OK && !liveMaps);
	CachePowerGuard cacheOwner{};
	cacheOwner.cookie=nullptr;
	cacheOwner.held=awake;
	cacheOwner.enter=enter; cacheOwner.leave=leave;
	cacheOwner.quiesce=cacheQuiesce;
	cacheOwner.quiesced=cacheQuiesced;
	cacheOwner.unquiesce=cacheResume;
	NativeCachePolicy cache(cacheOwner);
	assert(cache.open(17,{kBar,kGen12BarBytes})==B_OK && cache.live(17));
	unsigned cachePat=UINT32_MAX;
	assert(cache.privatePat(17,cachePat) && cachePat==3);
	assert(!sCacheParked);
	assert(cache.close()==B_OK && !liveMaps && !sCacheParked);
	NativeForcewake wake({nullptr,power});
	assert(wake.acquire({kBar,kGen12BarBytes},17,{0x46d4,0,false})==B_NOT_ALLOWED);
	assert(wake.acquire({kBar,kGen12BarBytes},17,{0x46d4,0,true})==B_OK && wake.held(17));
	assert(wake.release(17,false)==B_BUSY && wake.held(17));
	assert(wake.release(17,true)==B_OK && !liveMaps && !wake.held(17));
	unsigned pageIndex=UINT32_MAX;
	assert(nativeMmioDwordIndex(0,0x0d84,B_PAGE_SIZE,pageIndex)
		&& pageIndex==0x0d84/4);
	assert(!nativeMmioDwordIndex(0xd000,0x0d84,B_PAGE_SIZE,pageIndex));
	unsigned mapBegin=maps,deleteBegin=deletes;
	NativeForcewake partial({nullptr,power});
	failMapOffset=0x130000;
	assert(partial.acquire({kBar,kGen12BarBytes},17,{0x46d4,0,true})==-71);
	failMapOffset=-1;
	assert(maps==mapBegin+1 && deletes==deleteBegin+1 && liveMaps==0);
	assert(mapOffsets[mapBegin]==0xa000 && deleteOffsets[deleteBegin]==0xa000);

	mapBegin=maps; deleteBegin=deletes;
	assert(wake.acquire({kBar,kGen12BarBytes},17,{0x46d4,0,true})==B_OK && wake.held(17));
	assert(maps==mapBegin+3);
	assert(mapOffsets[mapBegin]==0xa000 && mapOffsets[mapBegin+1]==0x130000
		&& mapOffsets[mapBegin+2]==0x0000);
	assert((mapPermissions[mapBegin]&B_KERNEL_WRITE_AREA)!=0
		&& !(mapPermissions[mapBegin+1]&B_KERNEL_WRITE_AREA)
		&& !(mapPermissions[mapBegin+2]&B_KERNEL_WRITE_AREA));
	assert(wake.release(17,true)==B_OK && !liveMaps && !wake.held(17));
	assert(deletes==deleteBegin+3);
	assert(deleteOffsets[deleteBegin]==0x0000
		&& deleteOffsets[deleteBegin+1]==0x130000
		&& deleteOffsets[deleteBegin+2]==0xa000);

	suppressAck=true;
	assert(wake.acquire({kBar,kGen12BarBytes},17,{0x46d4,0,true})==B_TIMED_OUT);
	assert(wake.quarantined() && wake.release(17,true)==B_BUSY && liveMaps==3);
	NativeCachePolicy drift(cacheOwner);
	assert(drift.open(17,{kBar,kGen12BarBytes})==B_OK);
	cacheRegs[0x80c/4]=3;
	assert(!drift.live(17) && drift.close()==B_BUSY);
	cacheRegs[0x80c/4]=0;
	assert(!drift.live(17) && drift.close()==B_BUSY);
	puts("PASS: native MMIO callbacks with emulated BAR, no foreign MMIO, exact ELSQ order, retained stale/unretired domains");
}
