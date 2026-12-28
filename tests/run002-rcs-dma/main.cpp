// SPDX-License-Identifier: MIT
// Linux-only VT-d integration test. Exercise real map, seal, walk and unwind
// with synthetic kernel services. No submission, CSB completion or readback.
#include "NativeCache.h"
#define main bcs_fixture_main
#define create_area fixture_create
#define delete_area fixture_delete
#define get_memory_map fixture_map
#define syncPinnedCpuPages fixture_sync
#include "../run002-vtd-native/flow.cpp"
#undef main
#undef create_area
#undef delete_area
#undef get_memory_map
#undef syncPinnedCpuPages
#include "NativeRcsDma.h"
#include "NativeRcsGgtt.h"
#include "BcsCsb.h"

namespace {
constexpr unsigned nPages=1+kRcsVmPages+kRcsGlobalPages;
alignas(4096) uint64_t storage[nPages][512];
enum CaseRcs { Clean, Cancel, RejectVertex, MissingArea, BadAddress, TableAlias, Duplicate,
	ShortGrant, WrongRights, EarlySeal, DriftHwsp, GateLost, HwsHeld, DeleteRetry,
	NoActivation, UncertainRoot, Cases };
constexpr const char* names[]={"clean","cancel","reject_vertices","missing_area","bad_address",
	"prior_table_alias","hwsp_alias","short_grant","wrong_access","early_seal","hwsp_drift",
	"gate_loss","hwsp_still_bound","delete_retry","park_refused","uncertain_root"};
static_assert(sizeof(names)/sizeof(names[0])==Cases);
CaseRcs scenario;
bool hwspLive,vmLive,exclusiveRcs=true,detached=true;
unsigned releaseErrors,nested;
NativeRcsDma* adapter;

bool held(void*,uint64_t epoch)
{
	assert(adapter && !adapter->cancel());
	++nested;
	return epoch==71 && exclusiveRcs && f.power && f.display;
}
bool absent(void*,uint64_t epoch)
{
	return epoch==71 && detached && !f.ptesHeld;
}

bool vertex(void*,uint64_t handle,uint64_t serial,uint32_t offset,uint32_t (&out)[12])
{
	assert(handle==17 && serial==33 && offset==0 && !f.active);
	const float corners[][2]={{-.75f,-.75f},{.75f,-.75f},{.75f,.75f},{-.75f,.75f}};
	for (unsigned j=0;j<3;++j) {
		const unsigned i=(j+2)%4;
		const float v[]={corners[i][0],corners[i][1],.5f,1};
		memcpy(out+j*4,v,sizeof(v));
	}
	return scenario!=RejectVertex;
}

// No writer authority is manufactured by the driver. This local array
// stands in for a platform-provided 17-slot ring/context lease only.
constexpr GgttSpan allowedWindow{0x1000000,17*4096},screen{0,kScanoutPages*kGpuPage};
uint64_t ptes[17];
unsigned changes,flushes;
bool pteOwner(void*) { return f.active && f.slLive && f.power && f.display && exclusiveRcs; }
unsigned indexOfSlot(uint64_t at)
{
	assert(at>=allowedWindow.offset && at<allowedWindow.offset+allowedWindow.bytes && !(at%4096));
	return (at-allowedWindow.offset)/4096;
}
const GgttIo io{&f,pteOwner,[](void*,uint64_t at,uint64_t& word) {
	assert(pteOwner(nullptr));
	word=ptes[indexOfSlot(at)];
	return true;
},[](void*,uint64_t at,uint64_t word) {
	assert(pteOwner(nullptr) && hwspLive && vmLive);
	auto& slot=ptes[indexOfSlot(at)];
	assert(bool(slot)!=bool(word));
	slot=word;
	++changes;
	f.ptesHeld=true;
	return true;
},[](void*) {
	assert(pteOwner(nullptr) && f.ptesHeld);
	f.ptesHeld=false;
	for (auto slot:ptes) f.ptesHeld|=slot!=0;
	++flushes;
	return true;
}};

void runRcs(CaseRcs test,Profile profile)
{
	scenario=test;
	boot=Other;
	va=kVaLimit-(2u<<20);
	f.init(test==NoActivation ? NoPark : test==UncertainRoot ? DuringEnable : Normal,profile);
	// The separate BCS fixture's 32-page test aperture is too small.
	// Use Platform46d4's 2 MiB size in this synthetic handoff only.
	auto ops=handoff;
	if (test!=ShortGrant) ops.grant=[](void*,uint64_t e,const DmarLayout&,
		const NativeScanoutInfo&,DmaRange& aperture,unsigned& bits,uint16_t& domain) {
		aperture={va,2u<<20}; bits=39; domain=2;
		return e==71 && f.power && f.display;
	};
	NativeIdentityBackend scope(retention);
	NativeTranslatedDma native(scope,ops);
	NativeRcsDma dma(native,{&f,held,absent});
	adapter=&dma;
	RcsDmaPlan p{};
	assert(dma.prepare(71,p)!=B_OK && !p.image.cookie && !p.hwsp);
	assert(native.acquire()==DmaLeaseResult::Ready && native.epoch()==71);
	assert(dma.prepare(72,p)!=B_OK && !p.image.cookie && !p.statusDma);
	exclusiveRcs=false;
	assert(dma.prepare(71,p)==B_NOT_ALLOWED && !p.image.cookie && !hwspLive);
	exclusiveRcs=true;
	const auto result=dma.prepare(71,p);
	if (test==MissingArea || test==BadAddress || test==TableAlias) {
		assert(result!=B_OK && !p.hwsp && !p.statusDma && !f.commands && !f.dataLive);
		assert(dma.cancel() && native.release() && f.released);
		return;
	}
	assert(result==B_OK && p.hwsp==storage[0] && p.statusDma==va && hwspLive && !vmLive);
	assert(!f.commands && !dma.refreshStatus(71) && !p.image.stillUsable(p.image.cookie));
	for (unsigned i=0;i<512;++i)
		assert(p.hwsp[i]==(i>=8 && i<20 ? UINT64_MAX : 0));
	auto again=p;
	assert(dma.prepare(71,again)==B_BUSY && !again.image.cookie && !again.hwsp);
	PinnedRcsMemory vm;
	const RcsBoTicket ticket{17,33,0,1,0x32543628};
	if (test==Cancel) {
		assert(dma.cancel() && !f.commands && !f.dataLive);
	} else if (test==WrongRights || test==EarlySeal) {
		assert(p.image.hold(p.image.cookie) && !dma.cancel());
		uint64_t mapped=42;
		assert(!p.image.mapPinnedPage(p.image.cookie,payload+4096,mapped) && !mapped);
		if (test==WrongRights)
			assert(!p.image.mapPinnedPageAccess(p.image.cookie,payload+4096,mapped,true));
		assert(!p.image.seal(p.image.cookie) && !f.commands);
		assert(p.image.drop(p.image.cookie));
	} else {
		const auto rc=vm.stageBound(p.image,p.policy,3,2,{&f,vertex},ticket);
		if (test==UncertainRoot) {
			assert(rc==B_BUSY && hwspLive && vmLive && f.slLive && f.entered);
			assert(!dma.cancel() && vm.clear()==B_BUSY && !native.release());
			assert(f.display && f.power && !f.released);
			return; // isolated process retains the entire ambiguous transaction
		}
		if (test==ShortGrant || test==Duplicate || test==DriftHwsp
			|| test==RejectVertex || test==NoActivation) {
			assert(rc!=B_OK && !f.commands && !f.entered && !vmLive && !f.slLive);
			assert(vm.clear()==B_OK && dma.cancel());
		} else {
			assert(rc==B_OK && vm.staged() && f.active && f.slLive && hwspLive && vmLive);
			assert(!dma.cancel() && !dma.refreshStatus(70) && dma.refreshStatus(71));
			assert(!p.image.hold(p.image.cookie) && !p.image.seal(p.image.cookie));
			// Walk the actual generated SLPT from RTADDR, including the HWSP
			// and all private, context and global leaves plus two empty guards.
			for (unsigned i=0;i<nPages;++i) {
				const bool writable=i==0 || i==15 || i==16 || i>=18;
				assert(f.leaf(va+4096*i)==((payload+4096*i)|(writable ? 3u:1u)));
			}
			assert(!f.leaf(va-4096) && !f.leaf(va+4096*nPages));
			assert((storage[4][0]&~UINT64_C(4095))==va+9*4096);
			assert(storage[9][7/2]>>32==0); // MI_NOOP immediately before L3ALLOC
			assert(!storage[16][0] && !storage[16][1]); // no fake receipts
			const RcsContextProfile ctx{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
			NativeRcsGgtt gtt(io,allowedWindow,screen,nullptr,0);
			assert(vm.stageContext(ctx,{allowedWindow.offset,4096},
				{allowedWindow.offset+4096,65536},gtt.callbacks(),syncPinnedCpuPages));
			assert(f.ptesHeld && changes==17 && flushes==1);
			for (unsigned i=0;i<17;++i) assert(ptes[i]==((va+(17+i)*4096)|1));
			const auto* lrca=reinterpret_cast<const uint32_t*>(storage[19]);
			assert(lrca[0x31]==uint32_t((va+4096)>>32) && lrca[0x33]==uint32_t(va+4096));
			// Pre-arm rollback only. Never forge an RCS idle or CSB event.
			if (test==GateLost || test==HwsHeld || test==DeleteRetry) {
				exclusiveRcs=test!=GateLost;
				detached=test!=HwsHeld;
				assert(vm.clear()==B_BUSY && hwspLive && vmLive && !dma.cancel());
				assert(f.active==(test!=DeleteRetry));
				exclusiveRcs=detached=true;
			}
			assert(vm.clear()==B_OK && !f.active && f.commands==10);
			assert(f.get<uint64_t>(32)==fw && f.get<uint32_t>(28)==rtps);
			assert(!f.ptesHeld && changes==34 && flushes==2);
			for (auto word:ptes) assert(!word);
		}
	}
	assert(!f.dataLive && !f.slLive && !hwspLive && !vmLive && nested);
	assert(!p.image.hold(p.image.cookie) && !p.image.drop(p.image.cookie));
	assert(!dma.refreshStatus(71) && !f.ptesHeld && !loads && !publications);
	assert(dma.cancel() && native.release() && f.released && !f.display && !f.power);
}
}

area_id create_area(const char* label,void** out,unsigned spec,size_t bytesIn,unsigned lock,unsigned prot)
{
	const bool hw=!strcmp(label,"N150 RCS engine HWSP");
	if (!hw && strcmp(label,"N150 RCS private image"))
		return fixture_create(label,out,spec,bytesIn,lock,prot);
	assert(spec==B_ANY_KERNEL_ADDRESS && lock==B_FULL_LOCK && f.power && !f.active);
	assert(prot==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
	if (hw) {
		assert(!hwspLive && bytesIn==4096);
		if (scenario==MissingArea) return B_NO_MEMORY;
		memset(storage,0x73,sizeof(storage));
		*out=storage[0]; hwspLive=f.dataLive=true;
		return 51;
	}
	assert(hwspLive && !vmLive && bytesIn==(nPages-1)*4096);
	*out=storage[1]; vmLive=true;
	return 52;
}

status_t delete_area(area_id id)
{
	if (id!=51 && id!=52) return fixture_delete(id);
	assert(!f.active && !f.slLive);
	if (id==51) {
		assert(hwspLive);
		if (scenario==DeleteRetry && !releaseErrors++) return B_BUSY;
		hwspLive=false;
	} else {
		assert(vmLive && !hwspLive);
		vmLive=false;
	}
	f.dataLive=hwspLive || vmLive;
	return B_OK;
}

int32_t get_memory_map(const void* ptr,size_t n,physical_entry* out,int32_t count)
{
	const auto at=uintptr_t(ptr)-uintptr_t(storage);
	if (at>=sizeof(storage)) return fixture_map(ptr,n,out,count);
	assert(n==4096 && count==1 && !(at%4096) && hwspLive && (!at || vmLive));
	*out={payload+at,n};
	if (!at && scenario==BadAddress) out->address++;
	if (!at && scenario==TableAlias) out->address=fw;
	if (at==(nPages-1)*4096) {
		if (scenario==Duplicate) out->address=payload;
		if (scenario==DriftHwsp) storage[0][9]^=1;
	}
	return B_OK;
}

int main()
{
	for (auto profile:{Original,FourOnly}) for (unsigned n=0;n<Cases;++n) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			runRcs(CaseRcs(n),profile);
			_exit(0);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child);
		if (!WIFEXITED(status) || WEXITSTATUS(status)) {
			fprintf(stderr,"FAIL profile=%u scenario=%u status=%d\n",unsigned(profile),n,status);
			return 1;
		}
		printf("PASS profile=%s case=%s gpu_submit=0\n",profileNames[profile],names[n]);
	}
	printf("PASS RCS DMA: %u Linux VT-d fixture cases (3- and 4-level), "
		"34 leaves including separate engine HWSP, 2 empty guards, "
		"17 GGTT slots restored before unpin, stale epoch, gate loss, "
		"uncertain root retained. No GPU submission.\n",
		2*unsigned(Cases));
}
