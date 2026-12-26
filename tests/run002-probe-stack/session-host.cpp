// SPDX-License-Identifier: MIT
// Compile the actual read-only ioctl and deferred trace. The fixture
// supplies saved, synthetic records, never MMIO or a real device.
#include "CandidateBootExercise.cpp"
#include "Run002ReportDriver.cpp"
#include <cassert>
#include <cstdarg>
#include <cstdio>

static bool privileged=false;
static unsigned bootBytes=16;
static uint8_t id[16]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
extern "C" uid_t __wrap_geteuid() { return privileged ? 0:1; }
status_t get_module(const char*,module_info**) { std::abort(); }
status_t put_module(const char*) { std::abort(); }
const void* get_boot_item(const char* item,size_t* n)
{
	assert(!strcmp(item,RENKU_N150_SESSION_ITEM));
	*n=bootBytes;
	return bootBytes ? id:nullptr;
}
static unsigned emitted;
void dprintf(const char* fmt,...)
{
	char line[256];
	va_list args;
	va_start(args,fmt);
	const auto n=vsnprintf(line,sizeof line,fmt,args);
	va_end(args);
	assert(n>0 && size_t(n)<sizeof line);
	assert(!strncmp(line,"n150_sid=0102030405060708090a0b0c0d0e0f10 ",42));
	assert(!strcmp(line+n-5," end\n"));
	++emitted;
	fputs(line,stdout);
}
int main()
{
	n150_probe_snapshot sample{};
	n150_capture_session session{};
	const auto read=[&](size_t size=sizeof(n150_capture_session)) {
		return reportControl(&sample,RENKU_N150_READ_SESSION,&session,size);
	};
	assert(read()==B_BAD_VALUE);
	privileged=true;
	assert(read(23)==B_BAD_VALUE && read(25)==B_BAD_VALUE);
	for (bootBytes=0;bootBytes<16;bootBytes++) assert(read()==B_BAD_DATA);
	bootBytes=17;
	assert(read()==B_BAD_DATA);
	bootBytes=16;
	assert(read()==B_OK && n150_valid_session(session) && !memcmp(session.id,id,16));
	assert(n150_session_prefix(sTrace.prefix));
	char hex[33];
	n150_session_hex(session,hex);
	assert(sTrace.prefix[41]==' ' && !sTrace.prefix[42]);
	assert(!strncmp(hex,sTrace.prefix+9,32));
	memcpy(id+8,id,8);
	assert(read()==B_BAD_DATA);
	memset(id,0,8);
	assert(read()==B_BAD_DATA);
	memset(id,255,8);
	assert(read()==B_BAD_DATA);

	// Publication consumes the saved ID. A later emitter must never
	// re-read the item or touch a module after the launch has returned.
	bootBytes=0;
	sResult.outcome=N150_BLOCKED;
	sResult.copy=sResult.fill=sResult.copyResult=sResult.fillResult=1;
	sResult.elapsedUs=8128566;
	sTrace.havePlatform=sTrace.haveV4=sTrace.haveScanout=sTrace.cleanupReported=true;
	sTrace.joined=true;
	sTrace.times={7610998,10175946,0,0,10345159};
	auto& v=sTrace.platform.snapshot.snapshot;
	v.firstFailure=N150_FAIL_APERTURE_UNAVAILABLE;
	v.failureStage=N150_FAIL_STAGE_ACQUIRE_POLICY;
	v.nativeStatus=-2147483633;
	v.v1.phase=N150_UNPARK;
	v.v1.picture=1;
	v.verification=N150_VERIFY_NONE;
	sTrace.platform.cache.validFlags=0x1ffff;
	auto& p=sTrace.prepare;
	p.reason="plan_ggtt";
	p.preflight="ready";
	p.window.reason=GgttProbe::NoContext;
	p.window.checked=p.window.occupied=512;
	auto& w=p.windows;
	w.allowed=w.tried=w.ranges=8;
	w.first=127;
	w.skip=w.allocation="no_context";
	w.source="kernel";
	w.inventory=65536;
	const unsigned indices[]={127,126,125,124,96,72,48,24};
	for (unsigned i=0;i<8;i++) w.observations[i]={indices[i],p.window};
	emitFinal();
	assert(!emitted);
	__atomic_store_n(&sPending,1u,__ATOMIC_RELEASE);
	emitFinal();
	assert(emitted==18);
	emitFinal();
	assert(emitted==18);
}
