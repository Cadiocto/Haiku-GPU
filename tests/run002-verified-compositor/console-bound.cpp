// SPDX-License-Identifier: MIT
// Host-only local owner. Use exactly the installed console table and
// simulated VM from run002-gop, compiled separately from the Haiku kit.
// The harness entry point in that translation unit is renamed at link.
#include "../run002-gop/console-host.cpp"

static n150_cpu_binding owner{};
static uint64_t completed;
static int rowCount;
static bool paused,live;

void* fixtureStart()
{
	initialize();
	owner={10,41,panel,47};
	int32_t id=-1;
	assert(ramService && ramService->open(owner,&id)==B_OK && id==81);
	assert(!n150_gate::canClone(panel) && ramMaps==4500);
	ramInfo[0].protection|=B_SHARED_AREA;
	memset(ramBytes[0],0x36,kLength);
	rowCount=ranges;
	return ramBytes[0];
}

int32_t fixturePublish(uint64_t seq,uint32_t x,uint32_t y,uint32_t w,uint32_t h)
{
	assert((!paused || live) && seq==completed+1);
	n150_cpu_update q{owner,seq,1,{{x,y,w,h}}};
	const auto status=ramService->publish(q);
	if (status==B_OK) {
		rowCount+=h;
		assert(ranges==rowCount);
		completed=seq;
	}
	return status;
}

bool fixtureEquals(const void* expected)
{
	return ranges==rowCount && !memcmp(expected,pixels,kLength);
}

void fixturePause()
{
	assert(completed && !paused && ramService->pause(owner)==B_OK);
	paused=true;
	hold();
	assert(service->check(token,false)==N150_GATE_OK);
}

// This fixture, like tests/run002-gop/ram-publish.inc, supplies only
// the simulated GGTT claim. The activated write path is the console's.
void fixtureOnline()
{
	assert(paused && !live);
	auto& g=n150_gate::state.ggtt;
	static uint64_t pageView[512];
	g.token=g.ownerToken=token;
	g.ownerEpoch=11;
	g.phase=n150_gate::Ggtt::Claimed;
	g.count=2;
	g.writable=pageView;
	g.areas[1]=7;
	assert(ramService->activate(owner,token,11)==B_OK && !n150_gate::canClone(panel));
	live=true;
}

void fixtureResume()
{
	if (live) {
		auto& g=n150_gate::state.ggtt;
		g.areas[1]=0;
		g.phase=n150_gate::Ggtt::Returning;
		live=false;
	}
	assert(paused && ranges==rowCount && service->finish(token)==N150_GATE_OK);
	assert(ramService->resume(owner,42,token,11)==B_OK);
	owner.generation=42;
	completed=0;
	paused=false;
}

void fixtureClose()
{
	assert(completed && !paused && ranges==rowCount);
	ramInfo[0].protection&=~B_SHARED_AREA;
	assert(ramService->close(owner)==B_OK && ramFrees==2 && !n150_gate::canClone(panel));
}
