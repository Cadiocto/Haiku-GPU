// SPDX-License-Identifier: MIT
// Included only by the Linux model. Child isolation gives every mutation
// a fresh screen, pin, aperture, clock, and exactly one boot exercise.
namespace guard11 {
enum Kind { Register, Pte, CsbTail, CsbEntry, Nonce, Semaphore, Owner, Leave, Deadline, Control, LateWait, LateOwner, LateSq, LatePte, LateStop, LateWake, LateTes };
struct Sample {
	const char* name;
	Kind kind;
	unsigned offset=0;
	uint32_t value=0;
};
static constexpr Sample faults[]={
	// Exact TL11 register changes, applied independently, on both routes.
	{"guc",Register,0xc000,0}, {"guc_dma",Register,0xc314,1}, {"eq_valid",Register,0x22234,0},
	{"ring",Register,0x2203c,1}, {"queue",Register,0x22234,128},
	{"eir",Register,0x220b0,1}, {"not_idle",Register,0x2209c,0},
	{"mode",Register,0x2229c,0}, {"hwsp",Register,0x22080,0x24000},
	{"stop",Register,0x2209c,0x300}, {"esr",Register,0x220b8,1},
	{"cursor",Register,0x223a0,0x303}, {"active",Register,0x22234,4},
	{"unreadable",Register,0x22234,UINT32_MAX},
	{"active1",Register,0x22234,8}, {"pending_load",Register,0x22234,1u<<30},
	{"two_pending_loads",Register,0x22234,2}, {"mode_drift",Register,0x2229c,0x18},
	{"start",Register,0x22038,4096}, {"head",Register,0x22034,8},
	{"tail",Register,0x22030,8}, {"cursor_read",Register,0x223a0,0x30b},
	{"cursor_write",Register,0x223a0,0xb03}, {"hwsp_mmio",Register,0x22080,UINT32_MAX},
	{"csb_tail",CsbTail}, {"csb_entry",CsbEntry}, {"nonce",Nonce},
	{"sq7",Register,0x22548,1}, {"sq_high",Register,0x22514,0x20000000},
	{"pte_ring",Pte,0}, {"pte_hwsp",Pte,1}, {"pte_evidence",Pte,2},
	{"pte_ctx0",Pte,3}, {"pte_ctx1",Pte,4}, {"pte_ctx2",Pte,5}, {"pte_ctx3",Pte,6},
	{"neighbour",Pte,511}, {"owner",Owner}, {"leave",Leave}, {"clock",Deadline}
};
static constexpr Sample control{"control",Control};
static constexpr uint32_t ports[]={0x22518,0x2251c,0x22510,0x22514,0x22550};
static const Sample* sample;
static const BcsBroker* source;
static uint64_t deadline;
static unsigned target,attempts;
static uint32_t port,value,before[16];
static bool inside,injected,observed;

static bool restored()
{
	for (unsigned i=0;i<16;++i) if (reg(kQueueBase+4*i)!=seed(i)) return false;
	return true;
}

static void inject()
{
	assert(!injected && !observed && !publications && !loads && !reg(0x22550));
	assert(f.active && f.slLive && f.dataLive && ggttSet==7 && !ggttClear && words==target);
	assert(reg(0x22080)==windows::address(1) && (reg(0x223a0)&0xffff)==0xb0b);
	assert(reg(0x2229c)==8 && reg(0x2209c)==0x200 && reg(0x22234)==1);
	assert(!reg(0x2203c) && !reg(0x220b0) && !reg(0x220b8));
	auto* hwsp=f.data[kPageCount+1];
	auto* evidence=reinterpret_cast<uint32_t*>(f.data[kPageCount+2]);
	auto& tail=reinterpret_cast<uint32_t*>(hwsp)[kCsbTailOffset/4];
	auto& entry=hwsp[kCsbRingOffset/8+kCsbEntries-1];
	assert(tail==kColdCsbTail && entry==UINT64_MAX && evidence[0]==kPoison);
	auto& page=windows::image[windows::selected()];
	const auto& d=*sample;
	switch (d.kind) {
		case Register:
			assert(reg(d.offset)!=d.value);
			reg(d.offset)=d.value;
			break;
		case LatePte: case Pte: {
			const auto i=d.offset==511 ? 511:windows::slot(d.offset);
			assert(windows::last[i]==page[i]);
			// Don't count the *foreign* change as a driver PTE store.
			page[i]^=4096;
			windows::last[i]=page[i];
			break;
		}
		case CsbTail: tail=0; break;
		case CsbEntry: entry^=1; break;
		case Nonce: evidence[0]^=1; break;
		case LateWait: case Semaphore: {
			auto& token=reinterpret_cast<uint32_t*>(hwsp)[kBcsPreemptOffset/4];
			assert(!token);
			token=1;
			break;
		}
		case Owner: panelRevoke(2); break;
		case LateOwner: panelRevoke(1); break;
		case LateWake: assert(reg(0x130044)&1); reg(0x130044)=reg(0xa188)=0; break;
		case LateTes:
			assert(f.get<uint32_t>(28)==(tes|rtps));
			f.put(28,rtps);
			break;
		case LateSq: reg(kQueueBase+60)^=0x1000; break;
		case LateStop: reg(0x2209c)|=0x100; break;
		case Deadline:
			assert(f.tick<deadline);
			// Monotonic expiry inside the register's own guard. No clock
			// regression or synthetic failure from the write callback.
			f.tick=deadline-1;
			break;
		case Leave: case Control: break;
	}
	memcpy(retainedGtt,page,sizeof page);
	injected=true;
}

// The callback names the attempted register. Only an accepted screen pin
// *inside this call* is the intervention point. No guard count or timing
// assumption about dispatch's independent stillOwned checks is involved.
static void tick()
{
	if (sample && sample->kind>=LateWait && inside && port==ports[target] && !injected) {
		inject();
		for (unsigned i=0;i<16;++i) before[i]=reg(kQueueBase+4*i);
	}
}

static void enter()
{
	if (!port) return;
	assert(!inside && !loads && !publications && !reg(0x22550));
	inside=true;
	if ((loss==Descriptor && port==ports[0]) || (loss==Load && port==ports[4]))
		changeContext();
	if (sample && port==ports[target] && sample->kind<LateWait) inject();
	for (unsigned i=0;i<16;++i) before[i]=reg(kQueueBase+4*i);
}

static void leave()
{
	if (!port) return;
	assert(inside && !publications);
	const bool isLoad=port==ports[4];
	const bool wrote=isLoad ? reg(port)!=0 : reg(port)!=before[(port-kQueueBase)/4];
	if (wrote) {
		assert(reg(port)==value);
		if (isLoad) { assert(words==4 && !loads); ++loads; }
		else ++words;
	}
	if (sample) {
		for (unsigned i=0;i<16;++i) {
			const unsigned at=kQueueBase+4*i;
			assert(reg(at)==(wrote && port==at ? value:before[i]));
		}
		assert(reg(0x22550)==loads);
		if (port==ports[target]) {
			assert(injected && !observed);
			observed=true;
			printf("TL11_GUARD step=%u check=%s wrote=%u words=%u loads=%u\n",
				target,sample->name,unsigned(wrote),words,loads);
			assert(wrote==(sample->kind==Control || sample->kind==Leave));
			// Revoke the actual issuer between store and successful guard
			// exit. In particular a visible LOAD must never be retried.
			if (sample->kind==Leave) panelRevoke(2);
		} else assert(wrote);
	}
	inside=false;
}

static bool write(void* cookie,uint32_t offset,uint32_t data)
{
	assert(source && cookie==source->cookie && !port && attempts<5 && offset==ports[attempts]);
	++attempts;
	port=offset;
	value=data;
	const bool ok=source->write32(cookie,offset,data);
	assert(!inside);
	port=0;
	return ok;
}

static void verify(int32_t rc,const n150_platform_status_v2& proof)
{
	printf("TL11_END words=%u loads=%u submitted=%u verified=%u pte=%u/%u active=%u released=%u panel=%u\n",
		words,loads,ledger.submitted,ledger.verified,ggttSet,ggttClear,
		unsigned(f.active),unsigned(f.released),unsigned(panelReturned()));
	assert(!port && !source && !inside && merges==1);
	const auto k=sample->kind;
	if (k==Control) {
		assert(attempts==5 && injected && observed);
		verifyReturn(rc,proof);
		return;
	}
	assert(injected && observed && attempts==target+1 && rc!=B_OK);
	assert(words==target+unsigned(k==Leave && target<4) && loads==unsigned(k==Leave && target==4));
	assert(!ledger.submitted && !ledger.verified && proof.firstFailure);
	assert(!publications && !copies && !fills && reg(0x22550)==loads);
	assert(ggttSet==7 && !reg(0x101008));
	if (k==Deadline) {
		assert(f.tick>=deadline && !ledger.teardown && ledger.outcome==N150_FAILED);
		assert(!proof.cleanupStatus && proof.v1.picture==1 && proof.dmaTransition==N150_DMA_RESTORED);
		assert(restored() && ggttClear==7 && !memcmp(windows::initial,windows::image,sizeof windows::image));
		assert(reg(0x22080)==0x24000 && (reg(0x223a0)&0xffff)==ringTest::parkedCursor() && reg(0x2229c)==8);
		assert(reg(0x2209c)==(ringTest::initialStop() ? 0x300u:0x200u));
		assert(!f.active && f.released && !f.power && !f.display && !f.dataLive && !f.slLive && !f.pictureLive);
		assert(f.get<uint64_t>(32)==fw && f.get<uint32_t>(28)==rtps && f.commands==10);
		assert(ringTest::contexts==3 && ringTest::drains==3 && !f.oldViews && !f.registerViews);
		assert(!windows::live && !vaTest::ro && panelReturned());
		return;
	}
	assert(rc==B_BUSY && ledger.outcome==N150_QUARANTINED && ledger.teardown && proof.cleanupStatus);
	assert(proof.dmaTransition==N150_DMA_QUARANTINED && !ggttClear);
	assert(f.active && !f.released && f.dataLive && f.slLive && f.power && f.display);
	assert(f.get<uint64_t>(32)!=fw && f.get<uint32_t>(28)==(k==LateTes ? rtps:(tes|rtps)) && ringTest::drains==1);
	assert(windows::live && !panelReturned());
	assert(!memcmp(retainedGtt,windows::image[windows::selected()],sizeof retainedGtt));
}

static void run()
{
	unsigned cases=0;
	const auto one=[&](vaTest::Mode09 route,ringTest::Case mode,unsigned step,const Sample& d) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			printf("TL11_CASE route=%u mode=%d step=%u check=%s\n",unsigned(route),int(mode),step,d.name);
			vaTest::target=16;
			vaTest::path=route;
			vaTest::mode=vaTest::Good;
			windows::test=windows::First;
			ringTest::trial=mode;
			sample=&d;
			target=step;
			_exit(bootOwner(Joined)?0:1);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
		++cases;
	};
	using namespace ringTest;
	for (auto route:{vaTest::Inherited,vaTest::Mixed}) {
		for (auto mode:{Valid,Cleared,InitialStop,InitialStopCleared}) one(route,mode,4,control);
		for (auto mode:{LegacyCleared,LegacyValid}) one(route,mode,4,control);
		for (auto mode:{Valid,InitialStop})
			for (unsigned step=0;step<5;++step)
				for (const auto& d:faults) one(route,mode,step,d);
	}
	printf("PASS TL11 %u model sessions, five guarded stores, CTL/STOP, legacy, cancellation and retention\n",cases);
}
}

// check.sh renames only the real dispatch definition in its own object.
// Keep the original cookie, callbacks, policy, lifetime and return value.
namespace n150_copy {
decltype(dispatchBcs) realDispatchBcs;
BcsDispatchResult dispatchBcs(BcsLifetime& state,BcsLifetime::Ticket ticket,const BcsLease& lease,
	const BcsProfile& profile,const GgttPlan& plan,const BcsBroker& broker,uint64_t until,uint64_t floor)
{
	if (!windows::test && !loss)
		return realDispatchBcs(state,ticket,lease,profile,plan,broker,until,floor);
	assert(!guard11::source && broker.write32);
	guard11::source=&broker;
	guard11::deadline=until;
	auto traced=broker;
	traced.write32=guard11::write;
	const auto result=realDispatchBcs(state,ticket,lease,profile,plan,traced,until,floor);
	guard11::source=nullptr;
	return result;
}
}
