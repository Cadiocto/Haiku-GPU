// SPDX-License-Identifier: MIT
// Linux joined model only. Select injection points by independently observed
// MMIO, clock, DMA and screen events. Never consult a driver phase to inject.
namespace ctl15 {
enum Point {
	Clean, Entry, Busy, Ack, Between, Settle, Mode, Seed, Bind, Install, Hws,
	Sq, Posted, Complete, Stop, Unqueue, Unbind, Restore, Domain, Resume,
	Cache, Watch, Final, Drop, Count
};
static constexpr const char* names[]={
	"clean","entry","busy","ack","between","settle","mode","seed","bind","install","hws",
	"sq","posted","complete","stop","unqueue","unbind","restore","domain","resume",
	"cache","watch","final","drop"
};
static_assert(sizeof names/sizeof *names==Count);
enum Flag { Pulse=1, Simultaneous=2, Cancel=4, Warm=8, Stopped=16, External=32 };
static Point target;
static unsigned index,flags,commands,roundTicks,powerTicks;
static uint32_t signal,original;
static constexpr uint32_t ctl=0x220d0,gt=0xcec4,gtSignal=0x72000101;
static bool changed,cleared;
static bool has(Flag flag) { return flags&flag; }

static bool externalReset()
{
	return enabled && has(External) && changed;
}
static bool watchMap(unsigned prot,void** out,area_id& result)
{
	assert(prot==B_KERNEL_READ_AREA && !f.dataLive && !f.slLive && ggttClear==7);
	if (target==Drop) {
		result=995;
		*out=&reg(0x22000);
		return true;
	}
	if (target!=Watch) return false;
	assert(!changed && !f.active && reg(0x130044)==1);
	commands=f.commands;
	changed=true;
	*out=nullptr;
	result=index ? 995 : B_BAD_DATA;
	return true;
}
static bool dropWatch()
{
	assert(target==Drop && !changed && !reg(0x130044) && !reg(0xd84));
	commands=f.commands;
	changed=true;
	return true;
}

static void change(Point where,unsigned at=0)
{
	if (changed || where!=target || at!=index) return;
	const unsigned offset=has(External) ? 0x941c:ctl;
	assert(!reg(gt) && reg(offset)!=signal);
	assert(where==Entry || (f.display && f.power && reg(0x130044)==1));
	original=reg(offset);
	commands=f.commands;
	reg(offset)=signal;
	if (has(Simultaneous)) reg(gt)=gtSignal;
	changed=true;
}
static void clear()
{
	assert(reg(ctl)==signal);
	reg(ctl)=original;
	cleared=true;
}
static void entry() { change(Entry); }
static void mode() { change(Mode); }
static void stop() { change(Stop); }
static void complete() { change(Complete); }
static void exclusive()
{
	if (ringTest::resetRounds==1 && reg(0x941c)==0) change(Between);
}
static bool pending()
{
	// Hold the local bit over the observation, then emulate completion on
	// the following poll. A missing first sample cannot be hidden by ACK.
	if (target!=Busy || index!=ringTest::resetRounds+1) return false;
	if (cleared) return false;
	if (changed && roundTicks) {
		clear();
		return false;
	}
	change(Busy,index);
	return true;
}
static void leave()
{
	if (target==Sq && has(Pulse) && changed && !cleared) {
		assert(guard11::port==guard11::ports[index]);
		clear();
	}
}
static void pin(bool recovery)
{
	if (!f.active || !(reg(0x2229c)&8)) return;
	if (!recovery && ggttSet<7 && !(reg(0x2209c)&0x100)) change(Install,ggttSet);
	if (!recovery && ggttSet==7 && !words && reg(0x22080)==0x24000) change(Hws);
	if (recovery && ggttSet==7 && (reg(0x2209c)&0x100)
		&& guard11::restored() && reg(0x22080)==windows::address(1)) change(Unbind);
}
static void tick()
{
	using namespace ringTest;
	if (target==Busy && changed) ++roundTicks;
	if (changed) {
		if (target==Ack && has(Pulse) && !cleared) clear();
		return;
	}
	if (target==Ack && resetRounds==index && !reg(0x941c)) {
		assert(reg(ctl)==3);
		change(Ack,index);
	}
	if (target==Settle && resetRounds==2 && !reg(0x941c) && ++roundTicks==2)
		change(Settle);
	if (target==Seed && reg(0x223a0)==0xffff0000) {
		assert(switchWrites==1 && !f.active && !ggttSet);
		change(Seed);
	}
	if (target==Bind && f.active && !(reg(0x2209c)&0x100)) {
		assert(!ggttSet);
		change(Bind);
	}
	if (target==Sq && guard11::inside && guard11::port==guard11::ports[index]) {
		assert(words==index && !loads && ggttSet==7 && !ggttClear && !reg(0x22550));
		change(Sq,index);
	}
	if (target==Posted && reg(0x22550)) {
		assert(reg(0x22550)==1 && words==4 && !publications);
		change(Posted);
	}
	if (target==Final && ggttClear==7 && !f.dataLive && !f.slLive
		&& reg(0xa278)==0x10000 && !reg(0xd84) && reg(0x130044)==1) {
		// First clock observes Render ACK clearing, the second is in
		// the last forcewake release, before the GT request is dropped.
		assert(reg(0xa188)==0x10001 && reg(0x400c)==0x31);
		if (++powerTicks==2) change(Final);
	}
}
static void step()
{
	using namespace ringTest;
	if (changed || ggttSet!=7 || (!publications && !has(Cancel))) return;
	if (target==Unqueue && stopped && reg(0x22080)==windows::address(1)) {
		unsigned done=0;
		while (done<4 && reg(guard11::kQueueBase+done*4)==guard11::seed(done)) ++done;
		change(Unqueue,done);
	}
	if (!ggttClear) return;
	change(Restore,ggttClear);
	if (ggttClear!=7) return;
	if (f.active && contexts==2 && drains==1) change(Domain);
	if (f.active || f.get<uint64_t>(32)!=fw || drains!=3 || contexts!=3) return;
	if (f.dataLive && !(reg(0x209c)&0x100)) change(Resume);
	if (!f.dataLive && (reg(0x209c)&0x100) && (reg(0x1c009c)&0x100)) change(Cache);
}

static bool verify(status_t rc,const n150_platform_status_v2& proof)
{
	using namespace ringTest;
	printf("TL15_CTL point=%s index=%u raw=%08x warm=%u stop=%u pulse=%u gt=%u cancel=%u "
		"rounds=%u words=%u loads=%u verified=%u pte=%u/%u released=%u data=%u sl=%u outcome=%u\n",
		names[target],index,signal,unsigned(has(Warm)),unsigned(has(Stopped)),unsigned(has(Pulse)),
		unsigned(has(Simultaneous)),unsigned(has(Cancel)),resetRounds,words,loads,ledger.verified,
		ggttSet,ggttClear,unsigned(f.released),unsigned(f.dataLive),unsigned(f.slLive),ledger.outcome);
	assert(changed==(target!=Clean) && loads<=1 && publications<=loads);
	assert(!detachedTooEarly && !clearedTooEarly && !resumedTooEarly);
	assert(copies==publications && fills==publications);
	const auto* frame=strstr(origin14," ctl=");
	unsigned kind,phase,raw;
	assert(frame && sscanf(frame," ctl=%1u%2u%8x",&kind,&phase,&raw)==3);
	const bool ok=target==Clean || signal==2;
	if (ok) {
		assert(kind==1 && phase==18 && !(raw&5));
		assert(resetRounds==(has(Warm) ? 0u:2u) && switchWrites==unsigned(!has(Warm)));
		verifyReturn(rc,proof);
		panelClose(false);
		return true;
	}
	assert(rc!=B_OK && proof.firstFailure);
	assert(raw==signal);
	if (has(External)) assert(kind==7);
	else if (target==Watch) assert(kind==5);
	else if (target==Drop) assert(kind==1 && !reg(0x130044));
	else if (target==Ack && signal==1) assert(kind==6);
	else assert(kind==(signal==UINT32_MAX ? 4u:(signal&4) ? 2u:3u));
	assert(phase && phase<=18);
	if (target==Busy || target==Ack) assert(phase==3+index);
	if (target==Between) assert(phase==5);
	if (target==Settle) assert(phase==6);
	if (target==Mode) assert(phase==7);
	if (target==Seed) assert(phase==8);
	if (target>=Bind && target<=Hws) assert(phase==9);
	if (target==Sq) assert(phase==(index==4 ? 11u:10u));
	if (target==Posted || target==Complete) assert(phase==12);
	if (target==Stop || target==Unqueue) assert(phase==14);
	if (target==Unbind) assert(phase==15);
	if (target==Restore) assert(phase==16);
	if (target==Domain || target==Resume) assert(phase==17);
	if (target>=Cache) assert(phase==18);
	if (has(Simultaneous)) {
		const auto* gtFrame=strstr(origin14," gt=");
		unsigned g,p,r;
		assert(gtFrame && sscanf(gtFrame," gt=%1u%2u%8x",&g,&p,&r)==3);
		assert(g==3 && p==phase && r==gtSignal);
	}
	if (target==Entry) {
		assert(!f.commands && !f.entered && !resetRounds && !switchWrites);
		assert(!ggttSet && !words && !loads && !ledger.verified);
		assert(ledger.outcome==N150_BLOCKED && !f.dataLive && !f.slLive && f.released);
		panelClose(false);
		return true;
	}
	assert(ledger.outcome==N150_QUARANTINED && !f.released && f.display && f.power && !panelReturned());
	assert(f.dataLive==(target<Cache) && f.slLive==(target<Cache));
	assert(ledger.verified==(target>=Cache ? unsigned(N150_EXEC_BOTH):0u));
	assert(resetRounds==(has(Warm) ? 0u:target==Busy ? index-1:target==Ack ? index:target==Between ? 1u:2u));
	assert(switchWrites==unsigned(!has(Warm) && target>=Mode));
	assert(ggttSet==(target<Install ? 0u:target==Install ? index:7u));
	assert(ggttClear==(target<Restore ? 0u:target==Restore ? index:7u));
	assert(f.commands==commands);
	assert(words==(target<Sq ? 0u:target==Sq ? index:4u));
	assert(loads==unsigned(target>=Posted && !has(Cancel)));
	assert(ledger.submitted==N150_EXEC_BOTH*publications);
	if (target==Busy) assert(reg(0x941c)==4);
	if (target==Sq && has(Pulse)) assert(cleared && reg(ctl)==original);
	if (target==Unqueue) {
		for (unsigned i=0;i<4;++i)
			assert((reg(guard11::kQueueBase+4*i)==guard11::seed(i))==(i<index));
	}
	if (target==Unbind) assert(guard11::restored() && reg(0x22080)==windows::address(1));
	if (target>=Resume) {
		assert(!f.active && f.get<uint64_t>(32)==fw && f.get<uint32_t>(28)==rtps);
		assert(proof.dmaTransition==N150_DMA_RESTORED && proof.v1.restored);
		assert(!memcmp(windows::initial,windows::image,sizeof windows::image));
	}
	if (target==Final) assert(!reg(0xd84) && reg(0x130044)==1 && reg(0xa188)==0x10001);
	panelClose(true);
	return true;
}

static void sticky()
{
	// An unrelated fault during recovery cannot change the first
	// observation or move the primary stage of the submission.
	for (bool first:{true,false}) {
		n150_copy::BcsOriginal image{};
		auto& g=image.gt;
		auto& c=image.ctl;
		using G=n150_copy::GtFault;
		using T=n150_copy::SubmissionTrace;
		T t{};
		assert(g.observe(G::Entry,0) && c.observe(G::Entry,0));
		if (first) {
			assert(!c.observe(G::Sq,5) && g.observe(G::Sq,0));
			assert(!t.fail(T::Descriptor,T::Engine));
		} else {
			assert(!g.observe(G::Sq,1) && c.observe(G::Sq,0));
			assert(!t.fail(T::Descriptor,T::GtFault));
		}
		assert(!g.observe(G::Park,7) && !c.observe(G::Park,UINT32_MAX));
		assert(!t.fail(T::Park,T::Owner) && t.stage==T::Descriptor);
		assert(!c.observe(G::Close,0) && !g.observe(G::Close,0));
		assert(g.raw==(first ? 7u:1u) && c.raw==(first ? 5u:UINT32_MAX));
		assert(t.reason==(first ? T::Engine:T::GtFault));
		assert(!c.complete(true) && !g.complete(true));
	}
}
static int run()
{
	sticky();
	unsigned count=0;
	const auto one=[&](Point point,uint32_t value=0,unsigned n=0,unsigned options=0) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			using namespace ringTest;
			enabled=true;
			target=point;
			index=n;
			signal=value;
			flags=options;
			owner105=owner107=!has(Warm);
			entryCursor=has(Warm) ? 0x303:0x7007;
			trial=has(Stopped) ? InitialStop:has(Warm) ? Valid:point==Between ? LegacyCleared:LegacyValid;
			vaTest::target=owner107 ? 30:16;
			vaTest::mode=vaTest::Good;
			vaTest::path=vaTest::Inherited;
			windows::test=windows::First;
			if (has(Cancel)) {
				guard11::sample=&return12::cancel;
				guard11::target=4;
			}
			printf("TL13_CASE case=%u state=0 injection=%s word=%u\n",unsigned(trial),names[point],n);
			_exit(bootOwner(Joined)?0:1);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
		++count;
	};
	// Independent equivalent of both review matrices. Thirteen controls,
	// 41 refusals. Every case must reach the requested peripheral event.
	one(Clean);
	one(Ack,7,1);
	for (unsigned n:{1u,2u}) for (auto v:{7u,UINT32_MAX}) one(Ack,v,n,Pulse);
	for (auto v:{4u,1u,UINT32_MAX,2u}) {
		one(Bind,v);
		for (unsigned n=0;n<5;++n) one(Sq,v,n);
		one(Posted,v);
		one(Stop,v);
		one(Restore,v,3);
		one(Restore,v,7);
		one(Resume,v);
		one(Cache,v);
	}
	assert(count==54);
	for (unsigned n:{1u,2u}) {
		for (auto v:{4u,7u,UINT32_MAX}) one(Busy,v,n);
		one(Ack,1,n,Pulse);
		one(Ack,4,n,Pulse);
	}
	one(Between,3);
	one(Settle,5);
	one(Mode,4);
	one(Seed,1);
	for (unsigned n=0;n<7;++n) one(Install,4,n);
	one(Hws,1);
	for (unsigned n=0;n<4;++n) one(Unqueue,4,n);
	one(Unbind,1);
	for (unsigned n=1;n<=7;++n) one(Restore,1,n,Cancel);
	one(Domain,4);
	for (unsigned n=0;n<5;++n) one(Sq,4,n,External);
	for (auto point:{Bind,Posted,Stop,Domain,Resume,Cache,Final})
		one(point,4,0,External);
	one(Restore,8,3,External);
	one(Restore,UINT32_MAX,7,External);
	one(Watch,0,0);
	one(Watch,0,1);
	one(Drop,0);
	for (unsigned f:{0u,unsigned(Stopped),unsigned(Warm),unsigned(Warm|Stopped)}) {
		one(Clean,0,0,f);
		one(Entry,1,0,f);
		one(Sq,4,4,f|Pulse);
		one(Sq,UINT32_MAX,2,f|Simultaneous);
		one(Complete,1,0,f);
		one(Resume,4,0,f);
		one(Final,1,0,f);
	}
	printf("PASS TL15 CTL %u Linux model sessions, no target execution\n",count);
	return 0;
}
}
