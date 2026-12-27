// SPDX-License-Identifier: MIT
// Production NativeEnginePark path with bounded BAR mappings and a deterministic
// device model. All MMIO accesses come from NativeEnginePark.cpp itself.
#include <KernelExport.h>
#include <kernel.h>
#include <vm/vm_page.h>
#include "NativeEnginePark.h"
#include "NativeMmioPage.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
using namespace n150_copy;
bool gKernelShutdown=false;
namespace {
constexpr uint64_t kBar=0x90000000;
constexpr uint64_t kEpoch=71;
alignas(4096) uint8_t sBar[kGen12BarBytes];
uint32_t sMapped[32],sPermissions[32];
area_id sIds[32];
unsigned sMapCount,sDeleteCount,sLiveMappings;
int32_t sFailMapOffset=-1;
bool sFailDeleteOnce,sOwnerHeld=true,sIgnoreMediaAck,sLoseOnStop;
uint64_t sClock;
constexpr uint32_t kBases[]{0x22000,0x2000,0x1c0000,0x1d0000,0x1c8000};
constexpr uint32_t kRequests[]{0,0,0xa540,0xa548,0xa560};
constexpr uint32_t kAcks[]{0x130044,0x0d84,0x0d50,0x0d58,0x0d70};
uint32_t& reg(uint32_t offset)
{
	assert(offset<kGen12BarBytes && !(offset&3));
	return *reinterpret_cast<uint32_t*>(sBar+offset);
}
void modelDevice()
{
	for (unsigned i=2;i<5;++i) {
		const uint32_t request=reg(kRequests[i]);
		if (!sIgnoreMediaAck && (request&0x10000))
			reg(kAcks[i])=request&1;
	}
	for (unsigned i=0;i<5;++i) {
		const uint32_t at=kBases[i]+0x9c;
		const uint32_t mode=reg(at);
		if (mode&0x01000000) {
			reg(at)=0x200|(mode&0x100);
			if (sLoseOnStop) { sOwnerHeld=false; sLoseOnStop=false; }
		}
	}
}
int sFlip=0;
bool owner(uint64_t epoch) {
	if (sFlip && !--sFlip) reg(0x22080)^=4096;
	return sOwnerHeld && epoch==kEpoch;
}
void reset(uint32_t mediaDisable=0)
{
	memset(sBar,0,sizeof(sBar));
	memset(sMapped,0,sizeof(sMapped));
	memset(sPermissions,0,sizeof(sPermissions));
	memset(sIds,0,sizeof(sIds));
	sMapCount=sDeleteCount=sLiveMappings=0;
	sFailMapOffset=-1; sFailDeleteOnce=false;
	sOwnerHeld=true; sIgnoreMediaAck=false; sLoseOnStop=false;
	sClock=0;
	reg(0x130044)=1; reg(0x0d84)=1;
	reg(0x913c)=1; reg(0x9140)=mediaDisable;
	reg(0xc000)=1; reg(0xc314)=0;
	for (unsigned i=0;i<5;++i) {
		const uint32_t b=kBases[i];
		reg(b+0x234)=0; reg(b+0x29c)=8; reg(b+0x9c)=0x200;
		reg(b+0x3c)=0; reg(b+0xb0)=0; reg(b+0xb8)=0;
		reg(b+0x34)=0; reg(b+0x30)=0;
	}
}
void initScan(NativeScanoutInfo& scan)
{
	scan={}; scan.bar0={kBar,kGen12BarBytes};
	scan.pciIdentity=0x46d48086; scan.pciSubsystem=0x80391e50; scan.revision=0;
}
}
const vm_page* vm_lookup_page(uint64_t) { return nullptr; }
area_id map_physical_memory(const char*,uint64_t pa,size_t bytes,unsigned flags,
	unsigned protection,void** view)
{
	assert(pa>=kBar && bytes==B_PAGE_SIZE
		&& flags==(B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY));
	const uint32_t offset=uint32_t(pa-kBar);
	assert(!(offset&(B_PAGE_SIZE-1)) && sMapCount<32);
	if (sFailMapOffset==int32_t(offset)) return -71;
	sMapped[sMapCount]=offset; sPermissions[sMapCount]=protection;
	*view=sBar+offset;
	const area_id id=100+area_id(sMapCount);
	sIds[sMapCount++]=id; ++sLiveMappings;
	return id;
}
status_t delete_area(area_id id)
{
	assert(sLiveMappings);
	if (sFailDeleteOnce) { sFailDeleteOnce=false; return B_BUSY; }
	bool found=false;
	for (unsigned i=0;i<sMapCount;++i)
		if (sIds[i]==id) { found=true; sIds[i]=-1; break; }
	assert(found);
	--sLiveMappings; ++sDeleteCount;
	return B_OK;
}
int64_t system_time() { modelDevice(); return int64_t(++sClock); }
status_t snooze(int64_t us) { if (us>0) sClock+=uint64_t(us); return B_OK; }

