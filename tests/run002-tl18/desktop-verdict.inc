// SPDX-License-Identifier: MIT
{
	extern n150_candidate_boot_exercise gN150BootReport;
	auto& view=gN150BootReport;
	assert(!strcmp(view.info.name,RENKU_N150_BOOT_EXERCISE) && !view.start_once);
	assert(view.info.flags==B_KEEP_LOADED && view.info.ops(B_MODULE_INIT)==B_OK);
	n150_candidate_result bootResult{};
	assert(view.report(nullptr)==B_BAD_VALUE && view.report(&bootResult)==B_OK);
	assert(n150_valid_outcome(bootResult) && bootResult.outcome==N150_NOT_RUN);
	assert(!bootResult.submitted && !bootResult.verified && !loads);
	puts("PASS desktop v1 ledger, no start callback, valid NOT_RUN before clone");
	auto& service=gN150RenderService;
	assert(service.info.ops(B_MODULE_INIT)==B_OK);
#ifdef N150_TEST_IRIS_OWNER
	extern void installIrisPoolFixture();
	installIrisPoolFixture();
#endif
#ifdef N150_TEST_MEDIA_OWNER
	extern void mediaPreflight();
	mediaPreflight();
#endif
#ifdef N150_TEST_NO_POLICY
	const auto measuredChild=fork();
	assert(measuredChild>=0);
	if (!measuredChild) {
		extern void prepareDormantBoard();
		extern void exerciseDormantBoard();
		frameMock::extraCount=frameMock::capacity;
		prepareDormantBoard();
		connectDesktop(&service);
		assert(panelOpen(&actual,runService,step,scenario)==B_OK);
		handoffDesktop();
		exerciseDormantBoard();
		assert(loads==4 && !references && !peerWindow);
		assert(stopDisplay()==B_OK && service.info.ops(B_MODULE_UNINIT)==B_OK);
		assert(!f.active && f.released && frameMock::nExtra==frameMock::extraCount);
		_exit(0);
	}
	int measuredStatus=0;
	assert(waitpid(measuredChild,&measuredStatus,0)==measuredChild
		&& WIFEXITED(measuredStatus) && !WEXITSTATUS(measuredStatus));
	puts("PASS dormant board: full pools, two manual cold refusals, three BCS frames, no permit, VT-d returned");
	// A separate boot exercises the canonical registry and real issuer.
	// Keep the normal run cold and without any delegated service.
	const auto boardChild=fork();
	assert(boardChild>=0);
	if (!boardChild) {
		extern void prepareBoardIris();
		extern void checkBoardIris();
		extern void checkBoardReleased();
		frameMock::extraCount=frameMock::capacity;
		prepareBoardIris();
		connectDesktop(&service);
		assert(panelOpen(&actual,runService,step,scenario)==B_OK);
		handoffDesktop();
		checkBoardIris();
		assert(loads==1 && !references && !peerWindow);
		assert(stopDisplay()==B_OK && service.info.ops(B_MODULE_UNINIT)==B_OK);
		assert(!f.active && f.released && frameMock::nExtra==frameMock::extraCount);
		checkBoardReleased();
		_exit(0);
	}
	int boardStatus=0;
	assert(waitpid(boardChild,&boardStatus,0)==boardChild && WIFEXITED(boardStatus) && !WEXITSTATUS(boardStatus));
	puts("PASS canonical Iris issuer, two measured files, stale callbacks, revocation and pending DPC, GPU=NOT_RUN");
#endif
	connectDesktop(&service);
	assert(panelOpen(&actual,runService,step,scenario)==B_OK);
	uint32_t phase=0,id=0;
	int32_t status=0;
	assert(service.query(&phase,&status)==B_OK);
	printf("desktop before clone phase=%u status=%d loads=%u\n",phase,status,loads);
	assert(phase==N150_RENDER_BACKEND_BLOCKED && service.start(0)==B_NOT_ALLOWED);
	assert(loads==1 && f.active && !panelReturned() && acquisitions==1);
	bool irisOnly=false;
	assert(service.client(true,&id,&irisOnly)==B_NOT_ALLOWED && !id && !irisOnly);
	assert(service.cloned(UINT64_MAX)==B_NOT_ALLOWED);
	// The panel can remain open across system_shutdown. Verify the
	// production stop itself, including the final VFS free after shutdown.
	const auto earlyStop=[&](int32_t operation) {
		const pid_t child=fork();
		assert(child>=0);
		if (!child) {
			if (!operation) {
				extern void finishClient();
				finishClient();
			} else assert(service.info.ops(operation)==B_OK);
			assert(!f.active && f.released && !f.dataLive && !f.slLive);
			assert(ggttSet==7 && ggttClear==7);
			assert(service.client(true,&id,&irisOnly)!=B_OK);
			assert(service.info.ops(N150_REBOOT)==B_OK);
			gKernelShutdown=true;
			assert(stopDisplay()==B_OK && service.info.ops(B_MODULE_UNINIT)==B_OK);
			assert(panelReturned() && ggttClear==7);
			_exit(0);
		}
		int result=0;
		assert(waitpid(child,&result,0)==child && WIFEXITED(result) && !WEXITSTATUS(result));
	};
	earlyStop(N150_REBOOT);
	earlyStop(N150_POWEROFF);
	handoffDesktop();
	assert(service.query(&phase,&status)==B_OK && phase==N150_RENDER_BACKEND_READY && !status);
#ifdef N150_TEST_NO_POLICY
	assert(!service.rcs && !service.allowVideoClient && !strcmp(service.info.name,
		"generic/n150_offscreen_review/render_service/v7"));
	puts("PASS desktop v7 canary with both authorities absent, no file acceleration advertised");
#endif
	earlyStop(0);
	earlyStop(N150_POWEROFF);
	const unsigned initial=loads;
	extern void testDesktopPeers();
	testDesktopPeers();
#ifdef N150_DESKTOP_RCS
	assert(peerStops==4 && !peerWindow); // RCS twice, VCS twice
#else
	assert(peerStops==3 && !peerWindow);
#endif
	desktopClient();
	assert(loads-initial==3 && publications==loads && copies+fills==19 && !references);
	{
		extern void rejectFrames();
		rejectFrames();
		assert(loads-initial==3 && !references);
	}
	if (scenario16==Case16::Long) {
		extern void longFrames();
		longFrames();
		assert(loads-initial==2052 && publications==loads && copies+fills==2068 && !references);
	}
#ifdef N150_TEST_DRAWING
	if (scenario16!=Case16::Long) {
		const auto cleared=frameMock::cleared;
		tl18DesktopScene();
		assert(loads-initial==19 && publications==loads && copies+fills==39 && !references);
		const auto zeroed=frameMock::cleared-cleared;
		assert(zeroed==16*kFrameBytes-10*1919*1199*4);
		printf("PASS kernel upload frames=16 zeroed_B=%llu avoided_B=%llu GPU=NOT_RUN\n",
			(unsigned long long)zeroed,(unsigned long long)(16*kFrameBytes-zeroed));
		desktopClient();
		assert(loads-initial==22 && publications==loads && copies+fills==57 && !references);
		extern void tl18FaultScene();
		tl18FaultScene();
		assert(loads-initial==26 && publications==loads && copies+fills==61 && !references);
		puts("PASS DrawingEngine -> driver control -> BCS model: 16 verified frames, small/large/small");
		const auto staged=frameMock::staged;
		tl18LayerScene();
		// A shifted copy preceded the first layer. One cold pair,
		// then nine old/new rectangle lists for the same two images.
		const auto written=frameMock::staged-staged;
		assert(written==2*kFrameBytes+9*2*2*180*60*4);
		printf("PASS kernel staging frames=10 DMA_pixel_B=%llu avoided_B=%llu GPU=NOT_RUN\n",
			(unsigned long long)written,(unsigned long long)(20*kFrameBytes-written));
		assert(loads-initial==36 && publications==loads && copies+fills==97 && !references);
		tl18FragmentScene(false);
		assert(loads-initial==42 && publications==loads && copies+fills==193 && !references);
		// 16 screen jobs, four failed user deliveries, ten layer jobs,
		// six fragmented jobs. Even the ten dense scrolls omit the gaps.
		const uint64_t expected=10*1919*1199*4ull+4*(
			2*(2*15555+109926)+4*1919*3+10*180*60+2*(7380+28800+4560));
		assert(frameMock::captured==expected);
		printf("PASS kernel capture frames=36 returned_B=%llu avoided_B=%llu GPU=NOT_RUN\n",
			(unsigned long long)expected,(unsigned long long)(36*kFrameBytes-expected));
		extern void alternateCapture(unsigned);
		alternateCapture(0);
		assert(loads-initial==45 && publications==loads && copies+fills==196 && !references);
		assert(frameMock::captured==expected+2*kFrameBytes+4*209*35);
		puts("PASS EXEC REGIONS EXEC, 3 shifted copies, complete user images");
		// Isolate a terminal loss. Break only the captured CPU bytes
		// after STOP, leaving the verified DMA images untouched.
		for (unsigned corrupt=1;corrupt<=3;++corrupt) {
			const pid_t child=fork();
			assert(child>=0);
			if (!child) {
				frameMock::corruptCapture=true;
				alternateCapture(corrupt);
				assert(!frameMock::corruptCapture && loads==initial+46 && publications==loads);
				assert(service.query(&phase,&status)==B_OK
					&& phase==N150_RENDER_BACKEND_QUARANTINED && status==B_BUSY);
				assert(service.info.ops(N150_POWEROFF)!=B_OK);
				assert(f.active && f.slLive && f.dataLive && !ggttClear && !panelReturned());
				_exit(0);
			}
			int result=0;
			assert(waitpid(child,&result,0)==child && WIFEXITED(result) && !WEXITSTATUS(result));
		}
		puts("PASS corrupted CPU capture (sparse, dense, EXEC), no user bytes, DMA quarantined, replay refused");
	}
#endif
#ifdef N150_TEST_IRIS_OWNER
	extern void testIrisOpens();
	testIrisOpens();
	assert(!references);
#endif
	earlyStop(N150_REBOOT);
	earlyStop(N150_POWEROFF);
	puts("PASS early stop before clone, cancel, finish ioctl and post-work reboot and poweroff, late VFS free");
	assert(stopDisplay()==B_OK && service.info.ops(B_MODULE_UNINIT)==B_OK);
#ifdef N150_TEST_MEDIA_OWNER
	extern void checkMediaClosed();
	checkMediaClosed();
#endif
#ifdef N150_TEST_IRIS_OWNER
	extern void checkIrisClosed();
	checkIrisClosed();
#endif
	n150_platform_status_v2 proof{};
	assert(c->diagnosticsV2(&proof)==B_OK);
	assert(!proof.firstFailure && !proof.cleanupStatus && proof.v1.picture==3);
	assert(proof.dmaTransition==N150_DMA_RESTORED && !f.active && f.released);
	for (auto* p:frameMock::mem) assert(!p);
#ifdef N150_DESKTOP_RCS
	for (auto* p:frameMock::extra) assert(!p);
	assert(frameMock::nExtra==frameMock::extraCount);
	puts("PASS joint frame + RCS34 + VCS pins, VT-d restored, unbound RCS refused");
#endif
	assert(!f.dataLive && !f.slLive && panelReturned() && ggttSet==7 && ggttClear==7);
	assert(view.report(&bootResult)==B_OK && n150_valid_outcome(bootResult));
	assert(bootResult.outcome==N150_NOT_RUN && view.info.ops(B_MODULE_UNINIT)==B_OK);
	puts("PASS Desktop model handoff canary=1 returned=7 VT-d=restored");
#ifdef N150_TEST_MEDIA_OWNER
	fflush(stdout); // The sanitizer fixture exits the forked child with _exit().
#endif
	return true;
}
const auto rc=B_BAD_VALUE;
