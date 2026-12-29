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
void coldObservations() {
	using Result=RcsColdStatus;
	struct Probe {
		unsigned delays=0,clocks=0,mutate=0;
		bool revoke=false,late=false,wide=false,backward=false,drift=false,jump=false;
	} probe;
	auto lease=owner;
	lease.cookie=&probe;
	lease.clock=[](void* c)->int64_t {
		auto& p=*static_cast<Probe*>(c);
		if (pins) {
			++p.clocks;
			if (p.wide && p.clocks==3) elapsed+=51;
		}
		return elapsed;
	};
	lease.delay=[](void* c,unsigned us) {
		auto& p=*static_cast<Probe*>(c);
		assert(!pins && !writes && !off && us==11000 && ++p.delays<=2);
		elapsed+=p.late ? 350000:p.backward ? -1:int(us);
		if (!stuck) regs[0x358/4]+=211200;
		if (p.drift && p.delays==2) regs[0x358/4]+=2000;
		if (p.jump) ++regs[0x35c/4];
		if (p.mutate) regs[p.mutate/4]^=1;
		if (p.revoke) off=true;
	};
	RcsColdReading out[3]{};
	BcsDeviceState state{};
	const auto reset=[&](unsigned mode=0,unsigned el=0) {
		start();
		probe={};
		regs[0x29c/4]=mode;
		regs[0x234/4]=el;
		regs[0x358/4]=17;
		regs[0x35c/4]=2;
		state={el,mode,0x300,0,0,0};
		for (auto& sample:out) sample={1,2,3};
	};
	const auto check=[&](Result expected) {
		assert(Platform::coldClock(lease,epoch,state,out)==expected);
		assert(!writes && pins==unsigned(failLeave));
		for (unsigned i=0;i<3;i++) {
			auto& r=out[i];
			if (expected==Result::Sampled)
				assert(r.ticks==UINT64_C(0x200000011)+i*211200
					&& r.begin==100+i*11000 && r.end==r.begin);
			else assert(r.begin==1 && r.end==2 && r.ticks==3);
		}
	};
	for (unsigned mode:{0u,8u}) for (unsigned el:{0u,1u}) {
		reset(mode,el);
		if (mode && el) {
			check(Result::Lost);
			assert(!transactions);
			continue;
		}
		Platform admission;
		assert(!admission.open(lease,topo) && !admission.lease().cookie);
		reset(mode,el);
		check(Result::Sampled);
		assert(transactions==3 && probe.delays==2);
	}
	for (unsigned reg:{0x80u,0x218u,0x38u,0x34u,0x30u,0x3a0u,0x510u,0x54cu}) {
		reset(); regs[reg/4]=1;
		check(Result::Preimage);
		assert(!probe.clocks && !probe.delays);
	}
	for (unsigned reg:{0x80u,0x98u,0x9cu,0x29cu,0x234u,0x218u,0xd0u,0xb0u,0xb8u,
			0x38u,0x34u,0x30u,0x3cu,0x3a0u,0x510u,0x54cu}) {
		reset(); probe.mutate=reg;
		check(Result::Lost);
		assert(transactions==2 && probe.delays==1);
	}
	for (unsigned i=1;i<=3;i++) {
		reset(); denied=i;
		check(Result::Lost);
		assert(transactions==i && probe.delays==i-1);
	}
	reset(); failLeave=true; check(Result::Lost);
	reset(); probe.revoke=true; check(Result::Lost); assert(transactions==1);
	reset(); off=true; check(Result::Lost); assert(!transactions);
	reset(); state.elsq=0x8001; check(Result::Lost); assert(!transactions);
	reset(); state.miMode=0x200; check(Result::Lost); assert(!transactions);
	reset(); probe.late=true; check(Result::Deadline); assert(transactions==1);
	reset(); probe.backward=true; check(Result::Deadline); assert(transactions==1);
	reset(); elapsed=INT64_MAX; check(Result::Deadline); assert(!transactions);
	reset(); probe.wide=true; check(Result::Unstable); assert(transactions==1);
	reset(); stuck=true; check(Result::Unstable); assert(transactions==2);
	reset(); probe.drift=true; check(Result::Unstable); assert(transactions==3);
	reset(); probe.jump=true; check(Result::Unstable); assert(transactions==2);
	reset(); regs[0x35c/4]=UINT32_MAX; check(Result::Unstable); assert(transactions==1);
	puts("PASS cold RCS 3 modes, atomic triples, 8 preimages, 16 drifts, pin loss, deadlines, no stores, GPU=NOT_RUN");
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
	coldObservations();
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
	// ADL-N clock. For the other source never ask for RPM_CONFIG0
	// or TIMESTAMP_OVERRIDE. Assert the exact offset and read order.
	const auto observe=[](uint32_t mode,uint32_t config) {
		unsigned n=0;
		const auto v=RcsClockSource::sample([&](uint32_t reg) {
			assert(reg==(n ? 0x0d00:0xa26c));
			return ++n==1 ? mode:config;
		});
		assert(n==(mode&1 ? 1u:2u));
		return v;
	};
	const uint32_t xtal[]={24000000,19200000,38400000,25000000,0,0,0,0};
	for (unsigned i=0;i<32;++i) {
		const auto a=observe(0,i*2);
		assert(a.ctc==0 && a.rpm==i*2);
		const auto expected=xtal[i/4]/(8u>>(i%4));
		for (unsigned j=0;j<32;++j) {
			const auto b=observe(0x80000002u,0x80000001u|j*2);
			assert(a.nominalHz(b)==(i==j ? expected:0));
		}
		for (auto bad:{observe(1,0),observe(UINT32_MAX,0),observe(0,UINT32_MAX)})
			assert(!a.nominalHz(bad) && !bad.nominalHz(a) && !bad.nominalHz(bad));
	}
	puts("PASS RCS clock 1024 field pairs, 16 supported encodings, unmapped override never read, GPU=NOT_RUN");
	// The owner verifies other engines during held(). Even slow checks
	// stay mandatory, but they must not inflate the actual counter window.
	for (unsigned fault=0;fault<5;fault++) {
		start();
		Platform q;
		auto checked=owner;
		checked.held=[](void*,uint64_t e) { elapsed+=120; return held(nullptr,e); };
		assert(q.open(checked,topo));
		uint64_t ticks=77;
		regs[0x358/4]=0x1234;
		regs[0x35c/4]=0x123;
		struct Probe { unsigned calls; unsigned fault; } probe{0,fault};
		RcsTimestampWindow window{&probe,[](void* cookie)->int64_t {
			auto& p=*static_cast<Probe*>(cookie);
			assert(pins==1 && !writes && ++p.calls<=2);
			if (p.calls==1) return elapsed;
			if (p.fault==1) regs[0xb0/4]=1; // post-read health check
			if (p.fault==2) off=true; // post-release owner check
			return elapsed+=p.fault==3 ? 51:p.fault==4 ? -1:2;
		},91,94};
		const auto at=elapsed;
		const bool ok=q.timestamp(epoch,ticks,&window);
		assert(elapsed-at>400 && !pins && !writes && probe.calls==2);
		if (fault==1 || fault==2) {
			assert(!ok && ticks==77 && window.begin==91 && window.end==94);
			assert(q.failed() && q.retained() && !q.finish());
		} else {
			assert(ok && ticks==UINT64_C(0x12300001234));
			assert(at<window.begin && window.end<elapsed && window.bounded()==!fault);
			if (!fault) assert(window.end-window.begin==2);
			window.clockUs=nullptr;
			assert(!q.timestamp(epoch,ticks,&window) && !pins && q.finish());
		}
	}
	puts("PASS pinned RCS timestamp windows, slow checks excluded, failed observations withheld, GPU=NOT_RUN");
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
