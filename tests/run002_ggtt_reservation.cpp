// SPDX-License-Identifier: MIT
#include "../experiments/run002/GgttReservation.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;

struct Fake {
	bool held = true, invalidate = true, mutateFailure = true;
	unsigned writes = 0, flushes = 0, stop = 0;
	uint64_t slots[18]{0,2,4,0,6,0,8,0};
};
static bool held(void* c) { return static_cast<Fake*>(c)->held; }
static bool read(void* c,uint64_t off,uint64_t& value)
{
	assert(off >= 4096 && off <= 18*4096 && !(off & 4095));
	value = static_cast<Fake*>(c)->slots[off/4096-1];
	return true;
}
static bool write(void* c,uint64_t off,uint64_t value)
{
	auto& f = *static_cast<Fake*>(c);
	assert(f.held && off >= 4096 && off <= 17*4096 && !(off & 4095));
	const bool done = ++f.writes != f.stop;
	if (done || f.mutateFailure) f.slots[off/4096-1] = value;
	return done;
}
static bool invalidate(void* c)
{
	auto& f = *static_cast<Fake*>(c); ++f.flushes; return f.invalidate;
}
int main()
{
	GgttPlan plan{{4096,4096},{8192,4096},{12288,4096},{16384,16384}};
	const uint64_t entries[]{0x5001,0x9001,0x7001,0x3001,0x8001,0x2001,0x6001};
	GgttSpan scanout{32768,4096};
	for (unsigned i = 0; i <= 7; ++i) {
		Fake f; f.stop = i;
		GgttReservation g({&f,held,read,write,invalidate});
		const GgttSpan collision{8192,4096};
		assert(g.install(plan,scanout,&collision,1,entries) == GgttInstall::Refused && !f.writes);
		f.slots[6] |= 1;
		assert(g.install(plan,scanout,nullptr,0,entries) == GgttInstall::Refused && !f.writes);
		f.slots[6] &= ~1;
		auto s = g.install(plan,scanout,nullptr,0,entries);
		assert(s == (i ? GgttInstall::CleanupRequired : GgttInstall::Installed));
		assert(g.install(plan,scanout,nullptr,0,entries) == GgttInstall::CleanupRequired);
		f.held = false;
		assert(!g.restore());
		f.held = true;
		f.invalidate = false;
		assert(!g.restore()); // All words may be restored, but the TLB isn't known clean.
		f.invalidate = true;
		assert(g.restore());
		const Fake original;
		for (unsigned p = 0; p < 8; ++p) assert(f.slots[p] == original.slots[p]);
	}
	Fake f;
	GgttReservation g({&f,held,read,write,invalidate});
	assert(g.install(plan,scanout,nullptr,0,entries) == GgttInstall::Installed);
	f.slots[6] = 0xdead01;
	assert(!g.restore() && f.slots[6] == 0xdead01 && f.writes == 7);
	uint64_t render[GgttReservation::kRcsPteCount]{};
	for (unsigned i=0;i<GgttReservation::kRcsPteCount;++i) render[i]=0x100000+i*4096+1;
	const GgttSpan ring{4096,4096}, context{8192,16*4096}, panel{18*4096,4096};
	for (unsigned uncertain=0;uncertain<=GgttReservation::kRcsPteCount;++uncertain) {
		Fake r;
		GgttReservation tx({&r,held,read,write,invalidate});
		assert(tx.installRcs(ring,context,panel,nullptr,0,render)==GgttInstall::Refused && !r.writes);
		for (auto& value:r.slots) value=0;
		const GgttSpan collision{5*4096,4096};
		assert(tx.installRcs(ring,context,panel,&collision,1,render)==GgttInstall::Refused);
		r.stop=uncertain;
		assert(tx.installRcs(ring,context,panel,nullptr,0,render)
			==(uncertain ? GgttInstall::CleanupRequired : GgttInstall::Installed));
		assert(tx.restore() && tx.restore());
		for (auto value:r.slots) assert(value==0);
	}
	puts("PASS: transactional GGTT writes, all 7 BCS and 17 RCS uncertain points, revocation, conflict, exact restore and TLB failures");
}
