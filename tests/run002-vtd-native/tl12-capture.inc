// SPDX-License-Identifier: MIT
// Full one-shot session, including teardown and the real CLI ledger.
namespace capture12 {
static void change(unsigned kind)
{
	assert(!modified);
	switch (kind) {
		case 0: modified=0x22080; expected=0x38000; break;
		case 1: modified=0x223a0; expected=0x404; break;
		case 2: modified=0x2254c; expected=reg(modified)^0x80; break;
		default: assert(false);
	}
	reg(modified)=expected;
}
static void setup()
{
	switch (scenario) {
		case 1: reg(0x22080)=UINT32_MAX; break;
		case 2: reg(0x223a0)=0x102; break;
		case 3: reg(0x22510)|=1; break;
		case 4: reg(0x2254c)=UINT32_MAX; break;
	}
}
static void gate()
{
	if (modified || !f.active || (reg(0x2209c)&256) || scenario<5) return;
	switch ((scenario-5)/3) {
		case 0: if (ggttSet) return; break;
		case 1: if (ggttSet!=3) return; break;
		case 2: if (ggttSet!=7 || reg(0x22080)!=0x24000) return; break;
		case 3: if (ggttSet!=7 || reg(0x22080)!=windows::address(1)) return; break;
		default: assert(false);
	}
	change((scenario-5)%3);
}
static bool verify(int32_t rc,const n150_platform_status_v2& proof)
{
	assert(proof.firstFailure && !loads && !words && !publications && !ggttClear);
	assert(!ledger.submitted && !ledger.verified && !reg(0x22550));
	const bool held=scenario>4;
	if (!held) {
		assert(rc==B_ERROR && ledger.outcome==N150_FAILED && !ledger.teardown);
		assert(!ggttSet && !f.active && f.released && !f.commands && panelReturned());
		assert(!f.dataLive && !f.slLive && !windows::live && !proof.cleanupStatus);
		assert(proof.dmaTransition==N150_DMA_NOT_STARTED && f.get<uint64_t>(32)==fw);
	} else {
		assert(modified && reg(modified)==expected && f.active && !f.released);
		assert(ggttSet==(scenario<=7 ? 0u:scenario<=10 ? 3u:7u));
		assert(rc==B_BUSY && ledger.outcome==N150_QUARANTINED && ledger.teardown);
		assert(f.dataLive && f.slLive && windows::live && !panelReturned() && proof.cleanupStatus);
		assert(proof.dmaTransition==N150_DMA_QUARANTINED);
	}
	panelClose(held);
	return true;
}
static void run()
{
	for (auto route:{vaTest::Inherited,vaTest::Mixed}) for (unsigned i=1;i<=16;++i) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			printf("TL12_CAPTURE route=%u scenario=%u\n",unsigned(route),i);
			scenario=i;
			vaTest::target=16;
			vaTest::path=route;
			vaTest::mode=vaTest::Good;
			windows::test=windows::First;
			_exit(bootOwner(Joined)?0:1);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
	}
	puts("PASS TL12 8 refused samples, 24 active pre-bind or partial binding drifts, no LOAD");
}
}
