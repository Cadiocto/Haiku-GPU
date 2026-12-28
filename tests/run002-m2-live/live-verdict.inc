// SPDX-License-Identifier: MIT
assert(gN150BootM2.snapshot(&first)==B_OK);
printf("M2 receipt attempted=%u submitted=%u proved=%u verified=%u pixels=%u\n",
	first.data.attempted,first.data.submitted,first.data.proved,first.data.verified,first.data.pixels);
if (badJob) {
	assert(rc!=B_OK && ledger.outcome!=N150_HARDWARE_PASSED);
	assert(publications==badJob && loads==badJob && first.data.submitted==badJob
		&& first.data.verified==badJob-1 && first.data.jobs[badJob-1].status==9);
	assert(proof.firstFailure==N150_FAIL_GPU_DATA_MISMATCH);
	assert(!first.data.pixels && n150_valid_m2(first));
	if (badJob>1) {
		auto impossible=first;
		impossible.data.verified=0;
		assert(!n150_valid_m2(impossible));
	}
	assert(!proof.cleanupStatus && proof.v1.picture==1 && proof.dmaTransition==N150_DMA_RESTORED);
	assert(ggttSet==7 && ggttClear==7 && panelReturned() && !f.active && f.released);
	assert(!memcmp(windows::initial,windows::image,sizeof windows::image));
	assert(runReport(0)==0 && !references);
	panelClose(false);
	return true;
}
assert(rc==B_OK && ledger.outcome==N150_HARDWARE_PASSED && n150_valid_m2(first));
assert(words==4*kM2Jobs && loads==kM2Jobs && publications==kM2Jobs
	&& copies==(kM2Jobs==4 ? 3u:1u) && fills==copies+1);
assert(acquisitions==1 && !references && ggttSet==7 && ggttClear==7);
assert(!proof.firstFailure && !proof.cleanupStatus && proof.v1.picture==1
	&& proof.dmaTransition==N150_DMA_RESTORED);
assert(!memcmp(windows::initial,windows::image,sizeof windows::image));
assert(!windows::live && panelReturned() && !vaTest::ro && !f.active && f.get<uint64_t>(32)==fw);
assert(ringTest::contexts==3 && ringTest::drains==3 && !f.power && !f.display && !f.oldViews && !f.registerViews);
assert(f.released && !f.slLive && !f.dataLive && guard11::restored());
assert(!memcmp(&first.ledger,&ledger,sizeof(ledger)) && runReport(0)==0 && !references);
n150_m2_record second{};
sidFault=7;
assert(gN150BootM2.snapshot(&second)==B_BAD_DATA);
sidFault=0;
gN150M2={}; // mutation of the retired producer must not change the report
n150_seal_m2(first.session,ledger);
assert(gN150BootM2.snapshot(&second)==B_OK && !memcmp(&first,&second,sizeof(first)));
for (unsigned i=0;i<kM2Jobs;i++) {
	auto bad=first;
	bad.data.jobs[i].tag=0;
	assert(!n150_valid_m2(bad));
	bad=first; bad.data.jobs[i].proof=bad.data.jobs[i].submit+90000;
	assert(!n150_valid_m2(bad));
	bad=first; bad.data.jobs[i].status=N150_EXEC_JOB_QUARANTINE;
	assert(!n150_valid_m2(bad));
}
second.data.pixels=1;
assert(!n150_valid_m2(second));
panelClose(false);
return true;
