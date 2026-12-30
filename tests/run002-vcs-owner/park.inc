// SPDX-License-Identifier: MIT
// Read-only VD0 eviction after the queue has removed its own ELSQ pair.
// Every stable case must preserve both register and global pages verbatim.
namespace parked {
alignas(4096) uint32_t pages[6*1024],before[6*1024],original[1024];
VcsGlobals g{pages,0x120000000,0x2200000};
struct Probe {
	int64_t now;
	unsigned checks,pauses,loseAt;
	bool frozen,reverse,delayed,late;
} state;
const VcsParkLease lease{
	&state,&storage,epoch,regs,
	[](void* p,uint64_t e){
		return p==&state && e==epoch && ++state.checks!=state.loseAt;
	},nullptr,nullptr,
	[](void*){ return state.now; },
	[](void*,unsigned us) {
		assert(us==5);
		++state.pauses;
		if (!state.frozen) state.now+=state.reverse ? -1:state.late ? 20000:5;
		if (state.delayed && state.pauses==2) regs[0x3c/4]=0;
	}};
constexpr VcsEviction complete{145,72,2,1,0x400,0x70000,true};
unsigned count;
void prepare(bool loaded=true)
{
	state={500,0,0,0,false,false,false,false};
	memset(regs,0,sizeof(vd0Pages[0]));
	regs[0x80/4]=g.hwsp();
	regs[0x9c/4]=0x300;
	regs[0x29c/4]=8;
	assert(VcsContext::build(g,0x200000,0x201000,complete.id));
	if (!loaded) return;
	regs[0x38/4]=g.base;
	regs[0x34/4]=regs[0x30/4]=176;
	regs[0x234/4]=complete.status;
	regs[0x3a0/4]=complete.cursor;
	auto* s=reinterpret_cast<uint32_t*>(g.status());
	s[0xbc/4]=2;
	g.status()[9]=(UINT64_C(0x7ff)<<47)|(uint64_t(complete.id)<<15)|9;
	g.status()[10]=(uint64_t(complete.id)<<47)|(UINT64_C(0x7ff)<<15)|8;
	s[0x10c/4]=s[0x100/4]=complete.id;
	s[0x104/4]=complete.error;
	s[0x108/4]=complete.conceal;
}
void check(bool expected,VcsEviction proof=complete)
{
	++count;
	memcpy(before,pages,sizeof(before));
	memcpy(original,regs,sizeof(original));
	assert(VcsEvict::observe(lease,g,proof)==expected);
	assert(!memcmp(before,pages,sizeof(before)) && !memcmp(original,regs,sizeof(original)));
}
void test()
{
	// Same 11-bit CSB identity in three distinct series. A replay of
	// either status store, either ring immediate or a stale receipt fails.
	static_assert(VcsTag::id(0)==0 && VcsTag::id(UINT32_MAX)==0
		&& VcsTag::id(UINT64_MAX)==0 && VcsTag::id(UINT32_MAX-1)!=0);
	for (unsigned turn:{1u,2u}) {
		prepare();
		auto wrapped=complete;
		wrapped.series=turn;
		const unsigned stamp=wrapped.serial=turn*2046+wrapped.id;
		assert(wrapped.sequential());
		check(false,wrapped);
		const unsigned offsets[]={4,35,1024+0x100/4,1024+0x10c/4};
		for (auto at:offsets) pages[at]=stamp;
		check(true,wrapped);
		for (auto at:offsets) {
			pages[at]-=2046;
			check(false,wrapped);
			pages[at]+=2046;
		}
		auto old=wrapped;
		--old.series;
		old.serial-=2046;
		check(false,old);
		auto bad=wrapped;
		++bad.series;
		check(false,bad);
		VcsParkReturn prev{epoch,g.base,176,1,old.serial,old.id,old.series};
		VcsParkReturn next{epoch,g.base,176,1,stamp,wrapped.id,turn};
		assert(next.newer(prev) && !prev.newer(next) && !prev.same(next));
		assert(!next.newer(next));
		++next.id;
		assert(!next.valid(epoch) && !next.newer(prev));
		assert(!VcsContext::build(g,0x200000,0x201000,wrapped.id,false,false,stamp+1));
		assert(!VcsContext::build(g,0x200000,0x201000,wrapped.id,false,false,UINT32_MAX));
		assert(VcsContext::build(g,0x200000,0x201000,wrapped.id,true,false,stamp));
		assert(VcsContext::hcpImage(g,0x200000,stamp));
		assert(!VcsContext::hcpImage(g,0x200000,stamp-2046));
	}
	prepare(false);
	check(true,{});
	check(false);
	for (unsigned i:{0u,1u,2u,11u}) {
		prepare(false);
		g.status()[8+i]=0;
		check(false,{});
	}
	prepare();
	check(true);
	check(false,{});
	for (unsigned i=0;i<16;++i) {
		prepare();
		regs[0x510/4+i]=1;
		check(false);
	}
	for (unsigned i=0;i<12;++i) {
		prepare();
		g.status()[8+i]^=1;
		check(false);
	}
	for (unsigned offset:{0x30,0x34,0x38,0x3c,0x80,0x9c,0xb0,0xb8,0xd0,0x234,0x29c,0x3a0}) {
		prepare();
		regs[offset/4]^=offset==0x9c ? 0x100:offset==0x29c ? 8:offset==0x3c ? 2:1;
		check(false);
	}
	for (unsigned offset:{0xbc,0xc8,0x100,0x104,0x108,0x10c}) {
		prepare();
		reinterpret_cast<uint32_t*>(g.status())[offset/4]^=1;
		check(false);
	}
	for (unsigned word:{4,35}) {
		prepare();
		pages[word]^=1;
		check(false);
	}
	for (unsigned i=0;i<6;++i) {
		prepare();
		auto proof=complete;
		if (i==0) proof.serial=0;
		if (i==1) ++proof.id;
		if (i==2) proof.cursor=0x2002;
		if (i==3) ++proof.status;
		if (i==4) ++proof.error;
		if (i==5) ++proof.conceal;
		check(false,proof);
	}
	for (unsigned i=1;i<=5;++i) {
		prepare();
		state.loseAt=i;
		check(false);
	}
	for (unsigned i=0;i<4;++i) {
		prepare();
		regs[0x3c/4]=1;
		state.frozen=i==1;
		state.reverse=i==2;
		state.late=i==3;
		check(false);
		assert(state.pauses==(i<2 ? 3999u:1u));
	}
	prepare();
	auto after=complete;
	regs[0x234/4]=after.status=(1u<<15)|1;
	regs[0x3a0/4]=after.cursor=0x2002;
	check(true,after);
	for (uint32_t flag:{1u<<1,1u<<12,1u<<13,1u<<17,1u<<30,1u<<7}) {
		regs[0x234/4]=after.status=flag|(1u<<15)|1;
		check(false,after);
		const VcsParkReturn invalid{epoch,g.base,176,after.status,3,3};
		assert(!invalid.valid(epoch));
	}
	VcsParkReturn valid{epoch,g.base,176,(1u<<15)|1,3,3};
	assert(valid.valid(epoch));
	auto missing=valid;
	missing.id=0;
	assert(!missing.valid(epoch));
	missing=valid;
	missing.serial=0;
	assert(!missing.valid(epoch));
	for (uint32_t start:{0u,4096u,g.base+1,0x11fa000u,0x3fe00000u}) {
		auto bad=valid;
		bad.start=start;
		assert(!bad.valid(epoch));
	}
	valid.tail=184;
	assert(!valid.valid(epoch));
	prepare();
	state.delayed=true;
	regs[0x3c/4]=1;
	assert(VcsEvict::observe(lease,g,complete) && state.pauses==2 && !regs[0x3c/4]);
	++count;
	printf("PASS VD0 eviction scenarios=%u STOP=checked ELSQ=empty CSB=matched MMIO_writes=0 VCS=NOT_RUN\n",count);
}
}
