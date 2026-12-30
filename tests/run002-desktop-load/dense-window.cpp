// SPDX-License-Identifier: MIT
// RAM-only. Measure writes by the client's memset/memcpy into its two
// scratch images. SSE image and poison stores are separate. The model
// independently rebuilds and checks every input, gap and poison byte.
#include "model.h"
#include "N150FrameClient.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace n150_render;
uintptr_t windowScratch;
bool windowDeferred;
static size_t scratch;

static void measure(void* p,size_t bytes)
{
	const uintptr_t at=uintptr_t(p);
	if (windowScratch && at>=windowScratch && at-windowScratch<2*N150_FRAME_BYTES) {
		assert(bytes<=2*N150_FRAME_BYTES-(at-windowScratch));
		scratch+=bytes;
	}
}

extern "C" void* dense_set(void* p,int value,size_t bytes)
{
	measure(p,bytes);
	return memset(p,value,bytes);
}
extern "C" void* dense_copy(void* p,const void* from,size_t bytes)
{
	measure(p,bytes);
	return memcpy(p,from,bytes);
}

static void trial(const char* variant,unsigned angle,bool dropped)
{
	constexpr unsigned w=1920,h=1200,pitch=w+13;
	std::vector<uint32_t> back(w*h,0),front(w*h,17),input(pitch*h);
	for (unsigned i=0;i<input.size();++i) input[i]=i*0x9183517u;
	const Surface logical{reinterpret_cast<uint8_t*>(back.data()),4*back.size(),w,h,4*w};
	const Surface panel{reinterpret_cast<uint8_t*>(front.data()),4*front.size(),h,w,4*h};
	const Surface image{reinterpret_cast<uint8_t*>(input.data()),4*input.size(),w,h,4*pitch};
	windowScratch=0;
	model={};
	model.audit=true;
	DesktopQueue queue;
	FrameClient client;
	auto submit=[&](n150_frame_rect box,bool defer=false) {
		input[57*pitch+113]^=0x5aae651u;
		auto expected=input;
		windowDeferred=defer;
		const bool copy=box.op==N150_FRAME_COPY;
		const bool accepted=!defer && !model.drop && !model.gap;
		if (accepted) for (unsigned j=0;j<box.h;++j) {
			auto* row=expected.data()+pitch*(j+box.y)+box.x;
			if (copy) std::copy_n(input.data()+pitch*(j+box.fromY)+box.fromX,box.w,row);
			else std::fill_n(row,box.w,box.color);
		}
		const auto before=model;
		scratch=0;
		assert(client.submit(queue,logical,panel,angle,1,&box,1,1,nullptr,&image)==accepted);
		const auto counted=scratch;
		windowDeferred=false;
		assert(input==expected);
		const auto bytes=4*box.w*box.h;
		assert(model.upload-before.upload==(copy && !defer ? bytes:0));
		assert(model.download-before.download==(!defer && !model.drop ? bytes:0));
		assert(client.traffic().failed==unsigned(model.drop || model.gap));
		return counted;
	};
	const n150_frame_rect scroll{52,31,1280,760,51,30,0,N150_FRAME_COPY};
	const n150_frame_rect fill{52,31,1280,760,0,0,0x21731154,N150_FRAME_FILL};
	submit(scroll);
	const size_t shift=submit(scroll);
	submit({51,30,1280,760,52,31,0,N150_FRAME_COPY});
	submit(fill);
	const size_t paint=submit(fill);
#ifdef __SSE2__
	const bool old=!strcmp(variant,"old");
	constexpr size_t pixels=4*1280*760;
	assert(shift==4*(1280+759)+(old ? 2*(N150_FRAME_BYTES-pixels):0));
	assert(paint==(old ? 2*N150_FRAME_BYTES-pixels:0));
#endif
	if (!dropped) printf("DENSE_WINDOW version=%s angle=%u scroll_gap_B=%zu fill_gap_B=%zu "
		"copy_transport_B=%u fill_transport_B=%u GPU=NOT_RUN\n",variant,angle,shift,paint,8*1280*760,4*1280*760);
	submit(scroll);
	submit({132,144,1425,823,362,0,0,N150_FRAME_COPY});
	submit({0,0,960,1030,960,170,0,N150_FRAME_COPY});
	submit({954,52,955,1130,0,0,0xf5c1baa3,N150_FRAME_FILL});
	submit({0,0,1897,1071,0,0,0,N150_FRAME_COPY});
	submit(scroll,true);
	submit(fill);
	submit({5,4,43,33,19,15,0,N150_FRAME_COPY});
	submit(fill);
	submit(scroll);
	assert(client.traffic().deferred==1);
	model.drop=dropped;
	model.gap=!dropped;
	// Just outside the destination in S minus D.
	model.gapFromEnd=N150_FRAME_BYTES-1-4*(w*30+51);
	submit(scroll);
	assert(std::all_of(front.begin(),front.end(),[](auto p){return p==17;}));
	assert(std::all_of(back.begin(),back.end(),[](auto p){return p==0;}));
}

int main(int argc,char** argv)
{
	assert(argc==2 && (!strcmp(argv[1],"old") || !strcmp(argv[1],"new")));
	for (unsigned angle:{90,270})
		for (bool dropped:{false,true}) trial(argv[1],angle,dropped);
	puts("PASS dense scratch, pitched surfaces, bidirectional scroll, fills, deferred reset, dropped readback and exposed guard corruption GPU=NOT_RUN");
}
