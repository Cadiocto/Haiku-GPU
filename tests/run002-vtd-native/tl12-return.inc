// SPDX-License-Identifier: MIT
// Linux joined model only. Intervene at an observed device or custody
// transition, independently of the driver's diagnostic state and clock.
namespace return12 {
enum Point {
	Pte0, Pte1, Pte2, Pte3, Pte4, Pte5, Pte6, Pte7,
	Context, Drained, Disable, Disabled, Root, Latched, OldContext, OldDrained,
	BeforeStop, AfterStop, CachePark, CacheReturn, Count
};
static constexpr const char* names[]={
	"pte0","pte1","pte2","pte3","pte4","pte5","pte6","pte7",
	"context","drained","disable","disabled","root","latched","old_context","old_drained",
	"before_stop","after_stop","cache_park","cache_return","none"
};
static_assert(sizeof names/sizeof *names==Count+1);
enum Fault { Clean, Hws, Cursor, Queue, NoReceipt };
static constexpr const char* channels[]={"clean","hws","csb","sq","no_receipt"};
static Point target;
static Fault fault;
static unsigned index,seen,commands,stop,changedRegister,changedValue;
static bool injected,bound;
static uint64_t root;
static constexpr guard11::Sample cancel{"clock",guard11::Deadline},lost{"leave",guard11::Leave};

// Check the actual module services that back the joined session. Reporter
// probes must balance their own references even while the owner is retained.
static int displayRefs,powerRefs,pciRefs,profileRefs,contractRefs;
static void reference(const char* name,int delta)
{
	int* refs=!strcmp(name,RENKU_N150_DISPLAY_OWNER) ? &displayRefs
		: !strcmp(name,RENKU_N150_AML_VTD) ? &powerRefs
		: !strcmp(name,B_PCI_MODULE_NAME) ? &pciRefs
		: !strcmp(name,RENKU_N150_BOOT_PROFILE) ? &profileRefs
		: !strcmp(name,RENKU_N150_PLATFORM_CONTRACT) ? &contractRefs : nullptr;
	if (refs) {
		*refs+=delta;
		assert(*refs>=0);
	}
}

static void witness(Point p)
{
	if (seen&(1u<<p)) return;
	assert(seen==(1u<<p)-1);
	seen|=1u<<p;
	assert(bound && f.entered && !f.released && f.display && f.power && f.pictureLive);
	assert(ggttClear==(p<Pte7 ? unsigned(p):7u) && guard11::restored());
	assert(reg(0x22080)==0x24000 && (reg(0x223a0)&0xffff)==ringTest::parkedCursor());
	assert((reg(0x2209c)&0x300)==(p==AfterStop && !ringTest::initialStop() ? 0x200u:0x300u));
	if (p!=target) return;
	assert(!injected && !reg(0x22550));
	injected=true;
	// Allow the already posted TES-off command to complete. Any later
	// command, root store, PTE or STOP change is a failure of containment.
	commands=f.commands+unsigned(p==Disable);
	root=f.get<uint64_t>(32);
	stop=reg(0x2209c);
	memcpy(retainedGtt,windows::image[windows::selected()],sizeof retainedGtt);
	switch (fault) {
		case Hws:
			changedRegister=0x22080;
			changedValue=windows::address(1);
			break;
		case Cursor:
			changedRegister=0x223a0;
			changedValue=reg(changedRegister)^(index ? 0x100:1);
			break;
		case Queue:
			assert(index<16);
			changedRegister=guard11::kQueueBase+4*index;
			// A changed but still disabled descriptor must also be refused.
			changedValue=reg(changedRegister)^0x100;
			break;
		default: assert(false);
	}
	assert(reg(changedRegister)!=changedValue);
	reg(changedRegister)=changedValue;
}

static void observe(bool storeGuard)
{
	using namespace ringTest;
	if (ggttSet!=7 || fault==NoReceipt) return;
	if (injected) {
		assert(reg(changedRegister)==changedValue && reg(0x2209c)==stop);
		assert(f.get<uint64_t>(32)==root && f.commands<=commands);
		return;
	}
	if (reg(0x22080)==windows::address(1)) {
		bound=true;
		return;
	}
	if (!bound || reg(0x22080)!=0x24000 || (reg(0x223a0)&0xffff)!=parkedCursor()) return;
	// The binder posts HWS then CSB. The next accepted recovery pin
	// is inside the first actual PTE write. Repeat for each remaining
	// word, then sample the posted seventh before the VT-d handoff.
	if (ggttClear<7) {
		if (storeGuard) witness(Point(ggttClear));
		return;
	}
	if (storeGuard) return;
	witness(Pte7);
	if (contexts<2) return;
	witness(Context);
	if (drains<2) return;
	witness(Drained);
	if (f.get<uint32_t>(24)==0) witness(Disable);
	if (f.active) return;
	witness(Disabled);
	if (f.get<uint64_t>(32)!=fw) return;
	witness(Root);
	if (f.commands<8) return;
	witness(Latched);
	if (contexts<3) return;
	witness(OldContext);
	if (drains<3) return;
	witness(OldDrained);
	if (f.dataLive) {
		// RCS resumes just before BCS. For entry STOP=1 the platform
		// never clears that bit and drops the media wakes instead.
		if (!(reg(0x209c)&0x100)) witness(BeforeStop);
		if (!reg(0xd50)) witness(AfterStop);
		return;
	}
	if (!(reg(0x209c)&0x100) || !(reg(0x1c009c)&0x100)) return;
	witness(CachePark);
	if (reg(0x400c)==0x31) witness(CacheReturn);
}

static void verify(int32_t rc,const n150_platform_status_v2& proof)
{
	using namespace ringTest;
	const bool clean=fault==Clean,missed=fault==NoReceipt;
	const bool cache=!missed && target>=CachePark;
	const bool retained=!clean;
	printf("TL12_END outcome=%u pte=%u words=%u loads=%u active=%u dma=%u commands=%u "
		"stopped=%u data=%u sl=%u window=%u panel=%u refs=%d/%d/%d/%d/%d\n",
		ledger.outcome,ggttClear,words,loads,unsigned(f.active),proof.dmaTransition,f.commands,
		(reg(0x2209c)>>8)&1,unsigned(f.dataLive),unsigned(f.slLive),windows::live,
		unsigned(panelReturned()),displayRefs,powerRefs,pciRefs,profileRefs,contractRefs);
	assert(!guard11::port && !guard11::source && !guard11::inside && guard11::observed);
	assert(guard11::attempts==guard11::target+1 && words==guard11::target);
	assert(merges==1 && ggttSet==7 && windows::installed==127 && !vaTest::ro && !f.oldViews);
	assert(loads==unsigned(guard11::sample!=&cancel) && reg(0x22550)==unsigned(missed));
	assert(publications==loads-unsigned(missed) && copies==publications && fills==publications);
	assert(ledger.submitted==(publications ? unsigned(N150_EXEC_BOTH):0u));
	assert(contractRefs==1 && displayRefs==2*retained && profileRefs==retained && powerRefs==retained);
	assert(pciRefs==(retained && !cache));
	if (clean) {
		assert(!injected && seen==(1u<<Count)-1 && reg(0x400c)==0x31);
		guard11::verify(rc,proof);
		return;
	}
	assert(rc==B_BUSY && ledger.outcome==N150_QUARANTINED && ledger.teardown);
	// MOCS rollback runs only after data verification and the first unpark.
	assert(ledger.verified==(cache ? ledger.submitted:0));
	assert(proof.firstFailure && proof.cleanupStatus && proof.v1.phase!=N150_COMPLETE);
	assert(!f.released && f.power && f.display && f.pictureLive && f.registerViews==3);
	assert(f.dataLive==!cache && f.slLive==!cache && windows::live==unsigned(!cache));
	if (missed) {
		assert(!injected && !seen && f.commands==4 && !ggttClear);
		guard11::verify(rc,proof);
		return;
	}
	assert(injected && reg(changedRegister)==changedValue && reg(0x2209c)==stop);
	assert(!panelReturned() && !resumedTooEarly && f.commands==commands && f.get<uint64_t>(32)==root);
	assert(ggttClear==(target<Pte7 ? unsigned(target):7u));
	assert(!memcmp(retainedGtt,windows::image[windows::selected()],sizeof retainedGtt));
	assert(f.active==(target<Disable) && (root==fw)==(target>=Root));
	assert(f.get<uint32_t>(28)==(rtps|(f.active?tes:0)));
	const bool confirmed=target>=BeforeStop;
	assert(proof.dmaTransition==(confirmed ? N150_DMA_RESTORED:N150_DMA_QUARANTINED));
	assert(bool(proof.v1.restored)==confirmed);
	if (!loads) assert(proof.firstFailure==N150_FAIL_REGISTER_TRANSITION_REFUSED);
}

static void run()
{
	unsigned controls=0,held=0,missed=0;
	const auto one=[&](vaTest::Mode09 route,ringTest::Case mode,unsigned n,Point p,Fault kind,unsigned slot) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			using namespace ringTest;
			enabled=true;
			target=p;
			fault=kind;
			index=slot;
			vaTest::target=16;
			vaTest::path=route;
			vaTest::mode=vaTest::Good;
			windows::test=windows::First;
			trial=mode;
			const bool submit=n>4;
			guard11::sample=kind==NoReceipt ? &lost : submit ? &guard11::control:&cancel;
			guard11::target=submit ? 4:n;
			const unsigned cursor=(n+2*unsigned(route)+unsigned(initialStop()))%11;
			entryCursor=cursor*0x101;
			printf("TL12_CASE route=%u stop=%u ctl=%u cursor=%u action=%s words=%u at=%s fault=%s index=%u\n",
				unsigned(route),unsigned(initialStop()),unsigned(submit && (mode==Valid || mode==InitialStop)),
				cursor,submit ? "load":"cancel",guard11::target,names[p],channels[kind],slot);
			_exit(bootOwner(Joined)?0:1);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
		if (kind==Clean) ++controls;
		else if (kind==NoReceipt) ++missed;
		else ++held;
	};
	using namespace ringTest;
	for (auto route:{vaTest::Inherited,vaTest::Mixed}) for (bool initial:{false,true}) {
		const auto valid=initial ? InitialStop:Valid;
		one(route,valid,5,Count,NoReceipt,0);
		for (unsigned n:{5u,6u,0u,1u,2u,3u,4u}) {
			const auto mode=n==6 ? (initial ? InitialStopCleared:Cleared):valid;
			one(route,mode,n,Count,Clean,0);
			for (unsigned i=0;i<Count;++i) {
				// Rotate independent changes across the four route/STOP
				// combinations at every boundary and cancellation length.
				const auto variant=(i+n+2*unsigned(route)+initial)%4;
				one(route,mode,n,Point(i),variant==0 ? Hws:variant==1 ? Cursor:Queue,
					variant==3 ? 15:variant==1 ? (i+n)%2:0);
			}
		}
	}
	// Include every untouched word as well as both descriptor pairs.
	for (unsigned i=0;i<16;++i) {
		one(vaTest::Inherited,Valid,5,Pte0,Queue,i);
		one(vaTest::Mixed,InitialStopCleared,6,BeforeStop,Queue,i);
	}
	printf("PASS TL12 %u linked sessions, %u clean, %u retained on drift, %u lost LOAD receipts\n",
		controls+held+missed,controls,held,missed);
}
}
