// SPDX-License-Identifier: MIT
// Linux-only joined owner model. Test input comes from independent platform,
// register and memory events, never from the driver's expected phase number.
namespace gt14 {
constexpr unsigned faultReg=0xcec4;
static bool changed,cleared;
static uint32_t signal;
static unsigned commandsAtFault;
static const char* const names[]={"off","control","prior","unavailable_entry",
	"no_valid","between_resets","mode","first_word","descriptor","before_load",
	"pulse","after_load","unavailable_after","stop","return3","return7",
	"bad_copy","bad_fill","cancel","resumed","cache","power","pre_bind","post_resume"};
static_assert(sizeof names/sizeof *names==Count);
// Fixed wire phase numbers. Do not copy the driver's enumeration.
static constexpr unsigned phases[]={0,18,1,1,18,5,7,10,10,11,11,12,12,14,16,16,18,18,18,17,18,18,9,9};
static_assert(sizeof phases/sizeof *phases==Count);

static void change(Case point)
{
	if (test!=point || changed) return;
	assert(!reg(faultReg));
	signal=point==UnknownBefore || point==UnknownAfter ? UINT32_MAX
		: point==OldBits ? 0xfffffffeu:0x5a000001u|(unsigned(point)<<8);
	commandsAtFault=f.commands;
	reg(faultReg)=signal;
	changed=true;
}

static void returnStep()
{
	change(Seventh);
	// The predecessor root and both drains are already complete. RCS
	// resumes before BCS. A separate cache park follows payload disposal.
	if (f.active || f.get<uint64_t>(32)!=fw || ringTest::drains!=3
		|| ringTest::contexts!=3) return;
	if (f.dataLive && !(reg(0x209c)&0x100)) change(Resumed);
	if (!f.dataLive && (reg(0x209c)&0x100) && (reg(0x1c009c)&0x100)) change(Cache);
}

// Last clock callback inside the original store, after the outer checks.
// A clean check at entry alone cannot authorize any of these stores.
static void tick()
{
	// The new root is live and the BCS stop request is withdrawn.
	// No private HWS, PTE or SQ may have been installed yet.
	if (test==PreBind && !changed && f.active && !(reg(0x2209c)&0x100)) {
		assert(!ggttSet && !words && !loads);
		change(PreBind);
	}
	if (test==Power && !changed && ggttClear==7 && !f.dataLive && !f.slLive
		&& reg(0xa278)==0x10000 && !reg(0xd84) && reg(0x130044)==1) {
		// First clock observes Render ACK clearing. The next one is
		// inside step(GT,false), before the GT request can be released.
		static unsigned ticks;
		assert(reg(0xa188)==0x10001 && reg(0x400c)==0x31 && f.power && f.display);
		if (++ticks==2) change(Power);
	}
	if (test<FirstWord || test>Pulse || changed || !guard11::inside) return;
	const unsigned index=test==FirstWord ? 0:test==Descriptor ? 2:4;
	if (guard11::port!=guard11::ports[index]) return;
	assert(words==index && !loads && !publications && ggttSet==7 && !ggttClear);
	change(test);
}

static void leave()
{
	if (test!=Pulse || !changed || cleared) return;
	assert(guard11::port==0x22550 && reg(faultReg)==signal);
	reg(faultReg)=0; // the modeled signal disappears as the guard leaves
	cleared=true;
}

static bool verify(status_t rc,const n150_platform_status_v2& proof)
{
	using namespace ringTest;
	const bool before=test==Prior || test==UnknownBefore;
	const bool broken=before || (test>=Reset && test<=Seventh) || test>=Resumed;
	const bool bind=test==PreBind || test==PostResume;
	const bool held=ledger.outcome==N150_QUARANTINED;
	const auto* frame=strstr(origin14," gt=");
	printf("TL14_GT case=%s signal=%08x cleared=%u rounds=%u switches=%u words=%u loads=%u "
		"copy=%u fill=%u verified=%u pte=%u/%u released=%u outcome=%u\n",
		names[test],signal,unsigned(cleared),resetRounds,switchWrites,words,loads,
		copies,fills,ledger.verified,ggttSet,ggttClear,unsigned(f.released),ledger.outcome);
	assert(frame && changed==(broken || test==OldBits) && cleared==(test==Pulse));
	assert(reg(faultReg)==(cleared ? 0u:signal) && !reg(0x22550));
	unsigned kind,stage,raw;
	assert(sscanf(frame," gt=%1u%2u%8x",&kind,&stage,&raw)==3);
	assert(raw==signal && stage==phases[test]);
	assert(kind==(signal==UINT32_MAX ? 4u:test==Prior ? 2u:broken ? 3u:1u));
	assert((strstr(submission14," reason=gt_fault ")!=nullptr)==broken);
	assert(loads<=1 && publications==loads && copies==loads && fills==loads);
	assert(!detachedTooEarly && !clearedTooEarly && !resumedTooEarly);
	if (test==Clean || test==OldBits) {
		verifyReturn(rc,proof);
	} else if (test==Cancel) {
		assert(!loads && words==4);
		guard11::verify(rc,proof);
	} else if (test==Copy || test==Fill) {
		assert(rc==B_ERROR && ledger.outcome==N150_FAILED && !ledger.teardown);
		assert(ledger.submitted==N150_EXEC_BOTH && loads==1 && words==4);
		assert(ledger.verified==(test==Copy ? N150_EXEC_FILL:N150_EXEC_COPY));
		assert(proof.firstFailure==N150_FAIL_GPU_DATA_MISMATCH);
		assert(ggttClear==7 && !memcmp(windows::initial,windows::image,sizeof windows::image));
		assert(panelReturned() && !f.active && f.released && !f.dataLive && !f.slLive);
		assert(proof.dmaTransition==N150_DMA_RESTORED && guard11::restored());
	} else if (bind) {
		assert(rc!=B_OK && proof.firstFailure && held && !f.released);
		assert(f.active && f.display && f.power && f.dataLive && f.slLive);
		assert(!ledger.verified && !ledger.submitted && !panelReturned());
		assert(resetRounds==2 && switchWrites==1 && f.commands==commandsAtFault);
		assert(!ggttSet && !ggttClear && !words && !loads);
		assert(strstr(submission14,"mode=leg_exec init_stop=0 stage=admission reason=gt_fault "));
		if (test==PreBind) assert(strstr(submission14,"binding=0.activate.stop"));
	} else {
		assert(rc!=B_OK && proof.firstFailure);
		assert(ledger.verified==(test>=Cache ? unsigned(N150_EXEC_BOTH):0u));
		assert(ledger.submitted==N150_EXEC_BOTH*loads);
		assert(resetRounds==(before ? 0u:test==Reset ? 1u:2u));
		assert(switchWrites==unsigned(!before && test!=Reset));
		assert(ggttSet==unsigned(test>=FirstWord)*7);
		assert(ggttClear==(test==Third ? 3u:(test==Seventh || test>=Resumed) ? 7u:0u));
		assert(words==(test<=FirstWord ? 0u:test==Descriptor ? 2u:4u));
		assert(loads==unsigned(test>=AfterLoad));
		assert(f.commands==commandsAtFault);
		if (before) {
			assert(ledger.outcome==N150_BLOCKED && !held && f.released && !f.dataLive && !f.slLive && !f.active);
			assert(!f.commands && !f.entered && !reg(0x2229c));
		} else {
			assert(held && !f.released && f.display && f.power && !panelReturned());
			assert(f.dataLive==(test<Cache) && f.slLive==(test<Cache));
			assert(f.active==(ggttSet!=0 && test<Resumed));
			if (test==Power)
				assert(!reg(0xd84) && reg(0x130044)==1 && reg(0xa188)==0x10001);
			if (test>=Resumed) {
				assert(f.commands==10 && f.get<uint64_t>(32)==fw && f.get<uint32_t>(28)==rtps);
				assert(proof.dmaTransition==N150_DMA_RESTORED && proof.v1.restored);
				assert(!memcmp(windows::initial,windows::image,sizeof windows::image));
			}
		}
	}
	panelClose(held);
	return true;
}
}
