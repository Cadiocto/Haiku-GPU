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
#include <sys/mman.h>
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
static size_t mapLengths[128];
static unsigned ggms=1,barFlags=4;
static int32_t failDeleteOffset=-1;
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
	if (off==0x50) return ggms<<6;
	if (off==0x10) return kBar|barFlags;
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
	mapLengths[maps]=n;
	mapPermissions[maps]=perm;
	switch (off) {
		case 0x22000: *out=regs[0]; break;
		case 0x101000: *out=regs[1]; break;
		case 0xa000: *out=regs[2]; break;
		case 0x4000: *out=regs[5]; break;
		case 0xb000: *out=regs[6]; break;
		case 0x130000: *out=regs[3]; break;
		case 0: *out=regs[4]; break;
		default:
			assert(off>=kGen12GttOffset && off+n<=kGen12BarBytes && !(off&4095));
			*out=table;
			break;
	}
	assert(n<=sizeof(table));
	if (nullMapOffset==int32_t(off)) *out=nullptr;
	++liveMaps;
	return ++maps;
}
status_t delete_area(area_id a)
{
	assert(a>0 && liveMaps && unsigned(a)<=maps);
	if (failDeleteOffset==int32_t(mapOffsets[unsigned(a)-1])) return -72;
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
// Synthetic aperture. The ownership callbacks are the very same gates
// used by discover and by the last check before each PTE store.
struct Window {
	unsigned held=0,exclusive=0,loseAt=0,enters=0,leaves=0;
	uint64_t* changed=nullptr;
	uint64_t* revokeAfterStore=nullptr;
	uint64_t changedValue=0x2000;
	unsigned changeAt=0,refuseLeave=0,lateReads=0;
	bool onLeave=false;
	void change()
	{
		*changed=changedValue; // external word, never ours
		changed=nullptr;
	}
	enum Action { Normal, BusyAfter, MissingAfter, LostAfter } action=Normal;

	static bool powerOk(void* p,uint64_t epoch)
	{
		auto& w=*static_cast<Window*>(p);
		if (w.revokeAfterStore && *w.revokeAfterStore==w.changedValue) {
			w.revokeAfterStore=nullptr;
			assert(mprotect(table,sizeof table,PROT_NONE)==0);
			return false;
		}
		if (w.lateReads && w.leaves==w.changeAt && !--w.lateReads) w.change();
		return ++w.held!=w.loseAt && awake(nullptr,epoch);
	}
	static bool bcsOk(void* p,uint64_t epoch)
	{
		auto& w=*static_cast<Window*>(p);
		assert(epoch==17);
		if (++w.exclusive==2) {
			auto* r=reinterpret_cast<uint32_t*>(regs[0]);
			if (w.action==LostAfter) return false;
			if (w.action==BusyAfter) r[0x09c/4]=0;
			if (w.action==MissingAfter) r[0x09c/4]=UINT32_MAX;
		}
		return true;
	}
	static bool pin(void* p,uint64_t epoch,bool)
	{
		auto& w=*static_cast<Window*>(p);
		assert(epoch==17 && w.enters==w.leaves);
		++w.enters;
		if (w.changed && !w.onLeave && !w.lateReads && (!w.changeAt || w.changeAt==w.enters))
			w.change();
		return true;
	}
	static bool unpin(void* p,uint64_t epoch,bool)
	{
		auto& w=*static_cast<Window*>(p);
		assert(epoch==17 && w.enters==w.leaves+1);
		++w.leaves;
		if (w.onLeave && w.leaves==w.changeAt) w.change();
		return w.leaves!=w.refuseLeave;
	}
};

// The same MMIO methods operate on a split mapping and the last usable
// word below 4 GiB. Keep deliberate retention isolated from the parent.
static void faultTests(NativeGpuMmio& m,Window& w,const GgttPlan& plan,GgttSpan screen,
	uint64_t* first,const unsigned (&positions)[7],const uint64_t (&words)[7])
{
	enum Fault { Install, PartialZero, PartialForeign, Hws, Cursor,
		FirstPort, SecondPort, ThirdPort, FourthPort, Load, Retry, NoRead,
		LastStore, BeforeFlush, AfterFlush, LateInstall, LostInstall, LostClear, End };
	auto* r=reinterpret_cast<uint32_t*>(regs[0]);
	auto& flush=reinterpret_cast<uint32_t*>(regs[1])[8/4];
	constexpr unsigned ports[]={0x22518,0x2251c,0x22510,0x22514,0x22550};
	const uint32_t values[]={0,0,uint32_t(plan.context.offset)|0x11d,0x60000020,1};
	const auto b=m.broker();
	for (unsigned fault=Install;fault<End;++fault) {
		for (unsigned slot=0;slot<7;++slot) {
			const auto child=fork(); assert(child>=0);
			if (!child) {
				w={};
				flush=0;
				auto& target=first[positions[slot]];
				const auto reserve=[&] { return m.reserve(plan,screen,nullptr,0,words); };
				const auto check=[&](unsigned n) {
					for (unsigned i=0;i<7;++i)
						assert(first[positions[i]]==(i<n ? words[i]:0));
				};
				const char* phase="pte_restore";
				uint64_t previous=0;
				if (fault==Install) {
					// Before the second store, lose the ring or acquire a
					// foreign word (even an exact copy of our intended PTE).
					w.changed=&target; w.changeAt=2;
					w.changedValue=slot ? words[slot]:0;
					assert(reserve()==GgttInstall::CleanupRequired && w.enters==2 && !flush);
					phase="pte_owner";
					previous=slot ? 0:words[0];
				} else if (fault<=PartialForeign) {
					// A refused leave can follow a posted, verified store.
					const unsigned n=fault==PartialZero ? slot+1:1;
					w.refuseLeave=n;
					assert(reserve()==GgttInstall::CleanupRequired && !flush);
					check(n);
					previous=target;
					target=w.changedValue=fault==PartialZero ? 0:UINT64_MAX;
					assert(!m.restore() && !flush);
				} else if (fault==LateInstall) {
					w.changed=&target; w.changedValue=0;
					w.changeAt=8; w.lateReads=7*4;
					assert(reserve()==GgttInstall::CleanupRequired && flush==1);
					phase="pte_owner";
					previous=words[slot];
				} else if (fault==LostInstall || fault==LostClear) {
					if (fault==LostClear) {
						assert(reserve()==GgttInstall::Installed);
						flush=0;
					} else phase="pte_owner";
					// The store reached the mapping but no readback was
					// permitted. A later matching word proves no ownership.
					w.revokeAfterStore=&target;
					w.changedValue=fault==LostClear ? 0:words[slot];
					if (fault==LostClear) assert(!m.restore());
					else assert(reserve()==GgttInstall::CleanupRequired);
					assert(!w.revokeAfterStore && !flush);
					assert(mprotect(table,sizeof table,PROT_READ|PROT_WRITE)==0);
					previous=w.changedValue;
				} else {
					assert(reserve()==GgttInstall::Installed && flush==1);
					check(7);
					w={}; flush=0;
					if (fault<=Load) {
						const auto old=r[0x80/4];
						const auto cursor=r[0x3a0/4]&65535;
						previous=target;
						w.changed=&target;
						w.changeAt=fault-Hws+1;
						w.changedValue=UINT64_MAX;
						if (fault<=Cursor) {
							assert(!m.bindEngine() && m.detachEngine());
							assert(r[0x80/4]==old && (r[0x3a0/4]&65535)==cursor);
							phase="pte_bind";
						} else {
							assert(m.bindEngine());
							for (unsigned port:ports) r[(port-0x22000)/4]=UINT32_MAX;
							const unsigned last=fault-FirstPort;
							for (unsigned j=0;j<=last;++j) {
								assert(b.write32(b.cookie,ports[j],values[j])==(j<last));
								assert(r[(ports[j]-0x22000)/4]==(j<last?values[j]:UINT32_MAX));
							}
							assert(!b.write32(b.cookie,ports[last],values[last]));
							assert(r[0x550/4]==UINT32_MAX);
							phase=fault==Load ? "pte_load":"pte_descriptor";
						}
					} else if (fault==Retry || fault==NoRead) {
						// Only own, posted and checked zeroes allow a retry.
						w.refuseLeave=slot+1;
						assert(!m.restore() && !flush && !m.mappingFault());
						check(6-slot);
						if (fault==NoRead) {
							w.loseAt=w.held+1;
							assert(mprotect(table,sizeof table,PROT_NONE)==0);
							assert(!m.restore() && !flush && m.close()==B_BUSY);
							assert(mprotect(table,sizeof table,PROT_READ|PROT_WRITE)==0);
							check(6-slot);
						}
						assert(m.restore() && flush==1 && w.enters==8 && w.leaves==8);
						check(0);
						assert(m.close()==B_OK && !liveMaps && !pciRefs);
						_exit(0);
					} else {
						// A foreign writer has reintroduced an earlier PTE.
						// A final invalidate cannot prove that the words stayed clear.
						w.changed=&target; w.changedValue=words[slot];
						w.changeAt=fault==LastStore ? 7:8;
						w.onLeave=fault==LastStore;
						// Four live checks per current() in the last verification
						// pass. Mutate after the last volatile read, before return.
						if (fault==AfterFlush) w.lateReads=7*4;
						assert(!m.restore() && flush==unsigned(fault==AfterFlush));
					}
				}
				assert(!w.changed && m.mappingFault() && !strcmp(m.mappingFault(),phase));
				assert(target==w.changedValue);
				target=previous; // a later matching value cannot repair a gap
				const unsigned calls=w.enters;
				assert(!m.restore() && !m.restore() && m.close()==B_BUSY);
				assert(!strcmp(m.mappingFault(),phase) && w.enters==calls && w.leaves==calls);
				assert(liveMaps==3 && pciRefs==1 && target==previous);
				_exit(0);
			}
			int status=0;
			assert(waitpid(child,&status,0)==child);
			if (!WIFEXITED(status) || WEXITSTATUS(status)) {
				fprintf(stderr,"TL04 MMIO fault=%u slot=%u GGTT=%llx failed\n",
					fault,slot,(unsigned long long)plan.context.offset);
				assert(false);
			}
		}
	}
	printf("PASS TL04 MMIO %u phases x 7 words, context=%llx, guarded ports, partial setup, rollback, final flush\n",
		unsigned(End),(unsigned long long)plan.context.offset);
}

static void windowTests()
{
	Window w;
	NativeGpuMmio m({&w,Window::powerOk,Window::bcsOk,Window::pin,Window::unpin});
	constexpr uint64_t end=UINT64_C(1)<<32;
	constexpr GgttSpan high{end-512*4096,512*4096},screen{0,4800*1920};
	constexpr GgttSpan cross{high.offset-4096,512*4096};
	constexpr uint64_t words[]={0x100001,0x102001,0x104001,0x106001,0x108001,0x10a001,0x10c001};
	auto* pte=reinterpret_cast<uint64_t*>(table);
	auto* r=reinterpret_cast<uint32_t*>(regs[0]);
	r[0x09c/4]=0x200;
	r[0x29c/4]=8;
	bool clear[512]{};
	GgttDiscovery d{};
	GgttPlan plan{};
	const auto full=[&](GgttProbe why,unsigned n,unsigned zeros,unsigned occupied,
		unsigned longest,unsigned missing=0,unsigned unstable=0,unsigned metadata=0) {
		assert(d.reason==why && d.checked==n && d.zero==zeros && d.occupied==occupied);
		assert(d.longest==longest && d.unavailable==missing && d.unstable==unstable);
		assert(d.metadata==metadata && metadata<=occupied && n==zeros+occupied+missing+unstable);
		assert(d.name() && *d.name());
	};
	const auto scan=[&](GgttSpan range) { return m.discover(17,range,clear,512,&d); };
	const auto layout=[&](GgttSpan range) {
		return planGgtt(range,screen,nullptr,0,clear,512,plan);
	};
	assert(d.reason==GgttProbe::NotRun && !strcmp(d.name(),"not_run"));
	// Same production comparison for each of the two volatile samples.
	uint32_t run=0;
	bool slot=true;
	assert(!d.sample(0,1,run,slot) && !slot);
	full(GgttProbe::PteChanging,1,0,0,0,0,1);
	d={};
	assert(!d.sample(0,UINT64_MAX,run,slot) && !slot);
	full(GgttProbe::PteUnavailable,1,0,0,0,1);
	const unsigned start=maps;
	assert(m.open(17,high)==B_BAD_DATA && maps==start && !pciRefs); // 2 MiB GGTT
	ggms=3;
	assert(m.open(17,{high.offset,high.bytes+4096})==B_NOT_ALLOWED && maps==start);
	assert(m.open(17,high)==B_OK && maps==start+3);
	assert(mapOffsets[start]==kGen12BarBytes-4096 && mapLengths[start]==4096);
	memset(table,0,sizeof table);
	w={};
	assert(scan(high) && layout(high));
	full(GgttProbe::Ready,512,512,0,512);
	// Two engine samples bracketing the scan, 16 chunks, no report rereads.
	assert(w.held==20 && w.exclusive==2 && !w.enters);
	assert(!m.discover(17,high,clear,513,&d));
	full(GgttProbe::Bounds,0,0,0,0);
	assert(!m.discover(18,high,clear,512,&d));
	full(GgttProbe::OwnerLost,0,0,0,0);
	assert(!scan(cross));
	full(GgttProbe::Bounds,0,0,0,0);
	assert(w.held==20 && w.exclusive==2 && !w.enters);
	for (unsigned i=0;i<512;++i) pte[i]=1;
	assert(scan(high) && !layout(high));
	full(GgttProbe::NoContext,512,0,512,0);
	for (unsigned i=0;i<512;++i) pte[i]=2;
	assert(scan(high) && !layout(high));
	full(GgttProbe::NoContext,512,0,512,0,0,0,512);
	for (unsigned i=0;i<512;++i) pte[i]=(i%4==3);
	assert(scan(high) && !layout(high));
	full(GgttProbe::NoContext,512,384,128,3);
	for (unsigned i=0;i<512;++i) pte[i]=(i>=6);
	assert(scan(high) && !layout(high));
	full(GgttProbe::NoExtras,512,6,506,6);
	pte[6]=0;
	assert(scan(high) && layout(high));
	full(GgttProbe::Ready,512,7,505,7);
	memset(table,0,sizeof table);
	pte[450]=UINT64_MAX;
	assert(!scan(high));
	full(GgttProbe::PteUnavailable,451,450,0,450,1);
	pte[450]=0;
	r[0x09c/4]=0;
	assert(!scan(high)); full(GgttProbe::EngineBusyBefore,0,0,0,0);
	r[0x09c/4]=UINT32_MAX;
	assert(!scan(high)); full(GgttProbe::EngineUnavailableBefore,0,0,0,0);
	r[0x09c/4]=0x200;
	w={}; w.action=Window::BusyAfter;
	assert(!scan(high)); full(GgttProbe::EngineBusyAfter,512,512,0,512);
	r[0x09c/4]=0x200;
	w={}; w.action=Window::MissingAfter;
	assert(!scan(high)); full(GgttProbe::EngineUnavailableAfter,512,512,0,512);
	r[0x09c/4]=0x200;
	w={}; w.action=Window::LostAfter;
	assert(!scan(high)); full(GgttProbe::OwnerLost,512,512,0,512);
	w={}; w.loseAt=4;
	assert(!scan(high)); full(GgttProbe::OwnerLost,32,32,0,32);
	assert(!w.enters && m.close()==B_OK && !pciRefs && !liveMaps);
	assert(!scan(high)); full(GgttProbe::Invalid,0,0,0,0);
	puts("PASS TL03 GGTT 7 layouts, owner loss, BCS0 before/after, unstable and unavailable samples");

	// The requested first PTE is the last word of the first page. The
	// context crosses a 32-word read boundary. Reserve actual non-adjacent
	// extras, including both endpoints of the lease. Neither mapped margin
	// grants access. All addresses and pages here are synthetic.
	w={};
	const unsigned next=maps;
	assert(m.open(17,cross)==B_OK && mapOffsets[next]==kGen12BarBytes-8192
		&& mapLengths[next]==8192);
	for (unsigned i=0;i<1024;++i) pte[i]=0x1000;
	auto* const first=pte+511;
	const unsigned available[]={0,120,511,30,31,32,33};
	for (unsigned i:available) first[i]=0;
	assert(scan(cross) && layout(cross));
	full(GgttProbe::Ready,512,7,505,4,0,0,505);
	assert(plan.context.offset==cross.offset+30*kGpuPage);
	auto outside=plan;
	first[-1]=0;
	outside.ring.offset=cross.offset-kGpuPage;
	assert(m.reserve(outside,screen,nullptr,0,words)==GgttInstall::Refused && !w.enters);
	first[512]=0;
	outside.ring.offset=cross.offset+cross.bytes;
	assert(m.reserve(outside,screen,nullptr,0,words)==GgttInstall::Refused && !w.enters);
	first[511]=2;
	assert(m.reserve(plan,screen,nullptr,0,words)==GgttInstall::Refused && !w.enters);
	first[511]=0;
	faultTests(m,w,plan,screen,first,available,words);
	assert(m.reserve(plan,screen,nullptr,0,words)==GgttInstall::Installed);
	for (unsigned i=0;i<7;++i) assert(first[available[i]]==words[i]);
	assert(m.restore() && w.enters==16 && w.enters==w.leaves);
	for (unsigned i:available) assert(!first[i]);
	assert(!first[-1] && !first[512]);
	assert(m.close()==B_OK && !liveMaps && !pciRefs && maps==deletes);
	puts("PASS TL03 highest GGTT page + split PTE mapping, precise lease, fragmented extras, recheck and restore");

	memset(table,0,sizeof table);
	for (unsigned i=0;i<3;++i) {
		failMapOffset=int32_t(mapOffsets[next+i]);
		assert(m.open(17,cross)==-71 && !liveMaps && !pciRefs && maps==deletes);
		assert(!scan(cross));
		failMapOffset=-1;
		assert(m.open(17,cross)==B_OK && scan(cross));
		failDeleteOffset=int32_t(mapOffsets[next+i]);
		assert(m.close()==-72 && liveMaps==i+1 && pciRefs==1);
		assert(!scan(cross) && !m.prepareEngine() && m.open(17,high)==B_BUSY);
		failDeleteOffset=-1;
		assert(m.close()==B_OK && !liveMaps && !pciRefs && maps==deletes);
	}
	assert(m.open(17,high)==B_OK && scan(high) && layout(high));
	const unsigned edge[]={0,120,401,508,509,510,511};
	for (unsigned i=0;i<512;++i) pte[i]=2;
	for (unsigned i:edge) pte[i]=0;
	assert(scan(high) && layout(high) && plan.context.offset+plan.context.bytes==end);
	faultTests(m,w,plan,screen,pte,edge,words);
	memset(table,0,sizeof table);
	assert(scan(high) && layout(high));
	// Interpose at the write guard itself, after reservation validated
	// the word but before the volatile store. Neither a new claim nor an
	// unrelated word observed in rollback may be overwritten.
	for (unsigned recovery=0;recovery<3;++recovery) {
		const pid_t child=fork(); assert(child>=0);
		if (!child) {
			w={};
			if (recovery!=1) {
				// Even a matching encoding is not ours without a store.
				if (recovery==2) w.changedValue=words[0];
				w.changed=&pte[4]; // ring, first store
				assert(m.reserve(plan,screen,nullptr,0,words)==GgttInstall::CleanupRequired);
				assert(pte[4]==w.changedValue && w.enters==1);
			} else {
				assert(m.reserve(plan,screen,nullptr,0,words)==GgttInstall::Installed);
				w.changed=&pte[3]; // context tail, first reverse store
			}
			assert(!m.restore() && m.close()==B_BUSY && pciRefs==1 && liveMaps==3);
			assert(pte[recovery==1?3:4]==w.changedValue && w.enters==w.leaves && !w.changed);
			_exit(0);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0);
	}
	assert(m.close()==B_OK && !liveMaps && !pciRefs && maps==deletes);
	ggms=1;
	puts("PASS TL03 3 failed maps, 3 partial closes, reopen, guarded install and recovery drift retained");
}

// Exercise managed mode on the real consumer independently of the
// provider. No generic PTE mapping may precede the validated offer.
static void windowAuthority()
{
	for (unsigned i=0;i<27;++i) {
		const pid_t child=fork();
		assert(child>=0);
		if (!child) {
			static unsigned fault=i;
			static uint64_t began;
			static bool claimed;
			static bool held=true;
			const GgttSpan limit{127*kLeaseWindow,kLeaseWindow};
			GgttSpan active{0,4800*1920}, span=limit;
			const GgttSpan bad{UINT64_MAX,4096};
			NativeGpuMmio m({nullptr,awake,awake,enter,leave});
			m.requireWindowOwner();
			assert(m.open(17,limit)==B_OK && maps==2);
			assert(mapOffsets[0]==0x22000 && mapOffsets[1]==0x101000);
			GgttProvider grant{
				[](uint64_t e,uint64_t bar,uint32_t ggc,GgttSpan limit,GgttSpan active,GgttOffer& o) {
					assert(e==17 && bar==kBar && ggc==64);
					began=timeNow; // first sample immediately precedes offer()
					if (fault>=23) {
						assert(o.until==began+400000);
						o.epoch=e; o.serial=1; o.count=1; o.index[0]=126;
						o.allocation="issued"; o.inventory=512; o.eligible=7;
                        o.scan.zero=7; o.scan.present=505; o.scan.guard=1; o.scan.excluded=504;
                        o.scan.finalFree=o.scan.finalSpan=o.scan.finalZero=7;
                        o.scan.repeated=510; o.scan.maxRepeat=505;
						for (unsigned k=0;k<7;++k) o.slots[k]=(k+4)%7;
						o.remainingUs=400000;
						assert(validOffer(o,e,limit,active));
						if (fault==23) --o.until;
						if (fault==24) ++o.until;
						if (fault==25) o.remainingUs=0;
						if (fault==26) o.remainingUs=400001;
						return true;
					}
					o={17,2,{127,126}};
					switch (fault) {
						case 1: o.epoch=18; break;
						case 2: o.count=0; break;
						case 3: o.count=9; break;
						case 4: o.index[1]=127; break;
						case 5: o.index[0]=128; break;
						case 6: o.index[1]=7; break;
						case 7: o.index[1]=UINT16_MAX; break;
					}
					return true;
				},
				[](uint64_t e,GgttSpan w,uint64_t at,void** out) {
					assert(e==17 && w.offset==127*kLeaseWindow);
					assert(at==kBar+kGen12GttOffset+127*4096);
					return map_physical_memory("mock",at,4096,B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,
						B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA,out);
				},
				[](uint64_t,GgttSpan,GgttSpan,const GgttPlan&) {
					claimed=fault!=12;
					// The mock clock advances one microsecond on its next read.
					if (fault==18) timeNow=began+399998;
					if (fault==19) timeNow=began+399999;
					if (fault==20) timeNow=began+409999;
					if (fault==21) timeNow=began-1; // regression relative to last sample
					if (fault==22) timeNow=began+400000;
					return claimed;
				},
				[](uint64_t,GgttSpan,const GgttPlan&) { return held; }};
			if (i==8) active={126*kLeaseWindow,4096}; // bad second entry invalidates whole list
			if (i==9) ++span.offset;
			if (i==10) --span.bytes;
			if (i==13) nullMapOffset=kGen12GttOffset+127*4096;
			WindowTrace t{};
			GgttDiscovery s{};
			GgttPlan plan{};
			bool clear[4096]{};
			const auto choose=[&] {
				return m.chooseWindow(17,span,active,i==11?&bad:nullptr,i==11,
					i?&grant:nullptr,clear,s,t,plan);
			};
			const auto error=choose();
			if (i<12) assert(error && !t.tried && maps==2 && !s.checked);
			else if (i<14) assert(error && t.tried==1 && !t.selected && maps==3);
			else if (i>=23) {
				assert(error && !strcmp(error,"search_deadline") && !strcmp(t.skip,"deadline"));
				assert(!t.tried && !t.selected && !claimed && !s.checked && maps==2);
			}
			else if (i>=19) {
				assert(claimed && t.tried==1 && t.selected==127 && maps==3 && !strcmp(t.skip,"none"));
				assert(error && !strcmp(error,"search_deadline") && !strcmp(t.reserve,"held"));
				assert(!m.originals(17));
				auto b=m.broker();
				BcsLease lease{};
				lease.cookie=17;
				assert(!b.stillOwned(b.cookie,lease,{},plan));
			}
			else {
				assert(!error && maps==3 && t.selected==127 && s.checked==512);
				assert(m.originals(17) && !m.originals(18));
				auto b=m.broker();
				BcsLease lease{};
				lease.cookie=17;
				assert(b.stillOwned(b.cookie,lease,{},plan));
				if (i==14 || i==18) held=false;
				if (i==15) ++lease.cookie;
				if (i==16) plan.hwsp.offset+=4096;
				if (i==17) {
					assert(choose() && maps==3);
					ggms=2;
				}
				assert(!b.stillOwned(b.cookie,lease,{},plan));
			}
			assert(!gate.installed && !gate.loads && m.close()==B_OK && maps==deletes && !pciRefs);
			_exit(0);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0);
	}
	puts("PASS TL05 MMIO 18/18 malformed grants, closed selection, generation and plan");
	puts("PASS TL post-96 GGTT claim time 5/5 (399999, 400000, 400001, 410000 us, clock regression)");
	puts("PASS TL08 4/4 shifted deadlines and invalid remainders refused before PTE mapping");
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
	windowAuthority();
	NativeGpuMmio incomplete({nullptr,awake,awake});
	assert(incomplete.open(17,allowed)==B_NOT_ALLOWED && !maps && !pciRefs);
	foreign=true;
	assert(mmio.open(17,allowed)==B_BAD_DATA && !maps && !pciRefs);
	foreign=false;
	barFlags=12;
	assert(mmio.open(17,allowed)==B_BAD_DATA && !maps && !pciRefs);
	barFlags=4;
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
	assert(!mmio.markRetired()); // idle indication without EQ-invalid is insufficient
	engine[0x234/4]=1;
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

	windowTests();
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
