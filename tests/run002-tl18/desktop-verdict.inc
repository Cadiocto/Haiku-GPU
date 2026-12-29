// SPDX-License-Identifier: MIT
{
	auto& service=gN150RenderService;
	assert(service.info.ops(B_MODULE_INIT)==B_OK);
#ifdef N150_TEST_IRIS_OWNER
	extern void installIrisPoolFixture();
	installIrisPoolFixture();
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
	handoffDesktop();
	assert(service.query(&phase,&status)==B_OK && phase==N150_RENDER_BACKEND_READY && !status);
	const unsigned initial=loads;
	extern void testDesktopPeers();
	testDesktopPeers();
	assert(peerStops==2 && !peerWindow);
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
		tl18DesktopScene();
		assert(loads-initial==19 && publications==loads && copies+fills==39 && !references);
		desktopClient();
		assert(loads-initial==22 && publications==loads && copies+fills==57 && !references);
		extern void tl18FaultScene();
		tl18FaultScene();
		assert(loads-initial==26 && publications==loads && copies+fills==61 && !references);
		puts("PASS DrawingEngine -> driver control -> BCS model: 16 verified frames, small/large/small");
		tl18LayerScene();
		assert(loads-initial==36 && publications==loads && copies+fills==97 && !references);
		tl18FragmentScene(false);
		assert(loads-initial==42 && publications==loads && copies+fills==193 && !references);
	}
#endif
#ifdef N150_TEST_IRIS_OWNER
	extern void testIrisOpens();
	testIrisOpens();
	assert(!references);
#endif
	assert(stopDisplay()==B_OK && service.info.ops(B_MODULE_UNINIT)==B_OK);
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
	puts("PASS Desktop model handoff canary=1 returned=7 VT-d=restored");
	return true;
}
const auto rc=B_BAD_VALUE;
