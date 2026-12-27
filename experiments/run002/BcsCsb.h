// SPDX-License-Identifier: MIT
// Gen12LP CSB positions/fields cross-checked against:
// IntelN100{CsbReader,ContextStatus}.h, chevydan6/renkuos-native-alder-lake-n
// 9fc9d65eaf65a80269180189d299a726644b8571 (MIT).
#ifndef RENKU_RUN002_BCS_CSB_H
#define RENKU_RUN002_BCS_CSB_H
#include "BcsRing.h"

namespace n150_copy {
constexpr unsigned kCsbEntries=12;
constexpr unsigned kCsbRingOffset=0x40;
constexpr unsigned kCsbTailOffset=0xbc;
constexpr unsigned kColdCsbTail=0;

// Gen11+ MMIO and the HWSP cursor have different formats. Keep all
// 16 observed bits. R is not our software consumer. Legacy data never proves idle.
struct CsbCursor {
	static constexpr uint32_t reset=kColdCsbTail*0x101u;
	static constexpr uint32_t command=0xffff0000u|reset;
	static constexpr bool matched(uint32_t raw) {
		return (raw&15)<kCsbEntries && raw==(raw&15)*0x101u;
	}
	static constexpr bool capture(uint32_t raw,bool cold,bool invalidEq) {
		// #107 and zero-extension control only. Keep warm takeover strict.
		return matched(raw) || (cold && invalidEq && (raw==0x7007 || raw==7));
	}
	// Align MMIO, HWSP and software on slot zero. No shifted pair.
	static constexpr bool seeded(uint32_t raw,uint32_t) {
		return raw==0;
	}
	static constexpr bool completed(uint32_t raw) {
		// Require W=2 and zero or a mirror in the undocumented nibble.
		// Pin the entire word across STOP. Both HWSP events are mandatory.
		return raw==2 || raw==0x2002;
	}
};
inline void csbReadBarrier()
{
#if defined(__x86_64__)
	__asm__ volatile("lfence" ::: "memory");
#else
	__atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
}

class BcsCsb {
public:
	enum class Result { Pending, SwitchedAway, Unsafe };

	bool arm(uint64_t* page,const BcsLifetime::Ticket& ticket)
	{
		if (!page || (reinterpret_cast<uintptr_t>(page)&4095) || !ticket.tag
			|| ticket.tag>kBcsMaxTag || !ticket.generation) return false;
		for (unsigned i=0;i<kCsbEntries;++i) page[kCsbRingOffset/8+i]=UINT64_MAX;
		reinterpret_cast<uint32_t*>(page)[kCsbTailOffset/4]=kColdCsbTail;
		fEpoch=ticket.generation;
		fTag=ticket.tag;
		fConsumed=fSeen=0;
		fEvent[0]=fEvent[1]=0;
		fLost=false;
		return true;
	}

	// The platform must have established CPU coherency for this HWSP before
	// entering. A fence around these reads does not flush a device cache.
	// An initially empty, exclusive Gen12LP BCS0 cursor reset is mandatory.
	bool pristine(const volatile uint64_t* page,const BcsLifetime::Ticket& t) const
	{
		if (!page || fLost || !fEpoch || t.generation!=fEpoch || t.tag!=fTag
			|| fSeen || fConsumed) return false;
		const auto& cursor=reinterpret_cast<const volatile uint32_t*>(page)[kCsbTailOffset/4];
		if (cursor!=kColdCsbTail) return false;
		csbReadBarrier();
		for (unsigned i=0;i<kCsbEntries;++i)
			if (page[kCsbRingOffset/8+i]!=UINT64_MAX) return false;
		return cursor==kColdCsbTail;
	}

	Result observe(const volatile uint64_t* page,const BcsLifetime::Ticket& t)
	{
		if (fLost || !fEpoch || !page || t.generation!=fEpoch || t.tag!=fTag) return bad();
		const auto& cursor=reinterpret_cast<const volatile uint32_t*>(page)[kCsbTailOffset/4];
		const unsigned a=cursor;
		if (a>=kCsbEntries) return bad();
		csbReadBarrier();
		const unsigned available=(a+kCsbEntries-kColdCsbTail)%kCsbEntries;
		if (available>2 || available<fSeen) return bad();
		// The 46D1 execution004/005 traces have two entries at 1 and 2.
		// Slot 0 and slots 3..11 remain poisoned, including after STOP.
		for (unsigned i=0;i<kCsbEntries;++i)
			if (i!=1 && i!=2 && page[kCsbRingOffset/8+i]!=UINT64_MAX) return bad();
		uint64_t current[2]{};
		for (unsigned i=0;i<available;++i)
			current[i]=page[kCsbRingOffset/8+1+i];
		for (unsigned i=0;i<fConsumed;++i)
			if (current[i]!=fEvent[i]) return bad();
		csbReadBarrier();
		const unsigned second=cursor;
		if (second<a || second>2) return bad();
		fSeen=second;
		csbReadBarrier();
		for (unsigned i=0;i<available;++i)
			if (page[kCsbRingOffset/8+1+i]!=current[i])
				return i<fConsumed ? bad():Result::Pending;
		if (second!=a) return Result::Pending;
		for (unsigned i=fConsumed;i<available;++i) {
			// A tail update may precede either half of the DMA write.
			if (uint32_t(current[i])==UINT32_MAX || (current[i]>>32)==UINT32_MAX)
				return Result::Pending;
			if (!event(current[i],i)) return bad();
			fEvent[i]=current[i];
			++fConsumed;
		}
		return fConsumed==2 ? Result::SwitchedAway : Result::Pending;
	}
private:
	bool event(uint64_t word,unsigned i) const
	{
		const auto to=(word>>15)&0x7ff, away=(word>>47)&0x7ff;
		if (((word>>3)&7)!=3 || ((word>>6)&63)!=0) return false;
		if (i==0) return (word&1) && ((word>>32)&15)==0 && to==fTag && away==0x7ff && ((word>>26)&63)==0;
		return to==0x7ff && away==fTag && ((word>>58)&63)==0
			&& !(word&1) && ((word>>32)&15)==0;
	}
	Result bad() { fLost=true; return Result::Unsafe; }
	uint64_t fEpoch=0,fEvent[2]{};
	unsigned fTag=0,fConsumed=0,fSeen=0;
	bool fLost=false;
};
}
#endif
