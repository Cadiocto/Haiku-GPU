// SPDX-License-Identifier: MIT
// Called after user preparation in instrumented host copies only.
// Scheduler accounting is read immediately outside the timed interval.
// The second field is runnable time waiting for a CPU, not time asleep.
struct SchedSample { unsigned long long wait,slices; };
SchedSample schedSample()
{
	auto* file=fopen("/proc/thread-self/schedstat","r");
	assert(file);
	unsigned long long runtime;
	SchedSample s{};
	assert(fscanf(file,"%llu%llu%llu",&runtime,&s.wait,&s.slices)==3);
	assert(fclose(file)==0);
	return s;
}
unsigned blocker=0;
bool controlled=false;
int64_t delayWall=0,delayCpu=0,forced=INT64_MAX;
int64_t cpuTime()
{
	timespec stamp{};
	assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&stamp)==0);
	return int64_t(stamp.tv_sec)*1000000000+stamp.tv_nsec;
}
extern "C" void pauseBeforeExec()
{
	if (!blocker) return;
	const auto begin=Timer::now();
	const auto cpu=cpuTime();
	if (blocker==1) {
		while (cpuTime()-cpu<9500000) {}
	} else {
		std::this_thread::sleep_for(std::chrono::microseconds(9500));
	}
	delayCpu=cpuTime()-cpu;
	delayWall=elapsed(begin);
}
extern "C" int64_t admissionClock(int64_t start,int64_t actual)
{
	return forced==INT64_MAX ? actual:start+forced;
}

void auditAdmission()
{
	// Exercise all regular guards with a deterministic clock.
	forced=0;
	auditGuards();
	auditClips();
	for (unsigned failure=0;failure<3;++failure) {
		model={};
		model.audit=true;
		AccelerantHWInterface hw;
		BAutolock owner(hw.fFloatingOverlaysLock);
		WindowBuffer w(0,0,W,H,W+7,0xfedcb001);
		LayerBatch layers{};
		layers.count=2;
		layers.rect[0]={33,91,671,241,33,91,0,N150_FRAME_COPY};
		layers.rect[1]={66,431,475,174,66,431,0,N150_FRAME_COPY};
		if (failure==2) layers.rect[1]={1100,91,475,241,1100,91,0,N150_FRAME_COPY};
		const unsigned x=layers.rect[1].x,y=layers.rect[1].y+89;
		for (unsigned i=0;i<2;++i)
			layers.source[i]={w.PixelAt(layers.rect[i].x,layers.rect[i].y),w.BytesPerRow()};
		auto& t=hw.fFrameClient.traffic();
		auto send=[&] { return hw.TryDesktopLayers(&hw.back,layers); };
		assert(send() && t.verified==1);
		const auto panel=hw.front.data;
		const auto before=hw.back.data;
		const auto original=layers;
		for (int64_t us:{TEST_LIMIT_US,TEST_LIMIT_US+1,-1}) {
			forced=us;
			layers=original;
			if (us>TEST_LIMIT_US) {
				layers.rect[0]={33,91,671,241,0,0,0xff884433,N150_FRAME_FILL};
				layers.source[0]={};
			} else if (us<0) {
				layers.rect[0]={1277,933,311,127,1277,933,0,N150_FRAME_COPY};
				layers.source[0]={w.PixelAt(1277,933),w.BytesPerRow()};
			}
			++w.pixels[y*w.pitch+x];
			assert(!send() && t.issued==1 && t.verified==1 && t.completed==1 && t.submitted==1);
			assert(t.controls==2 && !t.failed && model.sequence==1 && model.open && !model.closes);
			assert(hw.back.data==before && hw.front.data==panel);
		}
		// Different pixels, different request. Do not retain the skipped
		// payload or claim a verified submission for a declined request.
		layers=original;
		w.pixels[y*w.pitch+x]^=0x80340100;
		forced=TEST_LIMIT_US-1;
		assert(send() && t.verified==2 && t.issued==2 && t.submitted==2 && t.completed==2);
		assert(t.rejected==3 && !t.keptFrames && t.guardFrames==1 && model.sequence==2);
		const auto good=hw.back.data;
		assert(good[y*W+x]==w.pixels[y*w.pitch+x] && good!=before);
		++w.pixels[91*w.pitch+33];
		model.drop=failure==0;
		model.gap=failure==1;
		lostCompletion=failure==2;
		assert(!send() && t.failed==1 && t.issued==3 && t.verified==2);
		assert(!send() && t.issued==3 && t.submitted==3 && t.completed==2);
		assert(model.sequence==3 && model.opens==1 && model.closes==1 && !model.open);
		assert(hw.back.data==good && hw.front.data==panel);
		lostCompletion=false;
	}
	fprintf(stderr,"PASS admission equality, overrun, reversed clock, fills, bands, fresh pixels, terminal "
		"missing, corrupt and ambiguous replies without retries; GPU=NOT_RUN\n");
}
