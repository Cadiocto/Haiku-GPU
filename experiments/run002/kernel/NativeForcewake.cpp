// SPDX-License-Identifier: MIT
// Register references: Intel i915 v6.6 Intel uncore Gen12/Gen11 domains;
// bounded no-fallback lease based on MIT N100 ForcewakeGroup (9fc9d65).
#include <KernelExport.h>
#include <kernel.h>
#include <vm/vm_page.h>
#include "NativeForcewake.h"
#include "BcsDeviceState.h"
#include "ScanoutGgtt.h"
#include "NativeMmioPage.h"

namespace n150_copy {
namespace {
constexpr uint32_t kPageOffsets[]{0xa000,0x130000,0x0000};
constexpr uint32_t kReq[]{0xa188,0xa278};
constexpr unsigned kAckPage[]{1,2};
constexpr uint32_t kAck[]{0x130044,0x0d84};
static_assert(B_PAGE_SIZE==4096);
}

bool NativeForcewake::live() const
{
	return fEpoch && fOwner.live && fOwner.live(fOwner.cookie,fEpoch,fRegs);
}

bool NativeForcewake::readRegister(unsigned page,uint32_t reg,uint32_t& value) const
{
	if (page>=3 || fAreas[page]<0 || !fMaps[page]) return false;
	unsigned index=0;
	if (!nativeMmioDwordIndex(kPageOffsets[page],reg,B_PAGE_SIZE,index)
		|| index>=B_PAGE_SIZE/sizeof(uint32_t)) return false;
	value=static_cast<const volatile uint32_t*>(fMaps[page])[index];
	return true;
}

#if defined(N150_DESKTOP_SESSION) && defined(N150_DESKTOP_RCS)
bool NativeForcewake::sampleRcsClock(uint64_t e,RcsClockSource& out)
{
	// Reuse only the two UC pages already held for Render and GT.
	if (!held(e)) return false;
	const auto sample=RcsClockSource::sample([this](uint32_t reg) {
		uint32_t value=UINT32_MAX;
		if (reg==0xa26c) readRegister(0,reg,value);
		else if (reg==0xd00) readRegister(2,reg,value);
		return value;
	});
	if (!held(e)) return false;
	out=sample;
	return true;
}
#endif

bool NativeForcewake::writeRegister(unsigned page,uint32_t reg,uint32_t value)
{
	if (page>=3 || !fWritable[page] || fAreas[page]<0 || !fMaps[page]) return false;
	unsigned index=0;
	if (!nativeMmioDwordIndex(kPageOffsets[page],reg,B_PAGE_SIZE,index)
		|| index>=B_PAGE_SIZE/sizeof(uint32_t)) return false;
	static_cast<volatile uint32_t*>(fMaps[page])[index]=value;
	return true;
}

bool NativeForcewake::ack(unsigned i,bool& enabled)
{
	if (i>=2 || !fMaps[kAckPage[i]] || !live()) return false;
	uint32_t value=UINT32_MAX;
	if (!readRegister(kAckPage[i],kAck[i],value)
		|| value==UINT32_MAX || (value&0x8000)) return false;
	enabled=(value&1)!=0;
	return live();
}

bool NativeForcewake::step(unsigned i,bool set,ClosingView view)
{
	if (i>=2 || !live()) return false;
	const uint64_t start=uint64_t(system_time());
	if (!clock().observe(start) || start>uint64_t(INT64_MAX)-50000) return false;
	// After the last clock and owner callbacks sample VALID under
	// the GT ACK immediately before each release (Render, then GT).
	if (!set && view.image) {
		uint32_t ackGt;
		auto& ctl=view.image->ctl;
		auto& fault=view.image->gt;
		uint32_t render;
		if (!view.gt || !live() || view.image->epoch!=fEpoch
			|| !readRegister(kAckPage[0],kAck[0],ackGt) || (ackGt&0x8001)!=1
			|| !readRegister(kAckPage[1],kAck[1],render) || (render&0x8001)!=i)
			return ctl.reject(GtFault::Close,ResetGuard::Unavailable,0);
		const bool good=fault.observe(GtFault::Close,view.gt[(GtFault::reg-0xc000)/4]);
		if (!ctl.idle(GtFault::Close,view.bcs,view.domain) || !good) return false;
		if (!i) ctl.finalAck=fault.finalAck=true;
	}
	if (set) ++fAttempts; // uncertain posted store cannot be treated as untouched
	if (!writeRegister(0,kReq[i],set ? 0x10001 : 0x10000)) return false;
	// Even a stopped timer or interrupted snooze cannot allow unlimited polling.
	for (unsigned poll=0;poll<50000/5;++poll) {
		bool observed=false;
		if (!ack(i,observed)) return false;
		const uint64_t now=uint64_t(system_time());
		if (!clock().observe(now) || now>=start+50000) return false;
		if (observed==set) return true;
		if (poll+1<50000/5) snooze(5);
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
		// Preserve the startup cause. A failed unmap keeps fEpoch and its
		// handles for a separate cleanup result from release().
		(void)unmap();
		return r;
	};
	for (unsigned i=0;i<3;++i) {
		const uint64_t at=regs.start+kPageOffsets[i];
		const auto* page=vm_lookup_page(at/4096);
		if (!live() || (page && page->State()!=PAGE_STATE_UNUSED))
			return fail(B_NOT_ALLOWED);
		fAreas[i]=map_physical_memory("n150 leased forcewake UC",at,B_PAGE_SIZE,
			B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,
			B_KERNEL_READ_AREA|(i==0 ? B_KERNEL_WRITE_AREA : 0),&fMaps[i]);
		if (fAreas[i]<0) return fail(fAreas[i]);
		if (!fMaps[i]) return fail(B_BAD_DATA);
		fWritable[i]=(i==0);
	}
	for (unsigned i=0;i<2;++i) {
		bool set;
		if (!ack(i,set) || set) return fail(B_BUSY); // never clear another request
	}
	if (!clock().observe(uint64_t(system_time()))) return fail(B_TIMED_OUT);
	for (unsigned i=0;i<2;++i) {
		bool set;
		if (!ack(i,set) || set || !step(i,true)) return fail(B_TIMED_OUT);
	}
	fHeld=true;
	if (!held(epoch)) return fail(B_BAD_DATA);
	return B_OK;
}

bool NativeForcewake::held(uint64_t epoch)
{
	if (!epoch || epoch!=fEpoch || !fHeld || fLost) return false;
	// The exit observation of GT ACK is also the entry observation of
	// render ACK. No clock, callback, MMIO or state change in between.
	// Keep both volatile loads bracketed, including the final observation.
	if (!live()) { fLost=true; return false; }
	for (unsigned i=0;i<2;++i) {
		uint32_t value=UINT32_MAX;
		if (!readRegister(kAckPage[i],kAck[i],value)
			|| (value&0x8001)!=1 || !live()) {
			fLost=true;
			return false;
		}
	}
	return true;
}

int32_t NativeForcewake::release(uint64_t epoch,bool knownIdle,
	ClosingView view)
{
	if (!fEpoch) return B_OK;
	if (epoch!=fEpoch || fLost) return B_BUSY;
	if (!fAttempts) return unmap();
	if (!knownIdle || !held(epoch)) return B_BUSY;
	if (!clock().observe(uint64_t(system_time()))) { fLost=true; return B_TIMED_OUT; }
	for (unsigned n=2;n>0;--n)
		if (!step(n-1,false,view)) {
			fLost=true;
			return view.image && (view.image->gt.failed() || view.image->ctl.failed())
				? B_BUSY:B_TIMED_OUT;
		}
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
		fAreas[i]=-1; fMaps[i]=nullptr; fWritable[i]=false;
	}
	fEpoch=0; fRegs={};
	return B_OK;
}
}
