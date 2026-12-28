// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_WINDOW_H
#define RENKU_RUN002_NATIVE_RCS_WINDOW_H
#include "NativeRcsDma.h"
#include "NativeRcsGgtt.h"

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
}
#endif
