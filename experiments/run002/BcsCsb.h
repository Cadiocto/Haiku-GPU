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
constexpr unsigned kColdCsbTail=kCsbEntries-1;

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
	Result observe(const volatile uint64_t* page,const BcsLifetime::Ticket& t)
	{
		if (fLost || !fEpoch || !page || t.generation!=fEpoch || t.tag!=fTag) return bad();
		const auto& cursor=reinterpret_cast<const volatile uint32_t*>(page)[kCsbTailOffset/4];
		const unsigned a=cursor;
		if (a>=kCsbEntries) return bad();
		const unsigned available=(a+kCsbEntries-kColdCsbTail)%kCsbEntries;
		if (available>2 || available<fSeen) return bad();
		uint64_t current[2]{};
		for (unsigned i=0;i<available;++i)
			current[i]=page[kCsbRingOffset/8+i];
		if (cursor!=a) return Result::Pending;
		for (unsigned i=0;i<available;++i)
			if (page[kCsbRingOffset/8+i]!=current[i]) return Result::Pending;
		fSeen=available;
		for (unsigned i=0;i<fConsumed;++i)
			if (current[i]!=fEvent[i]) return bad();
		for (unsigned i=fConsumed;i<available;++i) {
			if (current[i]==UINT64_MAX) return Result::Pending; // pointer can precede data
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
		if (i==0) return to==fTag && away==0x7ff && ((word>>26)&63)==0;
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
