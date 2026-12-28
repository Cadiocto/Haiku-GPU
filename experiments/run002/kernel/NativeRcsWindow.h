// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_WINDOW_H
#define RENKU_RUN002_NATIVE_RCS_WINDOW_H
#include "NativeRcsDma.h"
#include "NativeRcsGgtt.h"
#include "RcsExeclist.h"

namespace n150_copy {
struct RcsWindowLayout {
	GgttSpan ring,hwsp,context;
};

// Pure proposal from a stable, kernel-owned 2 MiB GGTT inventory. Only
// eligible zero words may be used. The result carries NO ownership.
bool planRcsWindow(GgttSpan window,GgttSpan scanout,const GgttSpan* reserved,size_t count,
	const uint64_t (&snapshot)[512],const bool (&eligible)[512],RcsWindowLayout&);

struct RcsWindowTicket {
	uint64_t epoch,serial;
	GgttSpan window;
	RcsWindowLayout layout;
};

// Separate RCS-only issuer. Never take a BCS GgttOffer or n150_va_ticket.
// The issuer retains the writer, pins the UC view for the full transaction
// and verifies the exact issued ticket, DMA plan, exclusions and epoch on
// every owns(). Recovery may only restore the original words. unbound()
// establishes that neither the HWS binding nor any engine can still fetch
// these pages. It cannot grant completion or substitute for STOP.
struct RcsWindowAuthority {
	void* cookie;
	bool (*owns)(void*,const RcsWindowTicket&,const RcsDmaPlan&,bool recovery);
	bool (*unbound)(void*,const RcsWindowTicket&);
};

// Resident, one shot. The platform supplies an independent ticket before
// VT-d activation, and must retain it through PTE restore and DMA teardown.
// This object performs the 18 PTE transaction only, never HWS register I/O.
class NativeRcsWindow {
public:
	NativeRcsWindow(RcsWindowTicket,RcsWindowAuthority,GgttIo,const RcsDmaPlan&,
		GgttSpan scanout,const GgttSpan* reserved,size_t count);
	NativeRcsWindow(const NativeRcsWindow&)=delete;
	NativeRcsWindow& operator=(const NativeRcsWindow&)=delete;
	RcsGgttLease callbacks();
	bool detached(uint64_t epoch);
private:
	friend class NativeRcsLaunch;
	static constexpr unsigned kPages=kRcsGlobalPages+1;
	static constexpr unsigned kStatus=kRcsGlobalPages;
	static_assert(kPages==18);
	bool owned() const;
	bool quiet() const;
	bool read(uint64_t,uint64_t&) const;
	bool store(uint64_t,uint64_t);
	bool invalidate() const;
	unsigned slot(uint64_t) const;
	bool compare(bool original) const;
	bool install(GgttSpan,GgttSpan,const DmaPage (&)[kRcsGlobalPages],uint64_t&);
	bool live(uint64_t);
	bool restore(uint64_t);
	const RcsWindowTicket fTicket;
	const RcsWindowAuthority fAuthority;
	const GgttIo fIo;
	const RcsDmaPlan fDma;
	NativeRcsGgtt fPrimary;
	uint64_t fOriginal[512]{},fEntries[kPages]{},fPrimaryGeneration=0;
	bool fAttempted[kPages]{},fPosted[kPages]{},fClearing[kPages]{};
	bool fBusy=false,fValid=false,fStarted=false,fComplete=false,fRecovery=false,fDone=false;
};

// Already retained by the single platform owner. exclusive covers the
// engine, BCS exclusion, power and display even before VT-d activation
// and after its rollback. bind must pin, set and verify the given HWS
// address with a cold CSB. unbind also handles an interrupted bind.
// The owner supplies a monotonic clock. No external CSB or IOVA is accepted.
struct RcsPlatformLease {
	void* cookie;
	volatile uint32_t* regs;
	bool (*exclusive)(void*,uint64_t);
	bool (*enter)(void*,uint64_t);
	bool (*leave)(void*,uint64_t);
	bool (*bind)(void*,uint64_t,GgttSpan);
	bool (*park)(void*,uint64_t);
	bool (*unbind)(void*,uint64_t);
	int64_t (*clock)(void*);
#ifdef N150_DESKTOP_RCS
	// Selected by the private grant, after PTE readback. The platform
	// checks ring START at STOP against this exact immutable layout.
	bool (*select)(void*,const RcsWindowTicket&)=nullptr;
#endif
};

// One shot, resident under the retained platform grant. Reuse the same
// RcsExeclist across all launches to preserve the tag and epoch history.
// On every result close the queue before dropping the outer platform
// grant. A failed close requires retention. If no acquisition occurred
// the caller still owns the original DMA plan and must cancel it.
#ifndef N150_DESKTOP_RCS
class NativeRcsLaunch {
public:
	NativeRcsLaunch(NativeRcsWindow& window,NativeRcsDma& dma,RcsPlatformLease engine)
		: fWindow(window),fDma(dma),fEngine(engine) {}
	NativeRcsLaunch(const NativeRcsLaunch&)=delete;
	NativeRcsLaunch& operator=(const NativeRcsLaunch&)=delete;
	RcsExeclist::Result submit(RcsExeclist&,const RcsContextProfile&,unsigned pat,
		RcsVertexSource,RcsBoTicket,unsigned variant,int64_t deadline);
private:
	static NativeRcsLaunch& self(void* p) { return *static_cast<NativeRcsLaunch*>(p); }
	bool exclusive(uint64_t epoch) const;
	bool bind(uint64_t epoch,GgttSpan status);
	NativeRcsWindow& fWindow;
	NativeRcsDma& fDma;
	const RcsPlatformLease fEngine;
	bool fBusy=false,fClaimed=false;
};
#endif
}
#endif
