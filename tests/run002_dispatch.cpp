// SPDX-License-Identifier: MIT
#include "../experiments/run002/BcsDispatch.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;
struct Mock {
	uint64_t time = 0;
	uint32_t reg[5]{};
	unsigned n = 0;
	unsigned fail = 6;
	bool owned = true;
};
static uint64_t now(void* p) { return ++static_cast<Mock*>(p)->time; }
static bool owned(void* p, const BcsLease&, const BcsProfile&, const GgttPlan&)
{ return static_cast<Mock*>(p)->owned; }
static bool visible(void*) { return true; }
static bool write(void* p, uint32_t offset, uint32_t)
{
	auto& m = *static_cast<Mock*>(p);
	m.reg[m.n++] = offset;
	return m.n != m.fail;
}

int main()
{
	BcsLease lease{0x8086, 0x46d4, 0x1e50, 0x8039, 0, 42};
	BcsProfile profile{0, UINT64_C(0x600000000000011d), 0x22510, 0x22514,
		0x22518, 0x2251c, 0x22550};
	const GgttPlan plan{{0x400000, 4096}, {0x401000, 4096}, {0x402000, 4096},
		{0x404000, 16384}};
	for (unsigned fail = 1; fail <= 6; fail++) {
		Mock m;
		m.fail = fail;
		BcsBroker b{&m, now, owned, visible, write};
		BcsLifetime life;
		BcsLifetime::Ticket t{};
		assert(life.prepare(t));
		lease.device = 0x46d1;
		assert(dispatchBcs(life,t,lease,profile,plan,b,200).attemptedWrites == 0);
		lease.device = 0x46d4;
		m.owned = false;
		assert(dispatchBcs(life,t,lease,profile,plan,b,200).attemptedWrites == 0);
		m.owned = true;
		const auto result = dispatchBcs(life,t,lease,profile,plan,b,200);
		assert(result.attemptedWrites == (fail < 6 ? fail : 5));
		assert(result.loadAttempted == (fail >= 5));
		assert(m.reg[0] == profile.port1Low);
		if (fail >= 5) assert(m.reg[4] == profile.load);
		if (fail == 6) assert(result.state == BcsDispatchState::Published);
		else assert(life.state() == BcsLifetime::Quarantined);
	}
	puts("PASS: fixed BCS dispatch register order, negative admission and ambiguous LOAD quarantine");
}
