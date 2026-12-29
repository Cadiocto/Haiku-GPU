// SPDX-License-Identifier: MIT
// Test the MMIO transaction in RAM. No physical BAR, CSB or GPU evidence.
#include "NativeRcsPlatform.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace n150_copy;

namespace {
constexpr uint64_t epoch=71,base=8*kLeaseWindow;
constexpr RcsWindowTicket ticket{epoch,9,{base,kLeaseWindow},
	{{base+205*4096,4096},{base+278*4096,4096},{base+495*4096,16*4096}}};
constexpr Topology46d4 topo{epoch,3,1,1};
alignas(4096) uint32_t regs[1024];
unsigned writes,failStore,denied,transactions,pins;
bool stuck,off,failLeave,reverse;
int64_t elapsed;
struct MockUc {
	static void store(volatile uint32_t* page,unsigned reg,uint32_t value) {
		assert(page==regs && pins==1 && !off);
		++writes;
		if (writes==failStore) return;
		auto& word=page[reg/4];
		if (reg==0x9c || reg==0x3a0) {
			if (reg==0x9c && stuck) return;
			word=(word&~(value>>16))|(value&(value>>16));
		} else {
			assert(reg==0x80 || reg==0x30 || reg==0x34 || reg==0x38 || reg==0x3c);
			assert(regs[0x9c/4]==0x300);
			if (reg!=0x80) assert(!value);
			word=value;
		}
	}
};
using Platform=rcs_detail::Platform<MockUc>;
bool held(void*,uint64_t e) { return e==epoch && !off; }
bool enter(void*,uint64_t e,bool) {
	assert(e==epoch && !pins);
	if (++transactions==denied) return false;
	++pins;
	return true;
}
bool leave(void*,uint64_t e,bool) {
	assert(e==epoch && pins==1);
	if (failLeave) return false;
	--pins;
	return true;
}
const RcsRetainedOwner owner{regs,regs,held,enter,leave,
	[](void*)->int64_t { return reverse?elapsed-1:elapsed; },
	[](void*,unsigned n) { assert(pins==1); elapsed+=n; }};
void start() {
	memset(regs,0,sizeof(regs));
	regs[0x29c/4]=8;
	regs[0x9c/4]=0x300;
	regs[0x234/4]=1;
	writes=failStore=denied=transactions=pins=0;
	stuck=off=failLeave=reverse=false;
	elapsed=100;
}
void retired(unsigned ctl,unsigned tag=3) {
	regs[0x510/4]=uint32_t(ticket.layout.context.offset)|0x11d;
	regs[0x514/4]=tag<<5;
	regs[0x3a0/4]=0x2002;
	regs[0x38/4]=ticket.layout.ring.offset;
	regs[0x34/4]=regs[0x30/4]=24;
	regs[0x3c/4]=ctl;
}
bool transaction(Platform& q,bool afterLoad,unsigned ctl,uint32_t status=1,unsigned tag=3,uint64_t serial=9) {
	auto ticket=::ticket;
	ticket.serial=serial;
	const auto l=q.lease();
	assert(l.cookie && l.regs==regs && l.select && l.exclusive(l.cookie,epoch)
		&& !l.exclusive(l.cookie,epoch+1) && !l.enter(l.cookie,epoch));
	assert(Platform::unbound(l.cookie,epoch));
	if (!l.select(l.cookie,ticket) || !l.bind(l.cookie,epoch,ticket.layout.hwsp)) return false;
	assert(!q.finish() && !Platform::unbound(l.cookie,epoch) && regs[0x9c/4]==0x200);
	assert(l.enter(l.cookie,epoch) && !l.enter(l.cookie,epoch) && l.leave(l.cookie,epoch));
	if (afterLoad) {
		retired(ctl,tag);
		regs[0x234/4]=status;
		if (!l.park(l.cookie,epoch)) return false;
		assert(!l.park(l.cookie,epoch) && regs[0x9c/4]==0x300);
		// In the real path this is done by RcsExeclist::detach after
		// rechecking the separate coherent HWSP. No completion inferred.
		regs[0x514/4]=regs[0x510/4]=0;
	}
	if (!l.unbind(l.cookie,epoch)) return false;
	assert(!q.returned().epoch);
	assert(!l.select(l.cookie,ticket) && Platform::unbound(l.cookie,epoch));
	return q.finish() && !q.retained() && !q.failed();
}
}
int main() {
	start();
	NativeRcsPlatform real;
	assert(real.open(owner,topo) && real.finish() && !writes);
	for (unsigned i=0;i<3;++i) {
		start();
		Platform q;
		uint64_t ticks=77;
		assert(!q.timestamp(epoch,ticks) && ticks==77);
		assert(q.open(owner,topo) && !q.timestamp(epoch+1,ticks));
		regs[0x358/4]=0x1234;
		regs[0x35c/4]=i==2 ? UINT32_MAX:3;
		assert(q.open(owner,topo)==false);
		if (i==1) denied=transactions+1;
		assert(q.timestamp(epoch,ticks)==(i==0) && !pins && !writes);
		if (!i) assert(ticks==UINT64_C(0x300001234));
		else assert(ticks==77);
		assert(q.finish()==(i!=2) && q.failed()==(i==2));
	}
	for (unsigned reg:{0x80u,0x9cu,0x29cu,0x234u,0x218u,0xd0u,0xb0u,0xb8u,
			0x38u,0x34u,0x30u,0x3cu,0x3a0u,0x510u,0x54cu}) {
		start();
		Platform q;
		regs[reg/4]^=(reg==0x29c?8u:reg==0x9c?0x100u:1u);
		assert(!q.open(owner,topo) && !writes && !pins);
	}
	for (unsigned kind=0;kind<3;++kind) {
		start();
		uint32_t before[1024];
		memcpy(before,regs,sizeof(regs));
		Platform q;
		assert(q.open(owner,topo));
		assert(transaction(q,kind!=0,kind==2) && !pins && writes==(kind==0?4u:kind==1?8u:9u));
		assert(!memcmp(before,regs,sizeof(regs)));
	}
	for (unsigned status:{1u,0x8001u}) {
		start();
		Platform q;
		assert(q.open(owner,topo) && transaction(q,true,1,status));
		const auto proof=q.returned();
		const auto read=[](uint32_t offset) {
			assert(offset>=0x2000 && offset<0x3000);
			return regs[(offset-0x2000)/4];
		};
		assert(proof.status==status && !proof.valid(epoch+1) && proof.matches(epoch,read));
		regs[0x9c/4]^=0x100;
		assert(proof.matches(epoch,read));
		for (unsigned reg:{0x80u,0x98u,0x9cu,0x29cu,0x234u,0x218u,0xd0u,0xb0u,0xb8u,
			0x38u,0x34u,0x30u,0x3cu,0x3a0u,0x510u,0x54cu}) {
			regs[reg/4]^=1;
			assert(!proof.matches(epoch,read));
			regs[reg/4]^=1;
		}
	}
	for (unsigned mode=0;mode<9;++mode) {
		start();
		Platform first,second;
		assert(first.open(owner,topo) && transaction(first,true,1,0x8001));
		auto prior=first.returned();
		assert(prior.tag==3 && prior.serial==9 && prior.valid(epoch));
		if (mode==1) prior.epoch++;
		if (mode==2) prior.status=1;
		if (mode==3) prior.tag=2046;
		if (mode==4) prior.serial=0;
		if (mode==5) prior.irq^=4;
		if (mode<=5) {
			assert(!second.open(owner,topo,mode?&prior:nullptr));
			continue;
		}
		assert(second.open(owner,topo,&prior));
		bool ok=transaction(second,true,1,1,mode==7?3:4,mode==6?9:10);
		assert(ok==(mode==8));
		if (ok) assert(second.returned().newer(prior) && !prior.newer(second.returned()));
		else assert(!second.returned().epoch);
	}
	puts("PASS RCS repeat, previous tuple required, stale serial and tag, sticky 0x8001");
	for (unsigned n=1;n<=9;++n) {
		start();
		Platform q;
		failStore=n;
		assert(q.open(owner,topo) && !transaction(q,true,1) && q.failed() && q.retained());
		assert(writes==n && !q.finish() && !pins && !q.lease().cookie && !q.returned().epoch);
	}
	for (unsigned n=0;n<6;++n) {
		start();
		Platform q;
		assert(q.open(owner,topo));
		auto l=q.lease();
		auto invalid=ticket;
		invalid.layout.ring=invalid.layout.hwsp;
		assert(!l.select(l.cookie,invalid) && !writes && l.select(l.cookie,ticket));
		if (n==0) {
			denied=transactions+1;
			assert(!l.bind(l.cookie,epoch,ticket.layout.hwsp) && !writes);
			assert(l.unbind(l.cookie,epoch) && !q.failed() && q.finish());
		} else if (n==1 || n==2 || n==3) {
			stuck=n==1;
			reverse=n==2;
			failLeave=n==3;
			assert(!l.bind(l.cookie,epoch,ticket.layout.hwsp) && q.failed() && !q.finish());
			assert(elapsed<=20100);
		} else {
			assert(l.bind(l.cookie,epoch,ticket.layout.hwsp));
			retired(1);
			if (n==4) regs[0x38/4]+=4096;
			else regs[0x3a0/4]=1;
			assert(!l.park(l.cookie,epoch) && writes==2 && !q.finish());
		}
	}
	puts("PASS RCS0 UC owner, 15 cold refusals, 3 exact returns, 9 interrupted stores, 6 guard failures, 3 timestamp trials, 2 park returns and 32 drifts, RAM only GPU=NOT_RUN");
}
