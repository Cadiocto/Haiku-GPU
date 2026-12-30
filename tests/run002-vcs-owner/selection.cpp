// SPDX-License-Identifier: MIT
#include "RenderMediaVld.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include "NativeVcsSelection.h"
int main()
{
	using F=NativeVcsSelection;
	constexpr unsigned all=F::avc|F::hevc|F::vp9;
	const auto ask=[](unsigned grant,const char* mode) {
		char args[64]="/boot/system/data/n150-va/n150-va-direct ";
		size_t pos=strlen(args);
		while (pos+1<sizeof(args) && *mode) args[pos++]=*mode++;
		return F::choose(grant,args);
	};
	for (unsigned b=0;b<32;++b) {
		const unsigned grant=(b&1 ? F::avc:0)|((b>>1)<<3);
		assert(ask(grant,"--copy-avc")==(grant&F::avc));
		assert(ask(grant,"--verify-stream h264-ip")==(grant&F::avc));
		assert(ask(grant,"--copy-hevc")==(grant&F::hevc));
		assert(ask(grant,"--verify-stream hevc-main")==(grant&F::hevc));
		assert(ask(grant,"--verify-stream hevc-main10")==(grant&F::hevc));
		assert(ask(grant,"--verify-stream vp9-8")==(grant&RENKU_VP9_0));
		assert(ask(grant,"--verify-stream vp9-10")==(grant&RENKU_VP9_2));
		assert(ask(grant,"--copy-vp9-8")==(grant&RENKU_VP9_0));
		assert(ask(grant,"--copy-vp9-10")==(grant&RENKU_VP9_2));
		assert(!ask(grant,"--copy-vp9") && !ask(grant,"--copy-vp9-12")
			&& !ask(grant,"--copy-vp9-8 extra"));
		assert(!ask(grant,"--verify-stream av1-8") && !ask(grant,"--verify-stream av1-10"));
		assert(!ask(grant,"--verify-window-loader") && !ask(grant,"--copy"));
	}
	char args[64]="other --copy-hevc";
	assert(!F::choose(all,args));
	memset(args,'x',sizeof(args));
	assert(!F::choose(all,args));
	puts("PASS 32 measured subsets, bounded team args, AVC/HEVC/VP9 family selection, AVP closed");
}
