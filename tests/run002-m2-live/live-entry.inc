// SPDX-License-Identifier: MIT
static int runCases(const char*)
{
	using namespace ringTest;
	const auto run=[](Case mode,unsigned fault) {
		const pid_t child=fork();
		assert(child>=0);
		if (!child) {
#ifdef N150_JOINED_LIVE
			auto& service=gN150RenderService;
			assert(service.info.ops(B_MODULE_INIT)==B_OK);
			uint32_t state=0;
			int32_t status=0;
			assert(service.reference(true)==B_OK && service.reference(true)==B_OK);
			assert(service.query(&state,&status)==B_OK && state==N150_RENDER_BACKEND_NOT_STARTED);
			assert(service.info.ops(B_MODULE_UNINIT)==B_BUSY);
			assert(service.reference(false)==B_OK);
#endif
			scenario16=Case16::Live;
			badJob=fault;
			owner105=owner107=true;
			entryCursor=0x7007;
			vaTest::target=30;
			vaTest::mode=vaTest::Good;
			vaTest::path=vaTest::Inherited;
			windows::test=windows::First;
			trial=mode;
			printf("M2_LIVE_MODEL mode=%d fault=%u\n",int(mode),fault);
			const bool ok=bootOwner(Joined);
#ifdef N150_JOINED_LIVE
			assert(service.query(&state,&status)==B_OK && state==N150_RENDER_BACKEND_BLOCKED);
			assert(service.reference(false)==B_OK && service.reference(false)==B_BAD_VALUE);
			assert(service.reference(true)==B_OK);
			assert(service.query(&state,&status)==B_OK && state==N150_RENDER_BACKEND_BLOCKED);
			assert(service.reference(false)==B_OK && service.info.ops(B_MODULE_UNINIT)==B_OK);
#endif
			_exit(ok?0:1);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
	};
	for (auto mode:{LegacyValid,InitialStop,LegacyCleared,InitialStopCleared}) run(mode,0);
	for (unsigned at=1;at<=kM2Jobs;at++) run(LegacyValid,at);
	printf("PASS M2 boot model: 4 sessions, %u ordered BLTs, one release per session\n",kM2Jobs==4 ? 28:12);
	return 0;
}
