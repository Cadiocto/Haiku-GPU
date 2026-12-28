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
	unsigned seals=0;
	bool revoke=false;
	unsigned revokeAt=0,checks=0,expireAt=0;
};
static uint64_t now(void* p) { return ++static_cast<Mock*>(p)->time; }
static bool owned(void* p, const BcsLease&, const BcsProfile&, const GgttPlan&)
{
	auto& m=*static_cast<Mock*>(p);
	++m.checks;
	return m.owned;
}
static bool visible(void*) { return true; }
static bool write(void* p, uint32_t offset, uint32_t)
{
	auto& m = *static_cast<Mock*>(p);
	m.reg[m.n++] = offset;
	if ((m.revoke && m.n==5) || m.n==m.revokeAt) m.owned=false;
	if (m.n==m.expireAt) m.time=200;
	return m.n != m.fail;
}

int main()
{
	BcsLease lease{0x8086, 0x46d4, 0x1e50, 0x8039, 0, 42};
	BcsProfile profile{0, UINT64_C(0x600000000000011d), 0x22510, 0x22514,
		0x22518, 0x2251c, 0x22550};
	const GgttPlan plan{{0x400000, 4096}, {0x401000, 4096}, {0x402000, 4096},
		{0x404000, 16384}};
	// The check between descriptor stores discharges both obligations.
	// Inject revocation and deadline expiration after every store.
	for (unsigned fault=0;fault<2;++fault) for (unsigned at=0;at<=5;++at) {
		Mock bus;
		if (fault) bus.expireAt=at;
		else bus.revokeAt=at;
		BcsBroker io{&bus,now,owned,visible,write};
		BcsLifetime q;
		BcsLifetime::Ticket tag{};
		assert(q.prepare(tag));
		const auto result=dispatchBcs(q,tag,lease,profile,plan,io,200);
		assert(bus.n==(at ? at:5u));
		assert(result.loadAttempted==(!at || at==5));
		assert(result.state==(at ? BcsDispatchState::Quarantined:BcsDispatchState::Published));
		if (!at) {
			printf("BCS dispatch checks=%u clocks=%llu stores=%u\n",bus.checks,
				static_cast<unsigned long long>(bus.time),bus.n);
			fflush(stdout);
			assert(bus.checks==9 && bus.time==19);
		}
	}
	for (unsigned trial=0;trial<5;++trial) {
		Mock clock;
		clock.time=trial==3 ? uint64_t(INT64_MAX)-10 : trial==4 ? UINT64_MAX:100;
		BcsBroker io{&clock,now,owned,visible,write};
		BcsLifetime state;
		BcsLifetime::Ticket tag{};
		assert(state.prepare(tag));
		const uint64_t deadline=trial==0 ? 90101:trial==1 ? 90102:trial==2 ? 90100:
			trial==3 ? uint64_t(INT64_MAX)+100:90000;
		const auto result=dispatchBcs(state,tag,lease,profile,plan,io,deadline,trial==2 ? 99:0);
		assert(result.loadAttempted==(trial==0));
		assert(clock.n==(trial==0 ? 5u:0u));
		assert(result.state==(trial==0 ? BcsDispatchState::Published:BcsDispatchState::NotPublished));
	}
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
	// The provider can prove a refused callback stopped before MMIO.
	// An accepted LOAD followed by lease loss bypasses even that callback.
	for (unsigned at=1;at<=6;++at) {
		BcsLifetime q;
		Mock io;
		io.fail=at;
		io.revoke=at==6;
		BcsBroker broker{&io,now,owned,visible,write,[](void* c) {
			return ++static_cast<Mock*>(c)->seals==1;
		}};
		BcsLifetime::Ticket tag{};
		assert(q.prepare(tag));
		const auto result=dispatchBcs(q,tag,lease,profile,plan,broker,200);
		assert(io.seals==unsigned(at<6));
		assert(result.state==(at<6 ? BcsDispatchState::Withdrawn:BcsDispatchState::Quarantined));
		assert(!q.withdraw(tag,&io,broker.withdraw) && io.seals==unsigned(at<6));
		BcsLifetime::Ticket next{};
		assert(q.prepare(next)==(at<6));
		if (at<6) {
			assert(next.tag!=tag.tag && q.publish(next));
			assert(!q.withdraw(tag,&io,broker.withdraw) && io.seals==1);
			assert(q.timeout(next) && !q.withdraw(next,&io,broker.withdraw));
		}
	}
	BcsLifetime life;
	Mock m;
	BcsBroker b{&m, now, owned, visible, write};
	BcsLifetime::Ticket first{}, t{};
	struct Drain { bool owner, noReferences; uint64_t generation; } drain{true, false, 0};
	const auto proof = [](void* p, uint64_t g) {
		const auto& d = *static_cast<Drain*>(p);
		return d.owner && d.noReferences && g == d.generation;
	};
	for (unsigned series = 0; series < 2; ++series) {
		for (unsigned i = 1; i <= 2049; ++i) {
			auto next = life.prepareChecked(t);
			if (i > kBcsMaxTag) {
				assert(next == BcsLifetime::PrepareStatus::Exhausted);
				continue;
			}
			assert(next == BcsLifetime::PrepareStatus::Ready && t.tag == i);
			if (!series && i == 1) first = t;
			if (i == 2045) {
				assert(life.cancelBeforePublish(t));
				continue;
			}
			m.n = 0;
			if (series && i == 1) {
				assert(first.tag == t.tag && first.sequence != t.sequence);
				assert(dispatchBcs(life,first,lease,profile,plan,b,m.time+100).attemptedWrites == 0);
				assert(!life.cancelBeforePublish(first));
			}
			assert(dispatchBcs(life,t,lease,profile,plan,b,m.time+100).state
				== BcsDispatchState::Published);
			assert(!life.retire(first,true,true,true,true) || t.generation == first.generation);
			if (t.generation != first.generation) assert(life.retire(t,true,true,true,true));
		}
		drain.generation = t.generation;
		drain.noReferences = false;
		assert(!life.renewTags(&drain,proof));
		drain.noReferences = true;
		drain.owner = false;
		assert(!life.renewTags(&drain,proof));
		drain.owner = true;
		assert(life.renewTags(&drain,proof));
	}
	puts("PASS: fixed BCS dispatch register order, negative admission and ambiguous LOAD quarantine");
}
