// SPDX-License-Identifier: MIT
// Compile the actual Live CLI. The only responses are two views of the
// empty M2 ledger and two reads of a synthetic boot identifier.
#include <cstdarg>
#include <cassert>
#define main cli_entry
#include "n150-candidate-report.cpp"
#undef main

static unsigned calls;
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd==98 && calls<4);
	va_list ap;
	va_start(ap,op);
	auto* p=va_arg(ap,void*);
	const auto n=va_arg(ap,size_t);
	va_end(ap);
	const unsigned at=++calls;
	const auto* s=getenv("N150_FAULT");
	const unsigned fault=s ? unsigned(atoi(s)):0;
	if (at==fault) return -1;
	if (at==1 || at==4) {
		assert(op==RENKU_N150_READ_SESSION && n==sizeof(n150_capture_session));
		auto& r=*static_cast<n150_capture_session*>(p);
		r.version=1;
		r.size=sizeof(r);
		for (unsigned i=0;i<16;++i) r.id[i]=i+1;
		if (fault==5 && at==4) r.id[2]=6;
		if (fault==6) memset(r.id,0,sizeof(r.id));
	} else {
		assert(op==RENKU_N150_READ_BOOT_RESULT && n==sizeof(n150_candidate_result));
		auto& r=*static_cast<n150_candidate_result*>(p);
		r.version=RENKU_N150_BOOT_RESULT_VERSION;
		r.size=sizeof(r);
		if (fault==7 && at==2) r.reserved=1;
		if (fault==8 && at==3) r.outcome=N150_RUNNING;
		if (fault==9) r.submitted=1;
	}
	return 0;
}
int main()
{
	assert(enabled("N150_CAPTURE_DESKTOP") && enabled("N150_OBSERVE_LEDGER"));
	const int rc=inspectLedger(98,true);
	assert(rc || calls==4);
	return rc;
}
