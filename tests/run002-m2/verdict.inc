// SPDX-License-Identifier: MIT
const auto rc=panelOpen(&actual,runService,step,scenario);
n150_platform_status_v2 proof16{};
assert(c->diagnosticsV2(&proof16)==B_OK);
printf("M2 result=%d trial=%d acquire=%u first=%s native=%d words=%u loads=%u published=%u copy=%u fill=%u pte=%u/%u released=%u picture=%u dma=%u\n",
	rc,int(ringTest::trial),acquisitions,n150_failure_name(proof16.firstFailure),proof16.nativeStatus,words,loads,publications,copies,fills,ggttSet,ggttClear,unsigned(f.released),proof16.v1.picture,proof16.dmaTransition);
if (rc!=B_OK) return false;
using C=Case16;
assert(words==4*loads && publications==loads && copies+fills==loads);
if (scenario16==C::Before) assert(loads==1 && fills==1 && !copies);
else if (scenario16==C::Client) assert(loads==2 && copies==1 && fills==1);
else if (scenario16==C::Normal) assert(loads==3 && copies==1 && fills==2);
else if (scenario16==C::Long) assert(loads==2046 && copies==1 && fills==2045);
else if (scenario16==C::Desktop) assert(loads==1783);
assert(acquisitions==1 && !references && ggttSet==7 && ggttClear==7);
assert(!proof16.firstFailure && !proof16.cleanupStatus && proof16.v1.picture==1 && proof16.dmaTransition==N150_DMA_RESTORED);
assert(!memcmp(windows::initial,windows::image,sizeof windows::image));
assert(!windows::live && panelReturned() && !vaTest::ro && !f.active && f.get<uint64_t>(32)==fw);
assert(ringTest::contexts==3 && ringTest::drains==3 && !f.power && !f.display && !f.oldViews && !f.registerViews);
assert(f.released && !f.slLive && !f.dataLive && guard11::restored());
panelClose(false);
return true;
