// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RCS_GATE_CORE_H
#define RENKU_RUN002_RCS_GATE_CORE_H
#include "N150GateCore.h"
#include "NativeRcsGrant.h"

#ifdef N150_DESKTOP_SESSION
namespace n150_gate {
#if defined(N150_GATE_KERNEL) && !defined(N150_GATE_DEFINE)
extern n150_rcs_grant sRcsGrant;
#else
// The retained desktop is the only issuer. Borrow the existing protected
// UC view under its lock, never map a second writer. Its seven BCS slots
// become immutable neighbours, including any nonzero firmware originals.
namespace rcs {
struct Grant {
	n150_rcs_ticket ticket;
	uint64_t serial;
	uint32_t area;
	uint64_t original[512],shadow[512];
	bool returning;
};
static Grant grant{};

inline bool pin(const GgttLock& lock,bool recovery)
{
	const uint64_t word=sample();
	return lock.working() || (recovery && (word&Pins)==Restore && lock.live(true));
}

inline bool exact(const GgttLock& lock,const n150_rcs_ticket& t,bool recovery)
{
	const auto& g=state.ggtt;
	return t.serial && !t.reserved && pin(lock,recovery) && g.phase==Ggtt::RcsOwned
		&& (recovery || !grant.returning) && g.ownerEpoch==t.epoch
		&& g.ownerToken==get(g.token) && grant.area && get(g.areas[1])==grant.area
		&& g.writable && !__builtin_memcmp(&t,&grant.ticket,sizeof(t));
}

inline bool same(const GgttLock& lock,const uint64_t (&words)[512],bool recovery)
{
	const auto* cpu=state.ggtt.writable;
	if (!cpu || !pin(lock,recovery)) return false;
	for (unsigned i=0;i<512;++i)
		if (cpu[i]!=words[i]) return false;
	return pin(lock,recovery);
}

inline bool bcsSlot(unsigned i)
{
	for (auto j:state.ggtt.issued.slots)
		if (i==j) return true;
	return false;
}

inline bool pte(uint64_t word)
{
	return (word&4095)==1 && word>4095 && word<kHostLimit;
}

inline bool claim(uint64_t epoch,uint64_t until,n150_rcs_ticket* out)
{
	if (!out) return false;
	*out={};
	GgttLock lock(epoch);
	const auto w=sample();
	auto& g=state.ggtt;
	if ((w&Pins)!=Work || (w&(Shared|MayClone|Revoking))!=(Shared|MayClone)
		|| !lock.working() || g.phase!=Ggtt::Claimed || !g.admitted || !g.sealed
		|| !get(g.areas[1]) || get(g.count)!=2 || !exactGrant(&g.issued)
		|| !g.writable || g.ownerEpoch!=epoch || grant.ticket.serial
		|| grant.serial==UINT64_MAX || !pageMatches(g,true)) return false;
	const auto start=vaTime();
	if (!start || until<=start || until>INT64_MAX || until-start>400000) return false;
	// Never infer ownership from a zero. The *entire* page already
	// belongs to this epoch and has passed VM alias and BAR checks.
	unsigned run=0,context=512;
	for (unsigned i=0;i<512;++i) {
		const auto v=g.writable[i];
		if (v==UINT64_MAX || g.writable[i]!=v || (bcsSlot(i) && !pte(v))) return false;
		grant.original[i]=grant.shadow[i]=v;
		if (bcsSlot(i) || v!=g.baseline[i] || !inactiveEntry(g,i,v)) run=0;
		else if (++run==16 && context==512) context=i-15;
	}
	if (context==512) return false;
	n150_rcs_ticket ticket{};
	for (unsigned i=0;i<16;++i) ticket.slots[i+2]=uint16_t(context+i);
	unsigned extras=0;
	for (unsigned i=0;i<511 && extras<2;++i)
		if ((i<context || i>=context+16) && !bcsSlot(i)
			&& grant.original[i]==g.baseline[i] && inactiveEntry(g,i,grant.original[i]))
			ticket.slots[extras++]=uint16_t(i);
	if (extras!=2 || !same(lock,grant.original,false)) return false;
	const auto now=vaTime();
	if (now<start || now>=until || !lock.working() || (sample()&Pins)!=Work) return false;
	ticket.epoch=epoch;
	ticket.serial=++grant.serial;
	ticket.index=g.issued.index;
	grant.ticket=ticket;
	grant.area=get(g.areas[1]);
	grant.returning=false;
	g.phase=Ggtt::RcsOwned;
	*out=ticket;
	return true;
}

inline bool holds(const n150_rcs_ticket* t,bool recovery)
{
	if (!t) return false;
	GgttLock lock(t->epoch,recovery);
	return exact(lock,*t,recovery);
}

inline bool load(const n150_rcs_ticket* t,unsigned i,uint64_t* out,bool recovery)
{
	if (!t || !out || i>=512) return false;
	GgttLock lock(t->epoch,recovery);
	if (!exact(lock,*t,recovery)) return false;
	const uint64_t word=state.ggtt.writable[i];
	if (word!=grant.shadow[i] || !pin(lock,recovery)) return false;
	*out=word;
	return true;
}

inline bool store(const n150_rcs_ticket* t,unsigned i,uint64_t value)
{
	const bool recovery=!value;
	if (!t || i>=511 || (value && !pte(value))) return false;
	GgttLock lock(t->epoch,recovery);
	if (!exact(lock,*t,recovery) || bcsSlot(i)
		|| grant.original[i]!=state.ggtt.baseline[i]
		|| !inactiveEntry(state.ggtt,i,grant.original[i])) return false;
	unsigned slot=0;
	while (slot<18 && t->slots[slot]!=i) ++slot;
	if (slot==18 || (recovery ? !pte(grant.shadow[i]) : grant.shadow[i]!=grant.original[i]))
		return false;
	// Zero is a release operation, never a request to discard firmware
	// metadata. The only possible return value is the exact original.
	if (recovery) value=grant.original[i];
	else {
		if (intersects(state.ggtt.stolen,value-1,4096)) return false;
		for (auto word:grant.shadow)
			if ((word&1) && (word>>12)==(value>>12)) return false;
	}
	if (!same(lock,grant.shadow,recovery)) return false;
	auto* p=const_cast<volatile uint64_t*>(state.ggtt.writable)+i;
	if (*p!=grant.shadow[i] || !pin(lock,recovery)) return false;
	if (recovery) grant.returning=true;
	grant.shadow[i]=value;
	*p=value;
	return *p==value && pin(lock,recovery);
}

// As in NativeGpuMmio::ioInvalidate on UC Gen12, no legacy WB flush.
// Every aligned PTE store has already had an immediate posting read.
inline bool sync(const n150_rcs_ticket* t,bool recovery)
{
	if (!t) return false;
	GgttLock lock(t->epoch,recovery);
	if (!exact(lock,*t,recovery)) return false;
	__atomic_thread_fence(__ATOMIC_SEQ_CST);
	return same(lock,grant.shadow,recovery);
}

inline bool release(const n150_rcs_ticket* t)
{
	if (!t) return false;
	GgttLock lock(t->epoch,true);
	if (!exact(lock,*t,true) || ((sample()&Pins)!=Work && (sample()&Pins)!=Restore)
		|| __builtin_memcmp(grant.shadow,grant.original,sizeof(grant.original))
		|| !same(lock,grant.original,true)) return false;
	grant.ticket={};
	grant.area=0;
	state.ggtt.phase=Ggtt::Claimed;
	return true;
}
}
#ifndef N150_GATE_DEFINE
static
#endif
n150_rcs_grant sRcsGrant __attribute__((unused))={
	1,sizeof(n150_rcs_grant),rcs::claim,rcs::holds,rcs::load,rcs::store,rcs::sync,rcs::release
};
#endif
}
#endif
#endif
