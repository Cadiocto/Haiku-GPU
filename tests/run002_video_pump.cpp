// SPDX-License-Identifier: MIT
#include "../experiments/run002/media/Run002VideoPump.h"
#include <cassert>
#include <cstdio>

int main()
{
	Run002VideoPump pump;
	int sent=0,accepted=0,loaded=0,receive=0,nulls=0;
	int sending=AVERROR(EAGAIN), receiving=AVERROR(EAGAIN);
	auto r=[&] { ++receive; return receiving; };
	auto load=[&] { ++loaded; return Run002Chunk::Packet; };
	auto send=[&](bool end) { ++sent; nulls+=end; return sending; };
	auto accept=[&] { ++accepted; };
	assert(pump.Pull(r,load,send,accept)==Run002PumpResult::NoProgress);
	assert(receive==2 && loaded==1 && sent==1 && accepted==0 && !pump.draining);
	sending=0;
	auto frameAfterSend=[&] { return sent==1 ? AVERROR(EAGAIN) : 0; };
	assert(pump.Pull(frameAfterSend,load,send,accept)==Run002PumpResult::Frame);
	assert(sent==2 && accepted==1 && nulls==0);
	auto eofInput=[] { return Run002Chunk::End; };
	auto lateFrame=[&] { return !nulls ? AVERROR(EAGAIN) : 0; };
	assert(pump.Pull(lateFrame,eofInput,send,accept)==Run002PumpResult::Frame);
	assert(nulls==1 && accepted==1 && pump.draining);
	receiving=AVERROR_EOF;
	assert(pump.Pull(r,eofInput,send,accept)==Run002PumpResult::End && nulls==1);
	receiving=AVERROR(EAGAIN);
	assert(pump.Pull(r,eofInput,send,accept)==Run002PumpResult::NoProgress && nulls==1);
	pump.draining=false;
	auto sourceError=[] { return Run002Chunk::Error; };
	assert(pump.Pull(r,sourceError,send,accept)==Run002PumpResult::SourceError && nulls==1);
	sending=AVERROR(ENOMEM);
	assert(pump.Pull(r,load,send,accept)==Run002PumpResult::OutOfMemory && accepted==1);
	sending=AVERROR_INVALIDDATA;
	auto afterBad=[&] { return accepted==1 ? AVERROR_INVALIDDATA : 0; };
	assert(pump.Pull(afterBad,load,send,accept)==Run002PumpResult::Frame && accepted==2);
	sending=0;
	assert(pump.Pull(r,load,send,accept)==Run002PumpResult::NoProgress && accepted==514);
	puts("PASS: packet preserved on EAGAIN, single drain/null packet, codec failures and bounded no-progress");
}
