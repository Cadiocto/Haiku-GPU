// SPDX-License-Identifier: MIT
// Register references: Intel i915 v6.6 Intel uncore Gen12/Gen11 domains;
// bounded no-fallback lease based on MIT N100 ForcewakeGroup (9fc9d65).
#include <KernelExport.h>
#include <kernel.h>
#include <vm/vm_page.h>
#include "NativeForcewake.h"
#include "ScanoutGgtt.h"

namespace n150_copy {
namespace {
constexpr unsigned kPageOffsets[]{0xa000,0x130000,0};
constexpr unsigned kReq[]{0x188,0x278};
constexpr unsigned kAckPage[]{1,2};
constexpr unsigned kAck[]{0x044,0xd84};
static_assert(B_PAGE_SIZE==4096);
}

bool NativeForcewake::live() const
{
	return fEpoch && fOwner.live && fOwner.live(fOwner.cookie,fEpoch,fRegs);
}

bool NativeForcewake::ack(unsigned i,bool& enabled)
{
	if (!fMaps[kAckPage[i]] || !live()) return false;
	const uint32_t v=static_cast<const volatile uint32_t*>(fMaps[kAckPage[i]])[kAck[i]/4];
	if (v==UINT32_MAX || (v&0x8000)) return false;
	enabled=(v&1)!=0;
	return live();
}

bool NativeForcewake::step(unsigned i,bool set,uint64_t& prev)
{
	if (!live() || !fMaps[0]) return false;
	const uint64_t start=uint64_t(system_time());
	if (start<prev || start>UINT64_MAX-50000) return false;
	if (set) ++fAttempts; // uncertain posted store cannot be treated as untouched
	static_cast<volatile uint32_t*>(fMaps[0])[kReq[i]/4]=set ? 0x10001 : 0x10000;
	for (unsigned n=0;n<512;++n) {
		bool observed=false;
		if (!ack(i,observed)) return false;
		const uint64_t now=uint64_t(system_time());
		if (now<prev || now>=start+50000) return false;
		prev=now;
		if (observed==set) return true;
		snooze(5);
	}
	return false;
}

int32_t NativeForcewake::acquire(DmaRange regs,uint64_t epoch,NativeWakeProfile p)
{
	if (fEpoch || fLost) return B_BUSY;
	if (!epoch || !p.primaryGtAndRenderVerified || p.device!=0x46d4 || p.revision!=0
		|| !regs.start || (regs.start&(kGen12BarBytes-1)) || regs.bytes!=kGen12BarBytes
		|| regs.start>kVaLimit-regs.bytes || gKernelShutdown) return B_NOT_ALLOWED;
	fEpoch=epoch; fRegs=regs;
	const auto fail=[&](status_t r) {
		if (fAttempts) { fLost=true; return r; }
		return unmap()==B_OK ? r : B_BUSY;
	};
	for (unsigned i=0;i<3;++i) {
		const uint64_t at=regs.start+kPageOffsets[i];
		const auto* page=vm_lookup_page(at/4096);
		if (!live() || (page && page->State()!=PAGE_STATE_UNUSED))
			return fail(B_NOT_ALLOWED);
		fAreas[i]=map_physical_memory("n150 leased forcewake UC",at,4096,
			B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,
			B_KERNEL_READ_AREA|(i==0 ? B_KERNEL_WRITE_AREA : 0),&fMaps[i]);
		if (fAreas[i]<0) return fail(fAreas[i]);
	}
	for (unsigned i=0;i<2;++i) {
		bool set;
		if (!ack(i,set) || set) return fail(B_BUSY); // never clear another request
	}
	uint64_t prev=uint64_t(system_time());
	for (unsigned i=0;i<2;++i) {
		bool set;
		if (!ack(i,set) || set || !step(i,true,prev)) return fail(B_TIMED_OUT);
	}
	fHeld=true;
	if (!held(epoch)) return fail(B_BAD_DATA);
	return B_OK;
}

bool NativeForcewake::held(uint64_t epoch)
{
	if (!epoch || epoch!=fEpoch || !fHeld || fLost) return false;
	for (unsigned i=0;i<2;++i) {
		bool set;
		if (!ack(i,set) || !set) { fLost=true; return false; }
	}
	return true;
}

int32_t NativeForcewake::release(uint64_t epoch,bool knownIdle)
{
	if (!fEpoch) return B_OK;
	if (epoch!=fEpoch || fLost) return B_BUSY;
	if (!fAttempts) return unmap();
	if (!knownIdle || !held(epoch)) return B_BUSY;
	uint64_t prev=uint64_t(system_time());
	for (unsigned n=2;n>0;--n)
		if (!step(n-1,false,prev)) { fLost=true; return B_TIMED_OUT; }
	for (unsigned i=0;i<2;++i) {
		bool set;
		if (!ack(i,set) || set) { fLost=true; return B_BUSY; }
	}
	fAttempts=0; fHeld=false;
	return unmap();
}

int32_t NativeForcewake::unmap()
{
	for (unsigned n=3;n>0;--n) {
		const auto i=n-1;
		if (fAreas[i]>=0) {
			const auto r=delete_area(fAreas[i]);
			if (r!=B_OK) return r;
		}
		fAreas[i]=-1; fMaps[i]=nullptr;
	}
	fEpoch=0; fRegs={};
	return B_OK;
}
}
