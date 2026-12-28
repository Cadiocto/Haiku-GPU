// SPDX-License-Identifier: MIT
static int32_t runService()
{
	auto& service=gN150RenderService;
	assert(service.info.ops(B_MODULE_INIT)==B_OK);
	if (lateProfile) {
		assert(scenario16==Case16::Normal);
		scenario16=Case16::NoProfile;
		assert(m2Client()==0 && acquisitions==1 && !references);
		uint32_t phase=0;
		int32_t status=0;
		assert(service.query(&phase,&status)==B_OK && phase==N150_RENDER_BACKEND_NOT_STARTED);
		scenario16=Case16::Normal;
	}
	const auto rc=m2Client();
	const auto closed=service.info.ops(B_MODULE_UNINIT);
	printf("M2 client=%d close=%d tick=%llu\n",rc,closed,(unsigned long long)f.tick);
	if (quarantineCase(scenario16)) { assert(closed==B_BUSY); return rc; }
	return rc ? rc:closed;
}
static int runCases(const char* mode)
{
	using namespace ringTest;
	using C=Case16;
	unsigned runs=0;
	const auto one=[&](C which,Case entry=LegacyValid) {
		const pid_t pid=fork();
		assert(pid>=0);
		if (!pid) {
			scenario16=which;
			printf("M2 case=%u entry=%d\n",unsigned(which),int(entry));
			owner105=owner107=true; entryCursor=0x7007;
			vaTest::target=30; vaTest::mode=vaTest::Good; vaTest::path=vaTest::Inherited;
			windows::test=windows::First;
			trial=entry;
			_exit(bootOwner(Joined)?0:1);
		}
		int status=0;
		assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
		++runs;
	};
	if (!strcmp(mode,"--late-profile")) { lateProfile=true; one(C::Normal); }
	else if (!strcmp(mode,"--desktop")) one(C::Desktop);
	else if (!strcmp(mode,"--batch")) { one(C::Batch); one(C::PackedClient); }
	else if (!strcmp(mode,"--long")) one(C::Long);
	else if (!strcmp(mode,"--series2")) one(C::BatchSeries);
	else if (!strcmp(mode,"--client")) {
		for (auto c:{C::Client,C::Handoff,C::NoPeer,C::Interrupted}) one(c);
	}
	else if (!strcmp(mode,"--faults")) {
		for (auto c:{C::NoService,C::NoProfile,C::Shutdown,C::NoReceipt,C::OldReceipt,C::BadPixels,
			C::Clock,C::LostOwner,C::Restore,C::BeforeLoad,C::AfterLoad,C::StaleTable,C::LateReceipt,
			C::Duplicate,C::NoCursor}) one(c);
	}
	else {
		assert(!*mode || !strcmp(mode,"--before"));
		for (auto entry:{LegacyValid,InitialStop,LegacyCleared,InitialStopCleared})
			one(*mode?C::Before:C::Normal,entry);
	}
	printf("PASS M2 Linux model %s runs=%u\n",*mode?mode:"service",runs);
	return 0;
}
void betweenJobs()
{
	switch (scenario16) {
		case Case16::Shutdown: gKernelShutdown=true; break;
		case Case16::StaleTable: f.data[3][6]^=0x1000; break;
		case Case16::LateReceipt: f.data[kPageCount+2][0]^=1; break;
		case Case16::DuringRearm: pendingLateWord17=&f.data[kPageCount+2][0]; break;
		case Case16::LateSq: reg(0x22510+15*4)^=1; break;
		case Case16::LateCsb: f.data[kPageCount+1][kCsbRingOffset/8+3]=0; break;
		default: break;
	}
}

void assertHeld(unsigned expected)
{
	assert(publications==expected && loads==expected && words==4*expected);
	assert(acquisitions==(lateProfile ? 2u:1u) && ggttSet==7 && ggttClear==0);
	assert(f.active && f.slLive && f.dataLive && !f.released && !panelReturned());
}

void checkSeriesCleanup(unsigned expected,bool held)
{
	auto* c=reinterpret_cast<n150_platform_contract_info*>(modules[0]);
	n150_platform_status_v2 proof{};
	assert(c->diagnosticsV2(&proof)==B_OK);
	assert(!references && acquisitions==1 && ggttSet==7);
	assert(loads==expected && publications==expected && words==4*expected);
	if (held) {
		assertHeld(expected);
		using C=Case16;
		const bool route=scenario16==C::LateSq || scenario16==C::NoCursor
			|| scenario16==C::DuringRearm;
		const bool post=replayMask(scenario16) || scenario16==C::SeriesDuplicate;
		const auto cause=post ? N150_FAIL_GPU_RETIREMENT_UNCERTAIN
			: route ? N150_FAIL_ROUTE_LEASE_LOST : N150_FAIL_REGISTER_TRANSITION_REFUSED;
		assert(proof.firstFailure==cause);
		assert(proof.cleanupStatus==B_BUSY && proof.dmaTransition==N150_DMA_QUARANTINED);
	} else {
		assert(!proof.firstFailure && !proof.cleanupStatus && ggttClear==7);
		assert(proof.v1.picture==1 && proof.dmaTransition==N150_DMA_RESTORED);
		assert(!f.active && f.released && !f.dataLive && !f.slLive && panelReturned());
		assert(!memcmp(windows::initial,windows::image,sizeof windows::image));
	}
	printf("M2 batch fault=%u loads=%u first=%s cleanup=%d dma=%u pte=%u/%u\n",
		unsigned(scenario16),loads,n150_failure_name(proof.firstFailure),
		proof.cleanupStatus,proof.dmaTransition,ggttSet,ggttClear);
}