int main()
{
	// Intel i915 v6.16: 0xd84/0xd50/0xd70 are in BAR page zero.
	unsigned index=UINT32_MAX;
	assert(nativeMmioDwordIndex(0,0x0d84,B_PAGE_SIZE,index) && index==0xd84/4);
	assert(nativeMmioDwordIndex(0,0x0d50,B_PAGE_SIZE,index) && index==0xd50/4);
	assert(nativeMmioDwordIndex(0,0x0d70,B_PAGE_SIZE,index) && index==0xd70/4);
	assert(!nativeMmioDwordIndex(0xd000,0x0d84,B_PAGE_SIZE,index));
	assert(!nativeMmioDwordIndex(0,0x1000,B_PAGE_SIZE,index));
	assert(!nativeMmioDwordIndex(0,0x0d85,B_PAGE_SIZE,index));
	assert(!nativeMmioDwordIndex(0x100,0x188,B_PAGE_SIZE,index));

	NativeScanoutInfo scan{}; n150_platform_status status{};

	// A refused capture never becomes a usable baseline. Polling an
	// invalid register set is unnecessary. Nothing has been activated.
	for (unsigned variant=0;variant<9;++variant) {
		reset(); initScan(scan);
		reg(0x22234)=1;
		reg(0x22080)=0x24000;
		reg(0x223a0)=0xffff0b0b;
		reg(0x2254c)=0x124;
		NativeEnginePark p;
		assert(p.begin(scan,kEpoch,owner,status));
		switch (variant) {
			case 0: reg(0x22080)=UINT32_MAX; break;
			case 1: reg(0x22080)|=1; break;
			case 2: reg(0x223a0)=0x302; break;
			case 3: reg(0x223a0)=0xc0c; break;
			case 4: reg(0x22510)=1; break;
			case 5: reg(0x2254c)=UINT32_MAX; break;
			case 6: sFlip=3; break; // second held() observes a different HWS
			default: break;
		}
		assert(p.saveOriginal(kEpoch)==(variant>=7));
		const auto& origin=p.baseline();
		assert(!sFlip && bool(origin.epoch)==(variant>=7));
		assert(!p.saveOriginal(kEpoch) && !p.saveOriginal(kEpoch+1));
		if (variant<7) {
			assert(origin.fault && p.finish() && !p.attempted() && !sLiveMappings);
			assert(reg(0x2209c)==0x200);
		} else {
			assert(origin.cursor==0xb0b && origin.hws==0x24000 && origin.sq[15]==0x124);
			reg(0x223a0)=0xb0b; // masked upper half never grants authority
			assert(p.held(true));
			if (variant==7) {
				assert(p.finish() && !p.begin(scan,kEpoch+1,[](uint64_t){return true;},status));
			} else {
				reg(0x2254c)^=0x100;
				assert(!p.finish() && sLiveMappings==10 && (reg(0x2209c)&256));
				reg(0x2254c)^=0x100;
				assert(!p.finish() && !p.held(true));
			}
		}
	}
	puts("PASS TL12 capture, re-entry, mask, stale epoch and terminal drift");
	// Full fused platform: all five engine instances are mapped and parked.
	reset(); initScan(scan);
	NativeEnginePark full;
	assert(full.begin(scan,kEpoch,owner,status));
	assert(status.parked==1 && status.engines==0x1f && full.held(true));
	const uint32_t expected[]{0,0x130000,0x9000,0xc000,0xa000,
		0x22000,0x2000,0x1c0000,0x1d0000,0x1c8000};
	assert(sMapCount==10 && sLiveMappings==10);
	for (unsigned i=0;i<10;++i) {
		assert(sMapped[i]==expected[i]);
		const unsigned wanted=(i==4 || i>=5)
			? B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA : B_KERNEL_READ_AREA;
		assert(sPermissions[i]==wanted);
	}
	assert(full.finish());
	assert(!full.attempted() && sLiveMappings==0);
	for (unsigned i=0;i<5;++i) assert(reg(kBases[i]+0x9c)==0x200);
	assert(reg(0x0d50)==0 && reg(0x0d58)==0 && reg(0x0d70)==0);

	// Initial mapping failure unwinds without touching engine state.
	reset(); initScan(scan);
	NativeEnginePark firstMapFailure;
	sFailMapOffset=0x9000;
	assert(!firstMapFailure.begin(scan,kEpoch,owner,status));
	assert(!firstMapFailure.attempted() && sLiveMappings==0 && sDeleteCount==2);

	// A later engine map can fail after VCS0 wake. It is unwound only after a
	// fresh idle proof and the corresponding media ACK returns to zero.
	reset(); initScan(scan);
	NativeEnginePark mediaMapFailure;
	sFailMapOffset=0x1d0000;
	assert(!mediaMapFailure.begin(scan,kEpoch,owner,status));
	assert(!mediaMapFailure.attempted() && sLiveMappings==0);
	assert(reg(0x0d50)==0 && reg(0xa540)==0x10000);

	// A failed delete retains exact area handles; finish() can retry safely.
	reset(); initScan(scan);
	NativeEnginePark retryUnmap;
	sFailMapOffset=0x9000; sFailDeleteOnce=true;
	assert(!retryUnmap.begin(scan,kEpoch,owner,status));
	assert(retryUnmap.attempted() && sLiveMappings==2);
	sFailMapOffset=-1;
	assert(retryUnmap.finish() && !retryUnmap.attempted() && sLiveMappings==0);

	// Fused-out VCS2 and VECS0 are neither mapped nor touched.
	reset((1u<<2)|(1u<<16)); initScan(scan);
	NativeEnginePark fused;
	assert(fused.begin(scan,kEpoch,owner,status));
	assert(status.engines==0x7 && sMapCount==8);
	for (unsigned i=0;i<sMapCount;++i)
		assert(sMapped[i]!=0x1d0000 && sMapped[i]!=0x1c8000);
	assert(fused.finish() && sLiveMappings==0);

	// Lost media ACK and lost owner are quarantined; no mappings are released.
	reset(); initScan(scan);
	NativeEnginePark timeout;
	sIgnoreMediaAck=true;
	assert(!timeout.begin(scan,kEpoch,owner,status));
	assert(timeout.attempted() && !timeout.finish() && sLiveMappings>0);

	reset(); initScan(scan);
	NativeEnginePark ownerLoss;
	sLoseOnStop=true;
	assert(!ownerLoss.begin(scan,kEpoch,owner,status));
	assert(!sOwnerHeld && ownerLoss.attempted());
	assert(!ownerLoss.finish() && sLiveMappings>0);

	puts("PASS NativeEnginePark production MMIO mapping, page bounds, STOP/wake, "
		"fused engines, timeout, rollback and quarantine");
}
