// SPDX-License-Identifier: MIT
// Real NativeCopySession through MMIO, CopyJob, completion and stop.
// Only the OS, platform/DMA owner and the device are simulated here.
#include "mock.h"
#include <PCI.h>
#include "NativeCopySession.h"
#include "NativeCache.h"
#include "ScanoutGgtt.h"
#include <cassert>
#include <cstdio>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
using namespace n150_copy;

namespace {
constexpr uint64_t kBar=0x40000000,kEpoch=71,kHost=0x3000000,kDevice=0x5000000;
constexpr size_t kPages=kPageCount+kGlobalPages,kBytes=kPages*kGpuPage;
static unsigned layout;
static GgttSpan kAllowed{0x1000000,7*4096};
constexpr GgttSpan kScreen{0,4800*1920};
constexpr uint32_t ports[]{0x22518,0x2251c,0x22510,0x22514,0x22550};
constexpr DmaRange denied{0x80000000,4800*1920};
constexpr Pattern paired{false,0x71a4d639,true,true};
enum Scenario {
	Good, BadCopy, BadFill, BeforeSubmit, BeforeLoad, DuringLoad, AfterLoad,
	Between, BetweenNoReceipt, BetweenNoRead, AfterRetirement, DropRefused,
	DuringRetirement, AfterRetirementMismatch, BusyOwner, GracefulStop,
	AreaRetry, PciUncertain, ConfirmedLoad, Count
};
const char* names[]={
	"success","bad-copy","bad-fill","before-submit","before-load",
	"inside-load","after-load","between-copy-fill","no-receipt",
	"no-read-right","after-retirement","restore-refused",
	"lost-at-retirement","retired-mismatch","busy-other-owner","drain-at-stop",
	"area-retry","uncertain-put","confirmed-load"
};
static_assert(sizeof names/sizeof *names==Count);
// Hardware-independent loss of an installed PTE with epoch and power
// still valid. Each child owns its own emulated device and private mappings.
enum Drift { NoDrift, Bind, Prepared, FirstPort, AtLoad, Posted, Receipt, Restore, BeforeRestore, DriftEnd };
static Drift drift;
enum Expiry { NoExpiry, AtSubmit, LoadGuard, LoadBackstep, LoadExit,
	PollEntry, PixelSync, PanelProof, BeforeLimit, ExpiryEnd };
static Expiry expiry;
static bool rollbackBeforeBroker;
static uint64_t cutoff;
static unsigned slot,mode;
static const char* const reasons[]={nullptr,"pte_bind","pte_owner","pte_descriptor",
	"pte_load","pte_postload","pte_retirement","pte_restore","pte_restore"};
struct Model {
	unsigned submitEntries=0;
	uint64_t saved=0,changed=0;
	void changePte() {
		assert(!saved && slot<7 && installed==7 && ptes[slot] && ptes[slot]==prior[slot]);
		saved=ptes[slot];
		changed=mode==0 ? 0 : mode==1 ? UINT64_C(0x9000001) : UINT64_MAX;
		assert(saved!=changed);
		// prior[] only tracks driver writes in the simulator. The fault
		// is external and must never be charged as a driver store.
		ptes[slot]=prior[slot]=changed;
	}
	Scenario scenario=Good;
	uint64_t tick=0;
	CachePolicyDiagnostic diag{};
	alignas(4096) uint32_t bar[0x140000/4]{};
	alignas(4096) uint64_t ptes[512]{},prior[7]{};
	uint8_t* cpu=nullptr;
	uint8_t* gpu=nullptr;
	bool owner=false,parked=false,attached=false,active=false;
	bool poison=false,canRead=true,receipt=false,confirmed=false;
	unsigned depth=0,recoveryDepth=0,entered=0,exited=0;
	unsigned mmioMaps=0,mmioDeletes=0,pciRefs=0,dataDeletes=0;
	unsigned refusedDeletes=0,puts=0,maps=0,activations=0,restores=0,installed=0,removed=0;
	unsigned writes=0,loads=0,lastChecks=0,copies=0,fills=0,syncs=0,releases=0;
	int32_t first=0,cleanup=0;
	uint32_t& reg(unsigned at) { return bar[at/4]; }
	void revoke(bool retainRead=true) {
		poison=true;
		canRead=retainRead;
		if (!first) first=B_NOT_ALLOWED;
		if (!canRead && cpu) assert(mprotect(cpu,kBytes,PROT_NONE)==0);
	}
	bool enter(uint64_t e,bool recovery) {
		assert(owner && e==kEpoch);
		// In the production dispatcher, the last two broker checks follow
		// port 0 high and precede the LOAD store's own guard.
		if (!recovery && writes==4 && ++lastChecks==3 && scenario==BeforeLoad)
			revoke();
		if (!recovery && writes==4 && lastChecks==3) {
			if (expiry==LoadGuard) tick=cutoff-1;
			if (expiry==LoadBackstep) tick=0;
		}
		if (!saved && !recovery && drift==Bind && installed==7 && reg(0x101008)==1)
			changePte();
		if (!saved && !recovery && drift==FirstPort && submitEntries && depth==1
			&& ++submitEntries==5) changePte(); // 3 owner checks, first port guard
		if (!saved && !recovery && drift==AtLoad && writes==4 && lastChecks==3)
			changePte(); // inside the guard, after the last broker check
		if (!saved && recovery && drift==Restore && confirmed && reg(0x22080)==0x24000
			&& (reg(0x223a0)&65535)==0x303) changePte();
		if (recovery ? !canRead : poison) return false;
		++depth; ++entered;
		if (recovery) ++recoveryDepth;
		if (!recovery && writes==4 && lastChecks==3 && scenario==DuringLoad)
			revoke(); // pin already granted, only this operation can finish
		return true;
	}
	bool leave(uint64_t e,bool recovery) {
		assert(owner && e==kEpoch && depth && (!recovery || recoveryDepth));
		// Observe the hardware words at each store boundary, including the
		// two zero descriptors. A final zero PTE proves no write count.
		for (unsigned i=0;i<7;++i) {
			if (ptes[i]==prior[i]) continue;
			if (recovery) { assert(!ptes[i] && prior[i]); ++removed; }
			else { assert(!prior[i] && ptes[i]); ++installed; }
			prior[i]=ptes[i];
		}
		if (writes<5 && reg(ports[writes])!=0xffffffffu) {
			assert(!recovery && active && depth>=2 && installed==7);
			if (++writes==5) {
				assert(reg(ports[4])==1 && cpu && gpu && !loads);
				++loads;
				if (expiry==LoadExit) tick=cutoff-1;
				reg(0x22234)=8; // ELSQ active
				// Separate aliases. The driver cannot write these pages from
				// LOAD onward, even if the device continues after revocation.
				assert(mprotect(cpu,kBytes,PROT_READ)==0);
				if (drift==Posted) changePte();
				if (scenario==AfterLoad) revoke();
			}
		}
		if (!saved && recovery && drift==BeforeRestore && confirmed && reg(0x22080)==0x24000
			&& (reg(0x223a0)&65535)==0x303) changePte();
		if (recovery) --recoveryDepth;
		--depth; ++exited;
		if (scenario==ConfirmedLoad && loads && !depth && !recovery) revoke();
		if ((scenario==AfterRetirement || scenario==AfterRetirementMismatch)
			&& recovery && !depth && dataDeletes)
			revoke(false);
		return recovery ? canRead : !poison;
	}
	DmaLeaseResult acquire() {
		if (owner) return DmaLeaseResult::Busy;
		owner=true;
		return DmaLeaseResult::Ready;
	}
	uint64_t epoch() const { return owner?kEpoch:0; }
	// A stable device identity alone cannot grant permission to read.
	bool verify(uint64_t e) const { return owner && e==kEpoch; }
	CopyMemoryPolicy policy(uint64_t e) const {
		assert(verify(e));
		return {{&denied,1,kVaLimit},{&denied,1,kVaLimit}};
	}
	bool release() {
		assert(owner && !active && !attached && !depth && canRead);
		assert(!cpu && !pciRefs && mmioMaps==mmioDeletes);
		owner=false; ++releases; return true;
	}
	bool parkForCachePolicy() {
		assert(owner && !active && !parked && depth);
		parked=true; return true;
	}
	bool cachePolicyParked() const { return parked && owner; }
	bool unparkAfterCachePolicy() { assert(parked); parked=false; return true; }
	int32_t nativeStatus() const { return first; }
	void reportFailure(uint32_t,uint32_t,int32_t s) { if (!first) first=s; }
	void reportCleanup(int32_t s) { cleanup=s; }
	void reportCachePolicy(uint64_t e,const CachePolicyDiagnostic& d) {
		assert(e==kEpoch && validCachePolicyDiagnostic(d)); diag=d;
	}
	static Model& get(void* p) { return *static_cast<Model*>(p); }
	static bool map(void* p,uint64_t pa,uint64_t& va) {
		auto& x=get(p);
		assert(x.attached && !x.active && pa==kHost+x.maps*kGpuPage);
		va=kDevice+x.maps++*kGpuPage;
		return true;
	}
	DmaOwner callbacks() {
		return {this,[](void* p) {
				auto& x=get(p);
				if (!x.owner || x.poison || x.attached) return false;
				x.attached=true; return true;
			},map,[](void* p) {
				auto& x=get(p);
				if (layout==8 || layout==9) {
					assert(x.attached && !x.active && x.canRead && !x.installed);
					assert(x.first==B_NO_MEMORY); // latched before unwinding
					if (layout==9) return false;
					x.attached=false; return true;
				}
				assert(x.attached && x.active && x.canRead && x.removed==7);
				assert(!x.loads || (x.confirmed && x.receipt && x.syncs==3));
				if (x.scenario==DropRefused) return false;
				x.active=x.attached=false; ++x.restores; return true;
			},[](void* p) {
				auto& x=get(p);
				return x.active && x.canRead && (!x.poison || x.recoveryDepth);
			},[](void* p) {
				auto& x=get(p);
				assert(x.maps==kPages && x.attached && !x.active);
				x.active=true; ++x.activations; return true;
			}};
	}
	uint8_t* device(uint64_t va) {
		assert(active && gpu && va>=kDevice && va<kDevice+kBytes);
		return gpu+(va-kDevice);
	}
	uint32_t* global(uint64_t offset) {
		assert(!(offset&4095) && offset>=kAllowed.offset && offset<kAllowed.offset+kAllowed.bytes);
		const auto pte=ptes[(offset-kAllowed.offset)/4096];
		assert((pte&4095)==1);
		return reinterpret_cast<uint32_t*>(device(pte&~UINT64_C(4095)));
	}
	uint8_t* payload(uint64_t root,uint64_t offset,bool write) {
		assert((offset&4095)+kPairedBytes<=4096);
		for (int shift=39;shift>=12;shift-=9) {
			auto* page=reinterpret_cast<uint64_t*>(device(root));
			const auto entry=page[(offset>>shift)&511];
			assert((entry&1) && (!write || (entry&2)));
			root=entry&~UINT64_C(4095);
		}
		return device(root)+(offset&4095);
	}
	void execute(NativeCopySession& session) {
		assert(writes==5 && loads==1 && active && cpu && gpu && installed==7);
		const auto* context=global((reg(0x22510)&0xfffff000u)+4096);
		const uint64_t root=uint64_t(context[0x31])<<32|context[0x33];
		const auto* ring=global(context[9]);
		assert(context[7]==208 && ring[12]==0x50800008 && ring[22]==0x13000002
			&& ring[26]==0x54300005 && ring[36]==0x13000002 && ring[40]==0x13004002);
		auto address=[&](unsigned i){return (uint64_t(ring[i+1])<<32)|ring[i];};
		const auto* src=payload(root,address(20),false);
		auto* dst=payload(root,address(16),true);
		auto* color=payload(root,address(30),true);
		assert(dst+kPairedBytes<color && (ring[15]&0xffff)*4==kPairedBytes && ring[15]==ring[29]);
		memcpy(dst,src,kPairedBytes);
		++copies;
		if (scenario==BadCopy || scenario==AfterRetirementMismatch) dst[19]^=1;
		if (scenario==Between || scenario==BetweenNoReceipt || scenario==BetweenNoRead) {
			revoke(scenario!=BetweenNoRead);
			Check unused{Result::BadInput,0,0};
			assert(session.poll(unused)==(canRead?JobStatus::Pending:JobStatus::Quarantine));
			assert(!syncs && !dataDeletes && !removed && !restores && session.resident());
			assert(session.prepare(2,paired)==JobStatus::Blocked);
			assert(loads==1 && cpu && pciRefs==1 && active);
		}
		// The engine already sees BOTH packets. No second submit or invented
		// ability to retract Fill after an intervening emergency.
		for (size_t i=0;i<kPairedBytes;++i) color[i]=uint8_t(ring[32]>>(8*(i&3)));
		++fills;
		if (scenario==BadFill) color[27]^=1;
		auto* evidence=global(ring[1]);
		auto* hwsp=global(ring[41]&0xfffff000u);
		evidence[0]=ring[3]; evidence[1]=ring[7]; hwsp[0x100/4]=ring[43];
		const unsigned tag=(reg(0x22514)>>5)&0x7ff;
		if (scenario!=BetweenNoReceipt) {
			auto* csb=reinterpret_cast<uint64_t*>(hwsp)+kCsbRingOffset/8;
			csb[1]=1ULL|(3ULL<<3)|(uint64_t(tag)<<15)|(0x7ffULL<<47);
			csb[2]=(3ULL<<3)|(0x7ffULL<<15)|(uint64_t(tag)<<47);
			hwsp[kCsbTailOffset/4]=2;
			receipt=true;
		}
		reg(0x22234)=1;
	}
} m;

bool live(void*,uint64_t e) { return m.verify(e); }
bool power(void*,uint64_t e,DmaRange range) {
	m.reg(0xd84)=m.reg(0xa278)&1;
	m.reg(0x130044)=m.reg(0xa188)&1;
	return range.start==kBar && m.verify(e);
}
Preflight inspectOwner(void*,JobProof& p) {
	p={{0x8086,0x46d4,0x1e50,0x8039,0,kEpoch},
		{0,UINT64_C(0x600000000000011d),0x22510,0x22514,0x22518,0x2251c,0x22550},
		kAllowed,kScreen,nullptr,0,nullptr,0,{},0,layout!=6};
	return m.poison?Preflight::NoOwner:Preflight::Ready;
}
bool retirement(void*,uint64_t e) {
	assert(e==kEpoch && m.recoveryDepth && m.canRead && m.receipt && m.syncs==3);
	if (expiry==PanelProof) m.tick=cutoff-1;
	if (expiry==BeforeLimit) m.tick=cutoff-2;
	if (drift==Receipt) m.changePte();
	if (m.scenario==DuringRetirement) m.revoke(false);
	else m.confirmed=true;
	return true;
}
uint32_t config(int,int,int,unsigned off,unsigned) {
	switch (off) {
		case 0: return 0x46d48086;
		case 0x2c: return 0x80391e50;
		case 8: case 0x14:return 0;
		case 4: return 6;
		case 0x50: return (layout ? 3u:1u)<<6;
		case 0x10: return kBar|4;
		default: return UINT32_MAX;
	}
}
status_t deviceInfo(unsigned i,pci_info* p) {
	if (i) return B_BAD_DATA;
	*p={}; p->device=2;
	p->u.h0.base_registers[0]=kBar;
	p->u.h0.base_register_sizes[0]=kGen12BarBytes;
	return B_OK;
}
pci_module_info pci{{},config,deviceInfo};
}
bool gKernelShutdown=false;
int64_t system_time() { return ++m.tick; }
vm_page* vm_lookup_page(uint64_t) { return nullptr; }
status_t get_module(const char* name,module_info** out) {
	assert(!strcmp(name,B_PCI_MODULE_NAME) && !m.pciRefs);
	*out=&pci.info; ++m.pciRefs; return B_OK;
}
status_t put_module(const char* name) {
	assert(!strcmp(name,B_PCI_MODULE_NAME) && m.pciRefs==1 && !m.active);
	assert(++m.puts==1);
	if (m.scenario==PciUncertain) return B_BUSY;
	--m.pciRefs; return B_OK;
}
area_id map_physical_memory(const char*,uint64_t at,size_t size,unsigned spec,unsigned flags,void** out) {
	assert(size==4096 && spec==(B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY) && (flags&B_KERNEL_READ_AREA));
	const auto offset=at-kBar;
	if (offset==kGen12GttOffset+kAllowed.offset/4096*8) *out=m.ptes;
	else { assert(offset<sizeof m.bar); *out=m.bar+offset/4; }
	return ++m.mmioMaps;
}
area_id create_area(const char*,void** cpu,unsigned,size_t bytes,unsigned lock,unsigned flags) {
	assert(m.attached && !m.cpu && bytes==kBytes && lock==B_FULL_LOCK);
	if (layout==8 || layout==9) return B_NO_MEMORY;
	assert(flags==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
	int fd=memfd_create("N150 synthetic payload",MFD_CLOEXEC);
	assert(fd>=0 && ftruncate(fd,kBytes)==0);
	m.cpu=static_cast<uint8_t*>(mmap(nullptr,kBytes,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0));
	m.gpu=static_cast<uint8_t*>(mmap(nullptr,kBytes,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0));
	assert(m.cpu!=MAP_FAILED && m.gpu!=MAP_FAILED && m.cpu!=m.gpu);
	assert(!close(fd));
	*cpu=m.cpu;
	return 101;
}
status_t delete_area(area_id id) {
	if (id==101) {
		assert(!m.active && !m.attached && m.cpu && m.gpu && !m.dataDeletes);
		assert(!munmap(m.cpu,kBytes) && !munmap(m.gpu,kBytes));
		m.cpu=m.gpu=nullptr;
		++m.dataDeletes;
	} else {
		assert(id>0 && unsigned(id)==m.mmioMaps-m.mmioDeletes);
		if (m.scenario==AreaRetry && m.mmioDeletes==2 && !m.refusedDeletes) {
			++m.refusedDeletes;
			return B_BUSY;
		}
		++m.mmioDeletes;
	}
	return B_OK;
}
int32_t get_memory_map(const void* ptr,size_t bytes,physical_entry* out,int32_t count) {
	const auto offset=static_cast<const uint8_t*>(ptr)-m.cpu;
	assert(m.cpu && count==1 && bytes==4096 && offset>=0 && size_t(offset)<kBytes);
	*out={kHost+uint64_t(offset),bytes};
	return B_OK;
}
namespace n150_copy {
bool syncPinnedCpuPages(const DmaPage* pages,size_t count) {
	assert(pages && count && m.cpu && m.active && m.canRead);
	if (m.loads) {
		assert(m.reg(0x22234)==1 && m.recoveryDepth && m.fills==1);
		++m.syncs;
		if (expiry==PixelSync && m.syncs==3) m.tick=cutoff-1;
	}
	return true;
}
}

static void run(Scenario which)
{
	if (layout) kAllowed={0xfe00000,512*4096};
	m.scenario=which;
	m.reg(0x2209c)=0x200; m.reg(0x2229c)=8;
	m.reg(0x22080)=0x24000; m.reg(0x223a0)=0x303;
	for (auto port:ports) m.reg(port)=0xffffffffu;
	NativeCopySession session(dmaSession(m),{nullptr,power},{nullptr,live,live},
		{0x46d4,0,true,true,true,true,true},{nullptr,inspectOwner,retirement});
	if (which==BusyOwner) {
		m.owner=true;
		assert(session.start({kBar,kGen12BarBytes},kAllowed,{0x46d4,0,true})==B_BUSY);
		assert(session.stop()==B_OK && !session.resident() && m.owner && !m.releases && !m.mmioMaps);
		printf("PAIR PASS case=%s foreignOwner=1 release=0\n",names[which]);
		return;
	}
	assert(session.start({kBar,kGen12BarBytes},kAllowed,{0x46d4,0,true})==B_OK);
	session.traceBoot();
	if (layout==8 || layout==9) {
		const bool stuck=layout==9;
		const auto rc=session.prepare(1,paired);
		assert(rc==(stuck ? JobStatus::CleanupPending:JobStatus::StageFailed));
		assert(!strcmp(session.diagnostic().reason,"pin_area") && m.first==B_NO_MEMORY);
		assert(session.stop()==(stuck ? B_BUSY:B_OK));
		assert(!m.loads && !m.activations && !m.writes && !m.installed && !m.maps);
		assert(stuck==m.attached && session.resident()==stuck && m.releases==unsigned(!stuck));
		assert(m.first==B_NO_MEMORY && m.cleanup==(stuck ? B_BUSY:B_OK));
		printf("PAIR TL03 %u reason=pin_area LOAD=0 retained=%u\n",layout,unsigned(stuck));
		return;
	}
	if (layout>1) {
		for (unsigned i=0;i<512;++i) {
			uint64_t word=0;
			if (layout==2) word=0x1001;
			if (layout==3 && i%4==3) word=0x1000;
			if (layout==4 && i==1) word=UINT64_MAX;
			m.ptes[i]=word;
			if (i<7) m.prior[i]=word;
		}
		if (layout==5) m.reg(0x2209c)=0;
		if (layout==7) m.revoke();
		assert(session.prepare(1,paired)==JobStatus::Blocked);
		const auto& d=session.diagnostic();
		const auto& w=d.window;
		const char* reason=layout<4 ? "plan_ggtt" : layout<6 ? "discover"
			: layout==6 ? "native_color_fill":"prepare_enter";
		assert(d.reason && !strcmp(d.reason,reason));
		if (layout==2) assert(w.reason==GgttProbe::NoContext && !w.zero && w.occupied==512);
		if (layout==3) assert(w.reason==GgttProbe::NoContext && w.zero==384 && w.longest==3 && w.metadata==128);
		if (layout==4) assert(w.reason==GgttProbe::PteUnavailable && w.checked==2 && w.unavailable==1);
		if (layout==5) assert(w.reason==GgttProbe::EngineBusyBefore && !w.checked);
		if (layout==6) assert(w.reason==GgttProbe::Ready && w.zero==512);
		if (layout==7) assert(w.reason==GgttProbe::NotRun && !w.checked);
		assert(session.stop()==B_OK && session.stop()==B_OK && m.releases==1);
		assert(!m.diag.reason && m.diag.validFlags==0x1ffff && m.diag.selectedPat==3
			&& !m.activations && !m.writes && !m.loads && !m.maps && !m.installed);
		printf("PAIR TL03 %u reason=%s ggtt=%s checked=%u LOAD=0 release=1\n",
			layout,d.reason,w.name(),w.checked);
		return;
	}
	if (drift) {
		const auto prepared=session.prepare(1,paired);
		const auto deadline=m.tick+90000;
		JobStatus result=prepared;
		bool submitted=false;
		if (drift!=Bind) {
			assert(prepared==JobStatus::Ready && m.installed==7);
			if (drift==Prepared) m.changePte();
			m.submitEntries=1;
			result=session.submit(1,deadline);
			submitted=result==JobStatus::Submitted;
			if (drift>=Receipt) {
				assert(result==JobStatus::Submitted && m.loads==1);
				Check proof{Result::BadInput,0,0};
				assert(session.poll(proof)==JobStatus::Pending);
				m.execute(session);
				result=session.poll(proof);
			}
		}
		const auto* reason=session.diagnostic().reason;
		if (!slot && !mode)
			printf("TL04 phase=%u result=%u submitted_status=%d verified_status=%d words=%u LOAD=%u reason=%s\n",
				unsigned(drift),unsigned(result),submitted,result==JobStatus::Verified,
				m.writes-m.loads,m.loads,reason?reason:"none");
		assert(m.saved && m.ptes[slot]==m.changed);
		assert(m.loads==unsigned(drift>=Posted));
		assert(submitted==(drift>=Receipt));
		assert(m.writes==(drift<AtLoad ? 0u : drift==AtLoad ? 4u : 5u));
		if (drift==Bind) assert(m.reg(0x22080)==0x24000);
		const auto want=drift==Receipt ? JobStatus::Quarantine :
			drift>=FirstPort && drift<=Posted ? JobStatus::PublicationUncertain : JobStatus::CleanupPending;
		assert(result==want && reason && !strcmp(reason,reasons[drift]));
		assert(!m.removed && !m.dataDeletes && !m.mmioDeletes);
		// Even an external return to the staged value cannot repair
		// continuity of ownership for this attempt.
		m.ptes[slot]=m.prior[slot]=m.saved;
		const auto before=m.writes;
		assert(session.stop()==B_BUSY && session.stop()==B_BUSY && session.resident());
		assert(m.writes==before && m.owner && m.active && m.attached && m.cpu && m.pciRefs);
		assert(!m.depth && m.entered==m.exited && !m.removed && !m.dataDeletes && !m.mmioDeletes);
		assert(!m.releases && !m.restores);
		return;
	}
	assert(session.prepare(1,paired)==JobStatus::Ready && m.installed==7 && m.activations==1);
	if (layout==1) assert(session.diagnostic().window.zero==512);
	if (rollbackBeforeBroker) {
		// Owner timestamp precedes the broker. Roll back 5 ms before
		// dispatch without depending on an internal sample number.
		const uint64_t stamp=m.tick+5001;
		assert(session.submit(1,stamp+90000,stamp)==JobStatus::Cancelled);
		assert(!m.loads && !m.writes && m.removed==7 && m.dataDeletes==1);
		assert(session.stop()==B_OK && !m.active && !m.owner && m.releases==1);
		return;
	}
	if (expiry) {
		cutoff=m.tick+90000;
		if (expiry==AtSubmit) m.tick=cutoff-1;
		const auto submitted=session.submit(1,cutoff);
		Check proof{Result::BadInput,0,0};
		auto result=submitted;
		if (expiry>=PollEntry) {
			assert(submitted==JobStatus::Submitted && m.loads==1);
			if (expiry==PollEntry) m.tick=cutoff-1;
			else m.execute(session);
			result=session.poll(proof);
		}
		const auto expected=expiry==AtSubmit ? JobStatus::Cancelled
			: expiry<=LoadExit ? JobStatus::PublicationUncertain
			: expiry==BeforeLimit ? JobStatus::Verified:JobStatus::Quarantine;
		printf("TL04 deadline phase=%u result=%u words=%u LOAD=%u returned=%u\n",
			unsigned(expiry),unsigned(result),m.writes-m.loads,m.loads,m.removed);
		assert(result==expected && m.loads==unsigned(expiry>=LoadExit));
		assert(m.writes-m.loads==(expiry==AtSubmit?0u:4u));
		const bool retained=expiry!=AtSubmit && expiry!=BeforeLimit;
		if (retained) {
			assert(proof.result==Result::BadInput && !m.dataDeletes && !m.removed);
			assert(session.submit(1,m.tick+90000)!=JobStatus::Submitted);
			assert(session.poll(proof)==JobStatus::Quarantine && proof.result==Result::BadInput);
		}
		const auto stop=retained ? B_BUSY:B_OK;
		assert(session.stop()==stop && session.stop()==stop && session.resident()==retained);
		assert(m.loads==unsigned(expiry>=LoadExit) && !m.depth && m.entered==m.exited);
		assert(m.active==retained && m.owner==retained && m.removed==(retained?0u:7u));
		assert(m.dataDeletes==unsigned(!retained) && m.releases==unsigned(!retained));
		return;
	}

	if (which==BeforeSubmit) m.revoke();
	const uint64_t deadline=m.tick+20000;
	const auto submitted=session.submit(1,deadline);
	if (which==BeforeSubmit) assert(!strcmp(session.diagnostic().reason,"submit_enter"));
	Check proof{Result::BadInput,0,0};
	JobStatus result=submitted;
	if (which==BeforeSubmit) {
		assert(submitted==JobStatus::Cancelled && !m.writes && !m.loads);
	} else if (which==BeforeLoad || which==DuringLoad || which==AfterLoad) {
		// Once dispatch has touched ELSQ, no safe procedure is proved
		// for retracting a partially staged descriptor. Even with zero
		// observed LOADs the conservative outcome is no retry or reuse.
		assert(submitted==JobStatus::PublicationUncertain);
		assert(m.loads==unsigned(which!=BeforeLoad) && m.writes==4+m.loads);
		assert(m.reg(0x22550)==(which==BeforeLoad ? UINT32_MAX:1u));
		assert(session.submit(1,deadline)!=JobStatus::Submitted && m.loads==unsigned(which!=BeforeLoad));
		assert(!m.confirmed && !m.syncs && !m.dataDeletes && !m.removed);
	} else {
		assert(submitted==JobStatus::Submitted && m.loads==1 && m.writes==5);
		if (which==ConfirmedLoad) {
			assert(m.poison && session.prepare(2,paired)==JobStatus::Blocked);
			assert(m.loads==1 && !m.mmioDeletes && !m.dataDeletes);
		}
		assert(session.poll(proof)==JobStatus::Pending && !m.syncs && !m.dataDeletes);
		if (which==GracefulStop) {
			assert(session.stop()==B_BUSY && session.resident() && m.owner && m.active);
			assert(!m.releases && !m.mmioDeletes && !m.dataDeletes && !m.removed);
			assert(session.prepare(2,paired)==JobStatus::Blocked);
			assert(session.submit(2,deadline)==JobStatus::Blocked && m.loads==1);
		}
		m.execute(session);
		assert(m.copies==1 && m.fills==1 && m.loads==1);
		if (which==Good) {
			// A posted pair and CSB do not imply EQ invalid. Wait for
			// acknowledgement without retiring or repeating LOAD.
			m.reg(0x22234)=0;
			assert(session.poll(proof)==JobStatus::Pending && !m.confirmed && !m.removed);
			m.reg(0x22234)=1;
		}
		result=session.poll(proof);
		if (which==BetweenNoReceipt) {
			assert(result==JobStatus::Pending && !m.confirmed && !m.dataDeletes);
			m.tick=deadline;
			result=session.poll(proof);
		}
		if (which==BetweenNoReceipt || which==BetweenNoRead || which==DuringRetirement) {
			assert(result==JobStatus::Quarantine && proof.result==Result::BadInput && !m.confirmed);
			if (which==BetweenNoRead) assert(!m.syncs);
		} else {
			const bool badCopy=which==BadCopy || which==AfterRetirementMismatch;
			const auto expected=which==DropRefused?JobStatus::CleanupPending:
				(badCopy || which==BadFill)?JobStatus::Mismatch:JobStatus::Verified;
			printf("PAIR proof case=%s actual=%u expected=%u copy=%u fill=%u\n",names[which],
				unsigned(result),unsigned(expected),unsigned(proof.result),unsigned(proof.fillResult));
			assert(result==expected && m.confirmed && m.syncs==3);
			assert(proof.result==(badCopy?Result::WrongDestination:Result::Passed));
			assert(proof.fillResult==(which==BadFill?Result::WrongDestination:Result::Passed));
		}
	}
	if (which==AreaRetry) {
		assert(session.stop()==B_BUSY && session.resident() && m.owner && m.pciRefs==1);
		assert(m.mmioDeletes==2 && m.refusedDeletes==1 && !m.releases && !m.puts);
		assert(m.dataDeletes==1 && !m.active && m.removed==7 && m.restores==1);
	}
	const bool retainedAfterRetire=which==AfterRetirement || which==AfterRetirementMismatch
		|| which==PciUncertain;
	const bool retained=which==BeforeLoad || which==DuringLoad || which==AfterLoad
		|| which==BetweenNoReceipt || which==BetweenNoRead || which==DuringRetirement
		|| retainedAfterRetire || which==DropRefused;
	const auto expected=retained ? B_BUSY:B_OK;
	assert(session.stop()==expected && session.stop()==expected);
	assert(session.resident()==retained && m.owner==retained && m.pciRefs==unsigned(retained));
	assert(m.releases==unsigned(!retained) && !m.depth && m.entered==m.exited);
	assert(m.cleanup==expected && (!m.poison || m.first==B_NOT_ALLOWED));
	if (!retained || retainedAfterRetire) {
		assert(!m.cpu && !m.active && m.removed==7 && m.restores==1 && m.dataDeletes==1);
	} else {
		assert(m.cpu && m.active && m.removed==(which==DropRefused ? 7u:0u) && !m.restores && !m.dataDeletes);
	}
	if (which==PciUncertain) assert(m.puts==1 && m.mmioDeletes==4 && m.mmioMaps>4);
	else assert(m.mmioDeletes==(retained?0:m.mmioMaps));
	printf("PAIR PASS case=%s descriptors=%u LOAD=%u copy=%u fill=%u sync=%u retired=%d GGTT=%u/%u DMA=%u/%u deletes=%u resident=%d refs=%u release=%u\n",
		names[which],m.writes-m.loads,m.loads,m.copies,m.fills,m.syncs,m.confirmed,m.installed,
		m.removed,m.activations,m.restores,m.dataDeletes,session.resident(),m.pciRefs,m.releases);
}

int main()
{
	setvbuf(stdout,nullptr,_IONBF,0);
	{
		const auto child=fork();
		assert(child>=0);
		if (!child) { rollbackBeforeBroker=true; run(Good); _exit(0); }
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0);
		puts("PASS TL07 owner-to-broker rollback refused before writes, 0 LOAD, 7/7 restored");
	}
	for (unsigned i=1;i<ExpiryEnd;++i) {
		const auto child=fork();
		assert(child>=0);
		if (!child) { expiry=Expiry(i); run(Good); _exit(0); }
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0);
	}
	puts("PASS TL04 deadlines 8/8 (synthetic microseconds)");
	unsigned checked=0,failedPhases=0;
	for (unsigned phase=Bind;phase<DriftEnd;++phase) {
		bool failed=false;
		for (unsigned i=0;i<7 && !failed;++i) for (unsigned j=0;j<3;++j) {
			const auto child=fork(); assert(child>=0);
			if (!child) { drift=Drift(phase); slot=i; mode=j; run(Good); _exit(0); }
			int status=0;
			assert(waitpid(child,&status,0)==child);
			if (!WIFEXITED(status) || WEXITSTATUS(status)) {
				printf("FAIL TL04 phase=%u slot=%u mode=%u\n",phase,i,j);
				++failedPhases;
				failed=true;
				break;
			}
			++checked;
		}
	}
	if (failedPhases) return 1;
	assert(checked==168);
	puts("PASS TL04 PTE continuity 168/168 (8 phases, 7 words, 3 faults), simulated only");
	for (unsigned i=1;i<=9;++i) {
		const pid_t child=fork();
		assert(child>=0);
		if (!child) { layout=i; run(Good); _exit(0); }
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0);
	}
	puts("PASS TL03 lower layouts and unwind 9/9");
	unsigned passed=0;
	for (unsigned i=0;i<Count;++i) {
		pid_t child=fork();
		assert(child>=0);
		if (!child) { run(Scenario(i)); _exit(0); }
		int status=0;
		assert(waitpid(child,&status,0)==child);
		if (WIFEXITED(status) && WEXITSTATUS(status)==0) ++passed;
		else printf("PAIR FAIL case=%s status=%d\n",names[i],status);
	}
	printf("PAIR simulated device %u/%u\n",passed,unsigned(Count));
	return passed==Count?0:1;
}
