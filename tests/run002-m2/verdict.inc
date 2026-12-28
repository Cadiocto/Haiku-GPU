// SPDX-License-Identifier: MIT
const auto rc=panelOpen(&actual,runService,step,scenario);
n150_platform_status_v2 proof16{};
assert(c->diagnosticsV2(&proof16)==B_OK);
printf("M2 result=%d trial=%d acquire=%u first=%s native=%d words=%u loads=%u published=%u copy=%u fill=%u pte=%u/%u released=%u picture=%u dma=%u\n",
	rc,int(ringTest::trial),acquisitions,n150_failure_name(proof16.firstFailure),proof16.nativeStatus,words,loads,publications,copies,fills,ggttSet,ggttClear,unsigned(f.released),proof16.v1.picture,proof16.dmaTransition);
printf("M2 cleanup=%d stage=%u\n",proof16.cleanupStatus,proof16.failureStage);
if (rc!=B_OK) return false;
using C=Case16;
extern unsigned staleGrantCount;
assert(staleGrantCount==unsigned(scenario16==C::Before));
if (scenario16==C::NoService || scenario16==C::NoProfile) {
	assert(!words && !loads && !publications && !ggttSet && !f.active && !f.dataLive);
	assert(acquisitions==unsigned(scenario16==C::NoProfile) && !references);
	return true;
}
if (quarantineCase(scenario16)) {
	assert(proof16.firstFailure && proof16.cleanupStatus==B_BUSY
		&& proof16.dmaTransition==N150_DMA_QUARANTINED);
	if (scenario16==C::NoReceipt || scenario16==C::OldReceipt
		|| scenario16==C::Duplicate || scenario16==C::Clock)
		assert(proof16.firstFailure==N150_FAIL_GPU_RETIREMENT_UNCERTAIN);
	if (scenario16==C::StaleTable || scenario16==C::LateReceipt || scenario16==C::NoCursor)
		assert(proof16.firstFailure!=N150_FAIL_CLEANUP_FAILED);
	assert(acquisitions==1 && !references && ggttSet==7 && !ggttClear);
	assert(f.active && f.slLive && f.dataLive && !f.released && !panelReturned());
	if (scenario16==C::BeforeLoad) assert(loads==1 && words==8 && publications==1);
	else if (scenario16==C::AfterLoad) assert(loads==2 && words==8 && publications==1);
	else if (scenario16==C::Restore) assert(loads==3 && words==12 && publications==3);
	else if (scenario16==C::Shutdown || scenario16==C::StaleTable || scenario16==C::LateReceipt || scenario16==C::NoCursor)
		assert(loads==1 && words==4 && publications==1);
	else assert(loads==2 && words==8 && publications==2);
	panelClose(true);
	return true;
}
assert(words==4*loads && publications==loads);
if (scenario16==C::Batch) assert(loads==7 && copies==11 && fills==15);
else if (scenario16==C::BatchSeries) assert(loads==6141 && copies==22517 && fills==22517);
else if (scenario16==C::PackedClient) assert(loads==3 && copies==9 && fills==9);
#ifdef M2_PACKED
	else {
		extern unsigned tl17Expected,tl17Packets;
		assert(loads==3+tl17Expected && copies+fills==3+tl17Packets);
	}
#else
else assert(copies+fills==loads);
#endif
if (scenario16==C::Before) assert(loads==1 && fills==1 && !copies);
else if (scenario16==C::Handoff) assert(loads==3 && copies==1 && fills==2);
else if (scenario16==C::Client || scenario16==C::BadPixels
	|| scenario16==C::NoPeer || scenario16==C::Interrupted) assert(loads==2 && copies==1 && fills==1);
else if (scenario16==C::Normal) assert(loads==3 && copies==1 && fills==2);
else if (scenario16==C::Long) assert(loads==6138 && copies==2046 && fills==4092);
#ifndef M2_PACKED
else if (scenario16==C::Desktop) assert(loads==1777+2*3); // wired stripes and remap
#endif
assert(acquisitions==(lateProfile ? 2u:1u) && !references && ggttSet==7 && ggttClear==7);
if (lateProfile) puts("PASS missing provider, final close, fresh query, single authorized session, 7/7 GGTT");
if (scenario16==C::BadPixels)
	assert(proof16.firstFailure==N150_FAIL_GPU_DATA_MISMATCH && proof16.nativeStatus==B_BAD_DATA);
else assert(!proof16.firstFailure);
assert(!proof16.cleanupStatus && proof16.v1.picture==1 && proof16.dmaTransition==N150_DMA_RESTORED);
assert(!memcmp(windows::initial,windows::image,sizeof windows::image));
assert(!windows::live && panelReturned() && !vaTest::ro && !f.active && f.get<uint64_t>(32)==fw);
assert(ringTest::contexts==3 && ringTest::drains==3 && !f.power && !f.display && !f.oldViews && !f.registerViews);
assert(f.released && !f.slLive && !f.dataLive && guard11::restored());
assert(ringTest::stopped && !ringTest::detachedTooEarly && !ringTest::clearedTooEarly
	&& !ringTest::resumedTooEarly);
panelClose(false);
return true;
