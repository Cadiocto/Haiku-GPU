// SPDX-License-Identifier: MIT
#include "../experiments/run002/BcsPollingBinding.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;
struct Fake { uint32_t hwsp=0xc000,ptr=0x505; bool held=true,active=false; unsigned writes=0,stop=0; };
static bool idle(void* c) { return static_cast<Fake*>(c)->held; }
static bool read(void* c,uint32_t r,uint32_t& v)
{
	const auto& f=*static_cast<Fake*>(c);
	if(r==0x2203c) v=f.active?1:0;
	else if(r==0x2209c) v=0x200;
	else if(r==0x22080) v=f.hwsp;
	else if(r==0x223a0) v=f.ptr;
	else return false;
	return true;
}
static bool write(void* c,uint32_t r,uint32_t v)
{
	auto& f=*static_cast<Fake*>(c);
	if(r==0x22080) f.hwsp=v;
	else if(r==0x223a0) f.ptr=v&0xffff;
	else return false;
	return ++f.writes!=f.stop;
}
int main()
{
	for (unsigned fault=0;fault<=2;++fault) {
		Fake f;
		BcsPollingBinding b({&f,idle,read,write});
		f.active=true;
		assert(!b.bind(0x9000) && !f.writes && !b.retained());
		f.active=false; f.ptr=0x504;
		assert(!b.bind(0x9000) && !f.writes && !b.retained());
		f.ptr=0x505;
		f.stop=fault;
		assert(b.bind(0x9000)==!fault && b.installed()==!fault && b.retained());
		assert(!b.bind(0xd000));
		f.held=false;
		assert(!b.restore() && b.retained());
		f.held=true;
		assert(b.restore() && f.hwsp==0xc000 && f.ptr==0x505 && !b.retained());
	}
	puts("PASS: cold BCS HWSP/CSB bind, exact restore and uncertain-write retention; no physical access");
}
