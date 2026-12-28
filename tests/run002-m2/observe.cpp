// SPDX-License-Identifier: MIT
// A transparent linker tap on the window decision. Old render-v1 leaves the
// boot diagnostic trace unarmed. Never change the native arguments or result.
#include "NativeGpuMmio.h"
#include <cstdio>
using namespace n150_copy;
unsigned staleGrantCount;
#define ARGS NativeGpuMmio* mmio,uint64_t epoch,GgttSpan& allowed,GgttSpan active, \
	const GgttSpan* denied,size_t n,const GgttProvider* rights,bool (&clear)[4096], \
	GgttDiscovery& stats,WindowTrace& t,GgttPlan& plan
extern "C" const char* realWindow(ARGS) asm("__real_" M2_WINDOW_SYMBOL);
extern "C" const char* observedWindow(ARGS) asm("__wrap_" M2_WINDOW_SYMBOL);
extern "C" const char* observedWindow(ARGS)
{
	const char* result=realWindow(mmio,epoch,allowed,active,denied,n,rights,clear,stats,t,plan);
	static unsigned attempts;
	++attempts;
	if (attempts==2 && result && !__builtin_strcmp(result,"stale_grant")) ++staleGrantCount;
	if (result || attempts==1)
		printf("M2 prepareBlt chooseWindow=%u reason=%s\n",attempts,result?result:"granted");
	return result;
}
