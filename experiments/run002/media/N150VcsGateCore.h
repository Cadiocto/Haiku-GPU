// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_N150_VCS_GATE_CORE_H
#define RENKU_RUN002_N150_VCS_GATE_CORE_H
#include "N150GateCore.h"
#include "NativeVcsGrant.h"

#ifdef N150_DESKTOP_SESSION
namespace n150_gate {
#if defined(N150_GATE_KERNEL) && !defined(N150_GATE_DEFINE)
extern n150_vcs_grant sVcsGrant;
#else
// The existing kernel GGTT writer is the sole authority. Preserve the
// complete page including the seven live BCS PTEs and slot 511. Exclusive
// VCS phase denies BCS detach and RCS claim until exact restoration.
namespace vcs {
constexpr Ggtt::Phase owned=static_cast<Ggtt::Phase>(0x56435330u);
struct Grant {
	n150_vcs_ticket ticket;
	uint64_t serial,iova;
	uint32_t area,count;
	uint64_t original[512];
	bool attempted,returning;
};
static Grant grant{};

inline bool pin(const GgttLock& lock,bool recovery)
{
	return lock.working() || (recovery && (sample()&Pins)==Restore && lock.live(true));
}
inline bool exact(const GgttLock& lock,const n150_vcs_ticket& t,bool recovery)
{
	const auto& g=state.ggtt;
	return t.serial && !t.reserved && pin(lock,recovery) && g.phase==owned
		&& (recovery || !grant.returning) && g.ownerEpoch==t.epoch
		&& g.ownerToken==get(g.token) && grant.area && get(g.areas[1])==grant.area
		&& g.writable && !__builtin_memcmp(&t,&grant.ticket,sizeof(t));
}
inline unsigned first() { return (grant.ticket.base>>12)&511; }
inline bool same(const GgttLock& lock,bool recovery)
{
	const auto* cpu=state.ggtt.writable;
	if (!cpu || !pin(lock,recovery)) return false;
	for (unsigned i=0;i<512;++i) {
		const unsigned j=i-first();
		const uint64_t expected=j<grant.count ? grant.iova+4096*j+1:grant.original[i];
		if (cpu[i]!=expected) return false;
	}
	return pin(lock,recovery);
}

inline bool claim(uint64_t e,uint64_t until,n150_vcs_ticket* out)
{
	if (!out) return false;
	*out={};
	GgttLock lock(e);
	const auto w=sample();
	const auto start=vaTime();
	auto& g=state.ggtt;
	if ((w&Pins)!=Work || (w&(Shared|MayClone|Revoking))!=(Shared|MayClone)
		|| !lock.working() || g.phase!=Ggtt::Claimed || !g.admitted || !g.sealed
		|| !get(g.areas[1]) || get(g.count)!=2 || !exactGrant(&g.issued)
		|| !g.writable || g.ownerEpoch!=e || grant.ticket.serial || grant.serial==UINT64_MAX
		|| g.issued.index<8 || g.issued.index>=511 || !pageMatches(g,true)
		|| !start || until<=start || until>INT64_MAX || until-start>400000) return false;
	unsigned run=0,base=512;
	for (unsigned i=0;i<512;++i) {
		const auto v=g.writable[i];
		if (v==UINT64_MAX || g.writable[i]!=v) return false;
		for (auto j:g.issued.slots)
			if (i==j && ((v&4095)!=1 || v<=4095 || v>=kHostLimit)) return false;
		grant.original[i]=v;
		if (v!=g.baseline[i] || !inactiveEntry(g,i,v)) run=0;
		else if (++run==6 && base==512) base=i-5;
	}
	if (base==512 || !same(lock,false)) return false;
	const auto now=vaTime();
	if (now<start || now>=until || !lock.working() || (sample()&Pins)!=Work) return false;
	grant.ticket={e,++grant.serial,uint32_t(g.issued.index*0x200000+base*4096),0};
	grant.area=get(g.areas[1]);
	grant.attempted=grant.returning=false;
	g.phase=owned;
	*out=grant.ticket;
	return true;
}

// The caller checks idle/evicted before install and after STOP before
// release, as well as exact pre-sealed VCS global IOVAs and permissions.
inline bool install(const n150_vcs_ticket* t,uint64_t va)
{
	if (!t || !va || va%4096 || va>kHostLimit-6*4096) return false;
	GgttLock lock(t->epoch);
	if (!exact(lock,*t,false) || grant.attempted || !same(lock,false)
		|| intersects(state.ggtt.stolen,va,6*4096)) return false;
	for (auto v:grant.original)
		if ((v&1) && (v>>12)>=(va>>12) && (v>>12)<(va>>12)+6) return false;
	grant.attempted=true;
	grant.iova=va;
	auto* p=const_cast<volatile uint64_t*>(state.ggtt.writable)+first();
	for (unsigned i=0;i<6;++i) {
		const uint64_t word=va+4096*i+1;
		const auto slot=first()+i;
		if (!lock.working() || p[i]!=grant.original[slot]
			|| !inactiveEntry(state.ggtt,slot,grant.original[slot])) return false;
		grant.count=i+1;
		p[i]=word;
		if (p[i]!=word || !lock.working()) return false;
	}
	__atomic_thread_fence(__ATOMIC_SEQ_CST);
	return same(lock,false);
}
inline bool bound(const n150_vcs_ticket* t,uint64_t va)
{
	if (!t) return false;
	GgttLock lock(t->epoch);
	return exact(lock,*t,false) && grant.count==6 && grant.iova==va && same(lock,false);
}
inline bool release(const n150_vcs_ticket* t)
{
	if (!t) return false;
	GgttLock lock(t->epoch,true);
	if (!exact(lock,*t,true) || ((sample()&Pins)!=Work && (sample()&Pins)!=Restore)
		|| !same(lock,true)) return false;
	grant.returning=true;
	auto* p=const_cast<volatile uint64_t*>(state.ggtt.writable)+first();
	while (grant.count) {
		const unsigned i=grant.count-1;
		if (!pin(lock,true) || p[i]!=grant.iova+4096*i+1) return false;
		const auto original=grant.original[first()+i];
		p[i]=original;
		if (p[i]!=original || !pin(lock,true)) return false;
		--grant.count;
	}
	__atomic_thread_fence(__ATOMIC_SEQ_CST);
	if (!same(lock,true)) return false;
	grant.ticket={};
	grant.area=0;
	grant.iova=0;
	state.ggtt.phase=Ggtt::Claimed;
	return true;
}
}
#ifndef N150_GATE_DEFINE
static
#endif
n150_vcs_grant sVcsGrant __attribute__((unused))={
	1,sizeof(n150_vcs_grant),vcs::claim,vcs::install,vcs::bound,vcs::release
};
#endif
}
#endif
#endif
