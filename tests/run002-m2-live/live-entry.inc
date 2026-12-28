// SPDX-License-Identifier: MIT
static int runCases(const char*)
{
	using namespace ringTest;
	const auto run=[](Case mode,unsigned fault) {
		const pid_t child=fork();
		assert(child>=0);
		if (!child) {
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
			_exit(bootOwner(Joined)?0:1);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
	};
	for (auto mode:{LegacyValid,InitialStop,LegacyCleared,InitialStopCleared}) run(mode,0);
	for (unsigned at=1;at<=3;at++) run(LegacyValid,at);
	puts("PASS M2 boot model: 4 sessions, 12 ordered BLTs, one release per session");
	return 0;
}
