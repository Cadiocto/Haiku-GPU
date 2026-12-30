// SPDX-License-Identifier: MIT
// The methods and panel_retrace() come from the actual sources.
// The host clock, scheduler, screen handles and sharing inventory are fixtures.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "N150GateCore.h"

using sem_id=int;
using bigtime_t=int64_t;
using status_t=int;
using accelerant_retrace_semaphore=sem_id(*)();
enum { B_OK=0, B_TIMED_OUT=-2, B_UNSUPPORTED=-3, B_INTERRUPTED=-4, B_SYSTEM_TIMEBASE=1,
	B_RELATIVE_TIMEOUT=2, B_ACCELERANT_RETRACE_SEMAPHORE=3 };
constexpr bigtime_t kFrameInterval=16667;
static bigtime_t tick=0,overshoot=0;
static unsigned sleeps=0,waits=0;
static status_t semResult=B_OK;
static unsigned interrupted=0;
static bool failed=false;
bigtime_t system_time() { return tick; }
status_t snooze_until(bigtime_t due,int base)
{
	assert(base==B_SYSTEM_TIMEBASE && due>tick);
	++sleeps;
	if (failed) return B_UNSUPPORTED;
	if (interrupted) { --interrupted; return B_INTERRUPTED; }
	tick=due+overshoot;
	return B_OK;
}
status_t acquire_sem_etc(sem_id sem,int n,int flags,bigtime_t timeout)
{
	assert(sem==17 && n==1 && flags==B_RELATIVE_TIMEOUT && timeout==kFrameInterval);
	++waits;
	return semResult;
}
void debug_printf(const char*,const char*) {}
struct AutoWriteLocker { explicit AutoWriteLocker(void*) {} };
static sem_id panel_retrace();
struct AccelerantHWInterface {
	sem_id fRetraceSemaphore=-1;
	accelerant_retrace_semaphore fAccelerantHook(int what,void* args) {
		assert(what==B_ACCELERANT_RETRACE_SEMAPHORE && !args);
		return panel_retrace;
	}
	sem_id RetraceSemaphore();
	status_t WaitForRetrace(bigtime_t);
};
struct Desktop {
	AccelerantHWInterface device;
	AccelerantHWInterface* HWInterface() { return &device; }
};
struct Compositor {
	Desktop* fDesktop;
	bool fUsesRetrace=false,fReportedPacing=false;
	bigtime_t fNextFrame=0;
	status_t _WaitForFrame();
	void PinnedWait();
};
#include "clock.inc"

static void pacing()
{
	Desktop desktop{};
	Compositor original{&desktop},client{&desktop};
	tick=123456;
	const auto origin=tick;
	overshoot=700;
	for (unsigned i=0;i<120;++i) original.PinnedWait();
	const auto drift=tick-origin-119*kFrameInterval;
	assert(sleeps==119 && drift==119*overshoot && !original.fUsesRetrace);
	tick=origin;
	sleeps=0;
	for (unsigned i=0;i<120;++i)
		assert(client._WaitForFrame()==-1 && !client.fUsesRetrace);
	const auto fixed=tick-origin-119*kFrameInterval;
	assert(!waits && sleeps==119 && fixed==overshoot);
	printf("PACING model=timer n=120 injected_us=700 baseline_drift_us=%lld drift_us=%lld "
		"retrace=UNAVAILABLE scanout=UNMEASURED\n",(long long)drift,(long long)fixed);
	tick+=7*kFrameInterval;
	assert(client._WaitForFrame()==-1 && sleeps==119 && client.fNextFrame==tick+kFrameInterval);
	overshoot=kFrameInterval/16+1;
	assert(client._WaitForFrame()==-1 && sleeps==120 && client.fNextFrame==tick+kFrameInterval);
	tick+=100;
	interrupted=1;
	overshoot=0;
	const auto deadline=client.fNextFrame;
	assert(client._WaitForFrame()==-1 && sleeps==122 && tick==deadline
		&& client.fNextFrame==tick+kFrameInterval);
	interrupted=3;
	assert(client._WaitForFrame()==-1 && sleeps==126 && tick==deadline+kFrameInterval);
	interrupted=5;
	assert(client._WaitForFrame()==-1 && sleeps==130 && interrupted==1
		&& tick==deadline+kFrameInterval && client.fNextFrame==tick+kFrameInterval);
	interrupted=0;
	failed=true;
	assert(client._WaitForFrame()==-1 && sleeps==131 && client.fNextFrame==tick+kFrameInterval);
	failed=false;
	puts("PACING interrupted=1/3 recovered=2 absolute_deadline=1 retries_bounded=4 hardware_verdict=NONE");
	desktop.device.fRetraceSemaphore=17;
	for (auto status:{B_OK,B_TIMED_OUT}) {
		semResult=status;
		assert(client._WaitForFrame()==status && client.fUsesRetrace && sleeps==131);
	}
	assert(waits==2);
	desktop.device.fRetraceSemaphore=-1;
	tick=INT64_MAX-30;
	assert(client._WaitForFrame()==-1 && client.fNextFrame==INT64_MAX);
}

static void sharing()
{
	using namespace n150_gate;
	constexpr uint64_t aperture=0x50000000,bytes=4800*1920;
	constexpr int32_t gop=11,first=12,next=13;
	state.physical=aperture;
	state.bytes=bytes;
	state.gop=gop;
	state.panel=first;
	n150_gate_backing inventory{};
	inventory.count=1;
	inventory.ranges[0]={0x40000000,bytes};
	inventory.aperture={aperture,bytes};
	uint64_t token=0;
	const auto take=[&](int32_t panel) {
		return acquire(1,2,aperture,bytes,gop,panel,&inventory,&token);
	};
	assert(!canClone(first) && take(first)==N150_GATE_OK && token);
	assert(share(first)==N150_GATE_BUSY);
	assert(confirm(token,&inventory)==N150_GATE_OK && finish(token)==N150_GATE_OK);
	assert(share(first)==N150_GATE_OK && canClone(first));
	// The grant alone closes exclusive admission, even without successful
	// copyout. Closing every clone and remapping cannot re-open admission.
	assert(take(first)==N150_GATE_ALIAS);
	closeClones(first);
	assert(!canClone(first) && beginChange(true) && unmapped(first));
	clear(Changing);
	assert(beginChange() && mapped(false,next));
	clear(Changing);
	assert(!canClone(next) && take(next)==N150_GATE_ALIAS);
	printf("CANARY admission_before_share=OK after_share=ALIAS after_remap=ALIAS GPU=NOT_RUN\n");
}

int main()
{
	pacing();
	sharing();
}
